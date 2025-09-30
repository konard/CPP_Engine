#include "CoreModule.h"
#include "core/Window.h"
#include "core/Input.h"
#include "core/Time.h"
#include "core/Logger.h"

namespace MiniGPU {

CoreModule::CoreModule() 
    : Module("Core", Priority::Critical) {}

CoreModule::~CoreModule() = default;

bool CoreModule::initialize() {
    LOG_INFO("Initializing Core Module...");
    
    try {
        init_window();
        init_input();
        init_time();
        
        m_initialized = true;
        LOG_INFO("Core Module initialized successfully");
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Core Module initialization failed: {}", e.what());
        return false;
    }
}

void CoreModule::shutdown() {
    LOG_INFO("Shutting down Core Module...");
    
    m_window.reset();
    m_initialized = false;
    
    LOG_INFO("Core Module shut down");
}

void CoreModule::update(float dt) {
    Time::update(dt);
    Input::update();
}

void CoreModule::init_window() {
    m_window = std::make_unique<Window>(1920, 1080, "MiniGPU Engine");
    LOG_INFO("Window created: 1920x1080");
}

void CoreModule::init_input() {
    Input::init(m_window->handle());
    LOG_INFO("Input system initialized");
}

void CoreModule::init_time() {
    Time::init();
    LOG_INFO("Time system initialized");
}

GLFWwindow* CoreModule::glfw_handle() const {
    return m_window ? m_window->handle() : nullptr;
}

bool CoreModule::should_close() const {
    return m_window ? m_window->shouldClose() : true;
}

void CoreModule::poll_events() {
    if (m_window) {
        m_window->pollEvents();
    }
}

void CoreModule::swap_buffers() {
    if (m_window) {
        m_window->swapBuffers();
    }
}

} // namespace MiniGPU