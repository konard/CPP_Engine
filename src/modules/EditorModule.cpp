#include "EditorModule.h"
#include "editor/Editor.h"
#include "core/Window.h"
#include "renderer/Renderer.h"
#include "scene/Scene.h"
#include "scene/Camera.h"
#include "core/Logger.h"

namespace MiniGPU {

EditorModule::EditorModule(Window& window, Renderer& renderer, 
                           Scene& scene, Camera& camera)
    : Module("Editor", Priority::Normal)
    , m_window(window)
    , m_renderer(renderer)
    , m_scene(scene)
    , m_camera(camera) {}

EditorModule::~EditorModule() = default;

bool EditorModule::initialize() {
    LOG_INFO("Initializing Editor Module");
    
    try {
        m_editor = std::make_unique<Editor>(m_window, m_renderer, m_scene, m_camera);
        m_initialized = true;
        LOG_INFO("Editor Module initialized");
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Editor Module init failed: {}", e.what());
        return false;
    }
}

void EditorModule::shutdown() {
    LOG_INFO("Shutting down Editor Module");
    m_editor.reset();
    m_initialized = false;
}

void EditorModule::update(float dt) {
    if (m_editor) {
        m_editor->update(dt);
    }
}

void EditorModule::render() {
    if (m_editor) {
        m_editor->render();
    }
}

void EditorModule::on_window_resize(int width, int height) {
    if (m_editor) {
        m_editor->onWindowResize(width, height);
    }
}

} // namespace MiniGPU