#include "MemoryDebugger.h"
#include "core/Logger.h"
#include <algorithm>
#include <map>
#include <vector>


void MemoryDebugger::log_init(const std::string& component, void* address) {
    if (!m_enabled) return;
    
    CallStackEntry entry(component + "::init", "Initialization", m_current_depth);
    entry.return_address = address;
    
    if (address) {
        entry.parameters.push_back("address: " + format_address(address));
    }
    
    m_call_stack.push_back(entry);
    
    LOG_INFO("[MemDebug] {} initialized at {}", component, 
             address ? format_address(address) : "N/A");
}

void MemoryDebugger::log_shutdown(const std::string& component) {
    if (!m_enabled) return;
    
    CallStackEntry entry(component + "::shutdown", "Cleanup", m_current_depth);
    m_call_stack.push_back(entry);
    
    LOG_INFO("[MemDebug] {} shutdown", component);
}

void MemoryDebugger::push_call(const std::string& function, const std::string& description) {
    if (!m_enabled) return;
    
    CallStackEntry entry(function, description, m_current_depth);
    m_call_stack.push_back(entry);
    m_current_depth++;
}

void MemoryDebugger::pop_call(const std::string& return_value) {
    if (!m_enabled) return;
    
    if (m_current_depth > 0) {
        m_current_depth--;
    }
    
    if (!return_value.empty() && !m_call_stack.empty()) {
        m_call_stack.back().parameters.push_back("return: " + return_value);
    }
}

void MemoryDebugger::log_parameter(const std::string& name, const std::string& value) {
    if (!m_enabled || m_call_stack.empty()) return;
    
    m_call_stack.back().parameters.push_back(name + ": " + value);
}

void MemoryDebugger::track_allocation(void* ptr, size_t size, AllocationType type,
                                     const std::string& name, const char* file, int line) {
    if (!m_enabled || !ptr) return;
    
    AllocationInfo info;
    info.address = ptr;
    info.size = size;
    info.type = type;
    info.name = name;
    info.file = file ? file : "";
    info.line = line;
    info.timestamp = CallStackEntry::get_time_since_start();
    info.frame_number = m_current_frame;
    info.active = true;
    
    m_allocations.push_back(info);
    
    m_total_allocated += size;
    m_allocation_count++;
    
    LOG_DEBUG("[MemDebug] Allocated {} bytes for {} ({}) at {}", 
              size, name, info.get_type_string(), format_address(ptr));
}

void MemoryDebugger::track_deallocation(void* ptr) {
    if (!m_enabled || !ptr) return;
    
    // Find the allocation
    auto it = std::find_if(m_allocations.begin(), m_allocations.end(),
                          [ptr](const AllocationInfo& info) {
                              return info.address == ptr && info.active;
                          });
    
    if (it != m_allocations.end()) {
        it->active = false;
        m_total_deallocated += it->size;
        m_deallocation_count++;
        
        LOG_DEBUG("[MemDebug] Deallocated {} bytes for {} at {}", 
                  it->size, it->name, format_address(ptr));
    }
}

void MemoryDebugger::track_gl_texture(unsigned int id, const std::string& name,
                                     int width, int height, size_t bytes) {
    if (!m_enabled) return;
    
    GLObjectInfo info;
    info.id = id;
    info.type = "Texture";
    info.name = name;
    info.width = width;
    info.height = height;
    info.size_bytes = bytes;
    info.created_at = CallStackEntry::get_time_since_start();
    info.is_bound = false;
    
    m_gl_objects[id] = info;
    
    LOG_DEBUG("[MemDebug] GL Texture created: {} ({}x{}) = {} bytes, ID: {}", 
              name, width, height, format_size(bytes), id);
}

