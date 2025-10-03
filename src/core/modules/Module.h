#pragma once

#include <string>

namespace MiniGPU {

class Module {
public:
    enum class Priority {
        Critical = 0,
        High = 1,
        Normal = 2,
        Low = 3
    };

    explicit Module(const std::string& name, Priority priority = Priority::Normal)
        : m_name(name), m_priority(priority) {}
    
    virtual ~Module() = default;

    virtual bool initialize() = 0;
    virtual void shutdown() = 0;
    virtual void update([[maybe_unused]] float dt) {}
    
    const std::string& name() const { return m_name; }
    Priority priority() const { return m_priority; }
    bool is_initialized() const { return m_initialized; }
    bool is_enabled() const { return m_enabled; }
    
    void enable() { m_enabled = true; }
    void disable() { m_enabled = false; }

protected:
    std::string m_name;
    Priority m_priority;
    bool m_initialized = false;
    bool m_enabled = true;
};

} // namespace MiniGPU