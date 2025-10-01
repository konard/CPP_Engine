#include "modules/SceneModule.h"
#include "modules/CameraModule.h"
#include "scene/Scene.h"
#include "core/Logger.h"

namespace MiniGPU {

SceneModule::SceneModule()
    : Module("Scene", Priority::Normal) {}

SceneModule::~SceneModule() = default;

bool SceneModule::initialize() {
    LOG_INFO("Initializing Scene Module");
    
    try {
        m_scene = std::make_unique<Scene>();
        m_scene->createDefaultScene();
        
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
    m_initialized = false;
}

void SceneModule::update(float dt) {
    if (m_scene) {
        m_scene->update(dt);
    }
}

} // namespace MiniGPU