void MemoryDebugger::track_gl_framebuffer(unsigned int id, const std::string& name) {
    if (!m_enabled) return;
    
    GLObjectInfo info;
    info.id = id;
    info.type = "Framebuffer";
    info.name = name;
    info.created_at = CallStackEntry::get_time_since_start();
    info.is_bound = false;
    
    m_gl_objects[id] = info;
    
    LOG_DEBUG("[MemDebug] GL Framebuffer created: {}, ID: {}", name, id);
}

void MemoryDebugger::track_gl_buffer(unsigned int id, const std::string& name, size_t bytes) {
    if (!m_enabled) return;
    
    GLObjectInfo info;
    info.id = id;
    info.type = "Buffer";
    info.name = name;
    info.size_bytes = bytes;
    info.created_at = CallStackEntry::get_time_since_start();
    info.is_bound = false;
    
    m_gl_objects[id] = info;
    
    LOG_DEBUG("[MemDebug] GL Buffer created: {} = {} bytes, ID: {}", 
              name, format_size(bytes), id);
}

void MemoryDebugger::track_gl_vao(unsigned int id, const std::string& name) {
    if (!m_enabled) return;
    
    GLObjectInfo info;
    info.id = id;
    info.type = "VAO";
    info.name = name;
    info.created_at = CallStackEntry::get_time_since_start();
    info.is_bound = false;
    
    m_gl_objects[id] = info;
    
    LOG_DEBUG("[MemDebug] GL VAO created: {}, ID: {}", name, id);
}

void MemoryDebugger::track_gl_shader(unsigned int id, const std::string& name) {
    if (!m_enabled) return;
    
    GLObjectInfo info;
    info.id = id;
    info.type = "Shader";
    info.name = name;
    info.created_at = CallStackEntry::get_time_since_start();
    info.is_bound = false;
    
    m_gl_objects[id] = info;
    
    LOG_DEBUG("[MemDebug] GL Shader created: {}, ID: {}", name, id);
}

void MemoryDebugger::untrack_gl_object(unsigned int id) {
    if (!m_enabled) return;
    
    auto it = m_gl_objects.find(id);
    if (it != m_gl_objects.end()) {
        LOG_DEBUG("[MemDebug] GL {} destroyed: {}, ID: {}", 
                  it->second.type, it->second.name, id);
        m_gl_objects.erase(it);
    }
}

void MemoryDebugger::mark_gl_object_bound(unsigned int id, bool bound) {
    if (!m_enabled) return;
    
    auto it = m_gl_objects.find(id);
    if (it != m_gl_objects.end()) {
        it->second.is_bound = bound;
    }
}

void MemoryDebugger::begin_frame(int frame_num) {
    m_current_frame = frame_num;
}

void MemoryDebugger::end_frame() {
    // Frame ended
}

