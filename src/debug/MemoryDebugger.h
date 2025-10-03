#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <chrono>
#include <sstream>
#include <iomanip>

// Allocation types
enum class AllocationType {
    Texture,
    Framebuffer,
    Buffer,
    ShaderProgram,
    VertexArray,
    General
};

// Allocation info
struct AllocationInfo {
    void* address;
    size_t size;
    AllocationType type;
    std::string name;
    std::string file;
    int line;
    double timestamp;
    int frame_number;
    bool active;
    
    std::string get_type_string() const {
        switch (type) {
            case AllocationType::Texture: return "Texture";
            case AllocationType::Framebuffer: return "Framebuffer";
            case AllocationType::Buffer: return "Buffer";
            case AllocationType::ShaderProgram: return "Shader";
            case AllocationType::VertexArray: return "VAO";
            case AllocationType::General: return "General";
            default: return "Unknown";
        }
    }
};

// Call stack entry
struct CallStackEntry {
    std::string function_name;
    std::string description;
    double timestamp;
    int depth;
    std::vector<std::string> parameters;
    void* return_address;
    
    CallStackEntry(const std::string& func, const std::string& desc, int d)
        : function_name(func), description(desc), depth(d), return_address(nullptr) {
        timestamp = get_time_since_start();
    }
    
    static double get_time_since_start() {
        static auto start = std::chrono::high_resolution_clock::now();
        auto now = std::chrono::high_resolution_clock::now();
        return std::chrono::duration<double>(now - start).count();
    }
};

// OpenGL object tracking
struct GLObjectInfo {
    unsigned int id;
    std::string type;
    std::string name;
    int width, height;
    size_t size_bytes;
    double created_at;
    bool is_bound;
    
    GLObjectInfo() : id(0), width(0), height(0), size_bytes(0), 
                     created_at(0.0), is_bound(false) {}
};

class MemoryDebugger {
public:
    static MemoryDebugger& instance() {
        static MemoryDebugger inst;
        return inst;
    }
    
    // Initialization tracking
    void log_init(const std::string& component, void* address = nullptr);
    void log_shutdown(const std::string& component);
    
    // Function call tracking
    void push_call(const std::string& function, const std::string& description = "");
    void pop_call(const std::string& return_value = "");
    void log_parameter(const std::string& name, const std::string& value);
    
    // Memory allocation tracking
    void track_allocation(void* ptr, size_t size, AllocationType type, 
                         const std::string& name, const char* file = "", int line = 0);
    void track_deallocation(void* ptr);
    
    // OpenGL object tracking
    void track_gl_texture(unsigned int id, const std::string& name, 
                         int width, int height, size_t bytes);
    void track_gl_framebuffer(unsigned int id, const std::string& name);
    void track_gl_buffer(unsigned int id, const std::string& name, size_t bytes);
    void track_gl_vao(unsigned int id, const std::string& name);
    void track_gl_shader(unsigned int id, const std::string& name);
    
    void untrack_gl_object(unsigned int id);
    void mark_gl_object_bound(unsigned int id, bool bound);
    
    // Frame tracking
    void begin_frame(int frame_num);
    void end_frame();
    
    // Query functions
    const std::vector<CallStackEntry>& get_call_stack() const { return m_call_stack; }
    const std::vector<AllocationInfo>& get_allocations() const { return m_allocations; }
    const std::unordered_map<unsigned int, GLObjectInfo>& get_gl_objects() const { 
        return m_gl_objects; 
    }
    
    size_t get_total_allocated() const { return m_total_allocated; }
    size_t get_total_deallocated() const { return m_total_deallocated; }
    size_t get_current_usage() const { return m_total_allocated - m_total_deallocated; }
    
    int get_allocation_count() const { return m_allocation_count; }
    int get_deallocation_count() const { return m_deallocation_count; }
    
    // Export functions
    std::string export_full_log() const;
    std::string export_memory_snapshot() const;
    std::string export_gl_state() const;
    
    // Clear/reset
    void clear();
    void clear_call_stack();
    
    // Enable/disable tracking
    void set_enabled(bool enabled) { m_enabled = enabled; }
    bool is_enabled() const { return m_enabled; }

private:
    MemoryDebugger() = default;
    
    std::vector<CallStackEntry> m_call_stack;
    std::vector<AllocationInfo> m_allocations;
    std::unordered_map<unsigned int, GLObjectInfo> m_gl_objects;
    
    size_t m_total_allocated = 0;
    size_t m_total_deallocated = 0;
    int m_allocation_count = 0;
    int m_deallocation_count = 0;
    
    int m_current_depth = 0;
    int m_current_frame = 0;
    bool m_enabled = true;
    
    std::string format_address(void* ptr) const {
        std::ostringstream ss;
        ss << "0x" << std::hex << std::setfill('0') << std::setw(12) 
           << reinterpret_cast<uintptr_t>(ptr);
        return ss.str();
    }
    
    std::string format_timestamp(double time) const {
        int hours = static_cast<int>(time) / 3600;
        int minutes = (static_cast<int>(time) % 3600) / 60;
        int seconds = static_cast<int>(time) % 60;
        int millis = static_cast<int>((time - static_cast<int>(time)) * 1000);
        
        std::ostringstream ss;
        ss << std::setfill('0') << std::setw(2) << hours << ":"
           << std::setw(2) << minutes << ":"
           << std::setw(2) << seconds << "."
           << std::setw(3) << millis;
        return ss.str();
    }
    
    std::string format_size(size_t bytes) const {
        if (bytes < 1024) return std::to_string(bytes) + " B";
        if (bytes < 1024 * 1024) return std::to_string(bytes / 1024) + " KB";
        return std::to_string(bytes / (1024 * 1024)) + " MB";
    }
};

#define MEM_DEBUG_INIT(component) \
    MemoryDebugger::instance().log_init(component, this)

#define MEM_DEBUG_SHUTDOWN(component) \
    MemoryDebugger::instance().log_shutdown(component)

#define MEM_DEBUG_FUNCTION() \
    MemoryDebugger::instance().push_call(__FUNCTION__)

#define MEM_DEBUG_CALL(func, desc) \
    MemoryDebugger::instance().push_call(func, desc)

#define MEM_DEBUG_RETURN() \
    MemoryDebugger::instance().pop_call()

#define MEM_DEBUG_RETURN_VALUE(val) \
    MemoryDebugger::instance().pop_call(val)

#define MEM_DEBUG_PARAM(name, value) \
    MemoryDebugger::instance().log_parameter(name, value)

#define MEM_DEBUG_ALLOC(ptr, size, type, name) \
    MemoryDebugger::instance().track_allocation(ptr, size, type, name, __FILE__, __LINE__)

#define MEM_DEBUG_FREE(ptr) \
    MemoryDebugger::instance().track_deallocation(ptr)
