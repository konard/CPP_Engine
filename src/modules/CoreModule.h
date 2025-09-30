#pragma once

#include "core/modules/Module.h"
#include <memory>

// Forward declarations
class Window;
struct GLFWwindow;

namespace MiniGPU {

/**
 * @brief Core module - manages fundamental engine systems
 * 
 * Handles:
 * - Window management
 * - Input system
 * - Time system
 * - Logger (already initialized before modules)
 */
class CoreModule : public Module {
public:
    CoreModule();
    ~CoreModule() override;

    bool initialize() override;
    void shutdown() override;
    void update(float dt) override;

    // Access to core systems
    Window* window() const { return m_window.get(); }
    GLFWwindow* glfw_handle() const;
    
    bool should_close() const;
    void poll_events();
    void swap_buffers();

private:
    void init_window();
    void init_input();
    void init_time();

    std::unique_ptr<Window> m_window;
    bool m_running = true;
};

} // namespace MiniGPU