std::string MemoryDebugger::export_full_log() const {
    std::ostringstream ss;
    
    ss << "=== FULL MEMORY DEBUG LOG ===\n\n";
    
    ss << "CALL STACK TRACE:\n";
    ss << "─────────────────────────────────────────────────────\n";
    
    for (const auto& entry : m_call_stack) {
        std::string indent(entry.depth * 2, ' ');
        ss << "[" << format_timestamp(entry.timestamp) << "] ";
        ss << indent << entry.function_name;
        
        if (!entry.description.empty()) {
            ss << " - " << entry.description;
        }
        
        ss << "\n";
        
        if (entry.return_address) {
            ss << indent << "  -> address: " << format_address(entry.return_address) << "\n";
        }
        
        for (const auto& param : entry.parameters) {
            ss << indent << "  -> " << param << "\n";
        }
    }
    
    ss << "\n";
    ss << "MEMORY ALLOCATIONS:\n";
    ss << "─────────────────────────────────────────────────────\n";
    
    size_t active_memory = 0;
    int active_count = 0;
    
    for (const auto& alloc : m_allocations) {
        if (!alloc.active) continue;
        
        ss << "[" << format_timestamp(alloc.timestamp) << "] ";
        ss << alloc.name << " (" << alloc.get_type_string() << ")\n";
        ss << "  Address: " << format_address(alloc.address) << "\n";
        ss << "  Size: " << format_size(alloc.size) << "\n";
        ss << "  Frame: " << alloc.frame_number << "\n";
        
        if (!alloc.file.empty()) {
            ss << "  Location: " << alloc.file << ":" << alloc.line << "\n";
        }
        
        ss << "\n";
        
        active_memory += alloc.size;
        active_count++;
    }
    
    ss << "\n";
    ss << "OPENGL OBJECTS:\n";
    ss << "─────────────────────────────────────────────────────\n";
    
    for (const auto& [id, obj] : m_gl_objects) {
        ss << obj.type << ": " << obj.name << " (ID: " << id << ")\n";
        ss << "  Created: " << format_timestamp(obj.created_at) << "\n";
        
        if (obj.width > 0 && obj.height > 0) {
            ss << "  Dimensions: " << obj.width << "x" << obj.height << "\n";
        }
        
        if (obj.size_bytes > 0) {
            ss << "  Size: " << format_size(obj.size_bytes) << "\n";
        }
        
        ss << "  Bound: " << (obj.is_bound ? "Yes" : "No") << "\n";
        ss << "\n";
    }
    
    ss << "\n";
    ss << "SUMMARY:\n";
    ss << "─────────────────────────────────────────────────────\n";
    ss << "Total Allocated: " << format_size(m_total_allocated) 
       << " (" << m_allocation_count << " allocations)\n";
    ss << "Total Freed: " << format_size(m_total_deallocated) 
       << " (" << m_deallocation_count << " deallocations)\n";
    ss << "Current Usage: " << format_size(get_current_usage()) 
       << " (" << active_count << " active allocations)\n";
    ss << "GL Objects: " << m_gl_objects.size() << "\n";
    
    return ss.str();
}

std::string MemoryDebugger::export_memory_snapshot() const {
    std::ostringstream ss;
    
    ss << "=== MEMORY SNAPSHOT ===\n\n";
    
    ss << "Active Allocations:\n";
    for (const auto& alloc : m_allocations) {
        if (!alloc.active) continue;
        
        ss << format_address(alloc.address) << " | ";
        ss << std::setw(10) << format_size(alloc.size) << " | ";
        ss << std::setw(15) << alloc.get_type_string() << " | ";
        ss << alloc.name << "\n";
    }
    
    ss << "\nTotal: " << format_size(get_current_usage()) << "\n";
    
    return ss.str();
}

std::string MemoryDebugger::export_gl_state() const {
    std::ostringstream ss;
    
    ss << "=== OPENGL STATE SNAPSHOT ===\n\n";
    
    // Group by type
    std::map<std::string, std::vector<const GLObjectInfo*>> grouped;
    
    for (const auto& [id, obj] : m_gl_objects) {
        grouped[obj.type].push_back(&obj);
    }
    
    for (const auto& [type, objects] : grouped) {
        ss << type << "s (" << objects.size() << "):\n";
        
        for (const auto* obj : objects) {
            ss << "  [" << obj->id << "] " << obj->name;
            
            if (obj->size_bytes > 0) {
                ss << " - " << format_size(obj->size_bytes);
            }
            
            if (obj->width > 0 && obj->height > 0) {
                ss << " (" << obj->width << "x" << obj->height << ")";
            }
            
            if (obj->is_bound) {
                ss << " [BOUND]";
            }
            
            ss << "\n";
        }
        
        ss << "\n";
    }
    
    return ss.str();
}

void MemoryDebugger::clear() {
    m_call_stack.clear();
    m_allocations.clear();
    m_gl_objects.clear();
    m_total_allocated = 0;
    m_total_deallocated = 0;
    m_allocation_count = 0;
    m_deallocation_count = 0;
    m_current_depth = 0;
    m_current_frame = 0;
}

void MemoryDebugger::clear_call_stack() {
    m_call_stack.clear();
    m_current_depth = 0;
}