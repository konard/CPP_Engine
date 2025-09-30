#include "SceneModule.h"
#include "scene/Scene.h"
#include "scene/Camera.h"
#include "core/Logger.h"

namespace MiniGPU {

SceneModule::SceneModule()
    : Module("Scene", Priority::Normal) {}

SceneModule::~SceneModule() = default;

bool SceneModule::initialize() {
    LOG_INFO("Initializing Scene Module");
    
    try {
        m_scene = std::make_unique<Scene>();
        m_camera = std::make_unique<Camera>();
        
        m_scene->createDefaultScene();
        m_camera->setPosition({5, 5, 5});
        m_camera->lookAt({0, 0, 0});
        
        m_initialized = true;
        LOG_INFO("Scene Module initialized");
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Scene Module init failed: {}", e.what());
        return false;
    }
}

void SceneModule::shutdown() {
    LOG_INFO("Shutting down Scene Module");
    m_scene.reset();
    m_camera.reset();
    m_initialized = false;
}

void SceneModule::update(float dt) {
    if (m_scene) {
        m_scene->update(dt);
    }
    if (m_camera) {
        m_camera->update(dt);
    }
}

} // namespace MiniGPU