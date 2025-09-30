#pragma once

#include "Module.h"
#include "core/Logger.h"
#include <vector>
#include <unordered_map>
#include <memory>
#include <algorithm>

namespace MiniGPU {

class ModuleManager {
public:
    static ModuleManager& instance() {
        static ModuleManager inst;
        return inst;
    }

    template<typename T, typename... Args>
    T* register_module(Args&&... args) {
        auto module = std::make_unique<T>(std::forward<Args>(args)...);
        T* ptr = module.get();
        m_modules.push_back(std::move(module));
        m_module_map[ptr->name()] = ptr;
        sort_by_priority();
        return ptr;
    }

    bool initialize_all() {
        LOG_INFO("Initializing {} modules...", m_modules.size());
        
        for (auto& module : m_modules) {
            if (!module->is_enabled()) {
                LOG_INFO("Module '{}' disabled, skipping", module->name());
                continue;
            }
            
            LOG_INFO("Initializing module '{}'...", module->name());
            if (!module->initialize()) {
                LOG_ERROR("Failed to initialize module '{}'", module->name());
                return false;
            }
        }
        
        LOG_INFO("All modules initialized successfully");
        return true;
    }

    void shutdown_all() {
        LOG_INFO("Shutting down {} modules...", m_modules.size());
        
        for (auto it = m_modules.rbegin(); it != m_modules.rend(); ++it) {
            if ((*it)->is_initialized()) {
                LOG_INFO("Shutting down module '{}'...", (*it)->name());
                (*it)->shutdown();
            }
        }
        
        m_modules.clear();
        m_module_map.clear();
        LOG_INFO("All modules shut down");
    }

    void update_all(float dt) {
        for (auto& module : m_modules) {
            if (module->is_enabled() && module->is_initialized()) {
                module->update(dt);
            }
        }
    }

    Module* get(const std::string& name) {
        auto it = m_module_map.find(name);
        return it != m_module_map.end() ? it->second : nullptr;
    }

private:
    ModuleManager() = default;
    
    void sort_by_priority() {
        std::sort(m_modules.begin(), m_modules.end(),
            [](const auto& a, const auto& b) {
                return static_cast<int>(a->priority()) < static_cast<int>(b->priority());
            });
    }

    std::vector<std::unique_ptr<Module>> m_modules;
    std::unordered_map<std::string, Module*> m_module_map;
};

} // namespace MiniGPU