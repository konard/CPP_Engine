#include "Application.h"
#include "core/modules/ModuleManager.h"
#include "modules/CoreModule.h"
#include "modules/RenderingModule.h"
#include "modules/SceneModule.h"
#include "modules/EditorModule.h"
#include "core/Logger.h"
#include "core/Time.h"
#include "core/Window.h"        
#include "renderer/Renderer.h" 
#include "scene/Scene.h"        
#include "scene/Camera.h"       
#include "utils/FileWatcher.h"
#include <GLFW/glfw3.h>
#include <memory>

Application* Application::s_instance = nullptr;

Application::Application() {
    s_instance = this;
    init_modules();
}

Application::~Application() {
    shutdown();
    s_instance = nullptr;
}

void Application::init_modules() {
    LOG_INFO("Initializing MiniGPU Engine (Modular Architecture)");
    
    auto& mgr = MiniGPU::ModuleManager::instance();
    
    // Register core modules
    m_core = mgr.register_module<MiniGPU::CoreModule>();
    m_rendering = mgr.register_module<MiniGPU::RenderingModule>();
    m_scene_module = mgr.register_module<MiniGPU::SceneModule>();
    
    // Initialize modules
    if (!mgr.initialize_all()) {
        throw std::runtime_error("Failed to initialize modules");
    }
    
    // Register editor after other modules are ready
    m_editor = mgr.register_module<MiniGPU::EditorModule>(
        *m_core->window(),
        *m_rendering->renderer(),
        *m_scene_module->scene(),
        *m_scene_module->camera()
    );
    
    if (!m_editor->initialize()) {
        throw std::runtime_error("Failed to initialize editor");
    }
    
    // Setup file watcher
    m_file_watcher = new FileWatcher("shaders");
    m_file_watcher->setCallback([this](const std::string& path) {
        LOG_INFO("Shader changed: {}", path);
        m_rendering->reload_shaders();
    });
    
    // Setup window callbacks
    m_core->window()->setResizeCallback([this](int w, int h) {
        m_rendering->set_viewport_size(w, h);
        m_editor->on_window_resize(w, h);
    });
    
    LOG_INFO("Engine initialized successfully");
}

void Application::run() {
    LOG_INFO("Starting main loop");
    
    while (m_running && m_core && !m_core->should_close()) {
        main_loop();
    }
    
    LOG_INFO("Main loop ended");
}

void Application::main_loop() {
    static int frame_count = 0;
    frame_count++;
    
    // Лог каждые 60 кадров
    if (frame_count % 60 == 0) {
        LOG_DEBUG("Frame {}", frame_count);
    }
    
    float current_time = static_cast<float>(glfwGetTime());
    float delta_time = current_time - m_last_frame_time;
    m_last_frame_time = current_time;
    
    LOG_DEBUG("Step 1: Poll events");
    if (m_core) {
        m_core->poll_events();
    }
    
    LOG_DEBUG("Step 2: Update file watcher");
    if (m_file_watcher) {
        m_file_watcher->update();
    }
    
    LOG_DEBUG("Step 3: Update modules");
    auto& mgr = MiniGPU::ModuleManager::instance();
    mgr.update_all(delta_time);
    
    LOG_DEBUG("Step 4: Render scene");
    if (m_rendering && m_scene_module) {
        auto* renderer = m_rendering->renderer();
        auto* scene = m_scene_module->scene();
        auto* camera = m_scene_module->camera();
        
        if (renderer && scene && camera) {
            m_rendering->clear();
            m_rendering->render(*scene, *camera);
        }
    }
    
    LOG_DEBUG("Step 5: Render editor");
    if (m_editor && m_editor->is_initialized()) {
        m_editor->render();
    }
    
    LOG_DEBUG("Step 6: Swap buffers");
    if (m_core) {
        m_core->swap_buffers();
    }
    
    LOG_DEBUG("Frame complete");
}

void Application::shutdown() {
    LOG_INFO("Shutting down MiniGPU Engine");
    
    delete m_file_watcher;
    m_file_watcher = nullptr;
    
    auto& mgr = MiniGPU::ModuleManager::instance();
    mgr.shutdown_all();
    
    LOG_INFO("Shutdown complete");
}