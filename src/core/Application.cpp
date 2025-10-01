#include "core/Application.h"
#include "core/modules/ModuleManager.h"
#include "modules/CoreModule.h"
#include "modules/RenderingModule.h"
#include "modules/SceneModule.h"
#include "modules/CameraModule.h"
#include "modules/EditorModule.h"
#include "core/Logger.h"
#include "core/Time.h"
#include "core/Window.h"           
#include "renderer/Renderer.h"    
#include "scene/Scene.h"          
#include "scene/CameraBase.h"    
#include "utils/FileWatcher.h"
#include <GLFW/glfw3.h>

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
    LOG_INFO("Initializing MiniGPU Engine (Modular Architecture with Camera System)");
    
    auto& mgr = MiniGPU::ModuleManager::instance();
    
    // Register core modules in dependency order
    m_core = mgr.register_module<MiniGPU::CoreModule>();
    m_rendering = mgr.register_module<MiniGPU::RenderingModule>();
    m_scene_module = mgr.register_module<MiniGPU::SceneModule>();
    m_camera_module = mgr.register_module<MiniGPU::CameraModule>();
    
    // Initialize core modules
    if (!mgr.initialize_all()) {
        throw std::runtime_error("Failed to initialize modules");
    }
    
    // Set up dependencies
    m_scene_module->set_camera_module(m_camera_module);
    
    // Register editor after other modules are ready
    m_editor = mgr.register_module<MiniGPU::EditorModule>(
        *m_core->window(),
        *m_rendering->renderer(),
        *m_scene_module->scene(),
        *m_camera_module
    );
    
    if (!m_editor->initialize()) {
        throw std::runtime_error("Failed to initialize editor");
    }
    
    // Setup file watcher for shader hot-reload
    m_file_watcher = new FileWatcher("shaders");
    m_file_watcher->setCallback([this](const std::string& path) {
        LOG_INFO("Shader changed: {}", path);
        m_rendering->reload_shaders();
    });
    
    // Setup window callbacks
    m_core->window()->setResizeCallback([this](int w, int h) {
        m_rendering->set_viewport_size(w, h);
        m_editor->on_window_resize(w, h);
        
        // Update camera aspect ratio
        if (m_camera_module && m_camera_module->get_active_camera()) {
            m_camera_module->get_active_camera()->settings().aspect_ratio = 
                static_cast<float>(w) / static_cast<float>(h);
        }
    });
    
    LOG_INFO("Engine initialized successfully with Camera Module");
}

void Application::run() {
    LOG_INFO("Starting main loop");
    
    while (m_running && m_core && !m_core->should_close()) {
        main_loop();
    }
    
    LOG_INFO("Main loop ended");
}

void Application::main_loop() {
    float current_time = static_cast<float>(glfwGetTime());
    float delta_time = current_time - m_last_frame_time;
    m_last_frame_time = current_time;
    
    // Poll events
    if (m_core) {
        m_core->poll_events();
    }
    
    // Update file watcher
    if (m_file_watcher) {
        m_file_watcher->update();
    }
    
    // Update all modules (including camera)
    auto& mgr = MiniGPU::ModuleManager::instance();
    mgr.update_all(delta_time);
    
    // Render scene with active camera
    if (m_rendering && m_scene_module && m_camera_module) {
        auto* renderer = m_rendering->renderer();
        auto* scene = m_scene_module->scene();
        auto* camera = m_camera_module->get_active_camera();
        
        if (renderer && scene && camera) {
            m_rendering->clear();
            
            // Set camera aspect ratio before rendering
            Window* window = m_core->window();
            if (window) {
                camera->settings().aspect_ratio = window->getAspectRatio();
            }
            
            // Render using camera
            m_rendering->render(*scene, *camera);
        }
    }
    
    // Render editor GUI
    if (m_editor && m_editor->is_initialized()) {
        m_editor->render();
    }
    
    // Swap buffers
    if (m_core) {
        m_core->swap_buffers();
    }
}

void Application::shutdown() {
    LOG_INFO("Shutting down MiniGPU Engine");
    
    delete m_file_watcher;
    m_file_watcher = nullptr;
    
    auto& mgr = MiniGPU::ModuleManager::instance();
    mgr.shutdown_all();
    
    LOG_INFO("Shutdown complete");
}