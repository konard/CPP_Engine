#include "modules/RenderingModule.h"
#include "renderer/Renderer.h"
#include "scene/Scene.h"
#include "scene/CameraBase.h"  
#include "core/Logger.h"

namespace MiniGPU {

RenderingModule::RenderingModule()
    : Module("Rendering", Priority::High) {}

RenderingModule::~RenderingModule() = default;

bool RenderingModule::initialize() {
    LOG_INFO("Initializing Rendering Module");
    
    try {
        m_renderer = std::make_unique<Renderer>();
        m_initialized = true;
        LOG_INFO("Rendering Module initialized");
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Rendering Module init failed: {}", e.what());
        return false;
    }
}

void RenderingModule::shutdown() {
    LOG_INFO("Shutting down Rendering Module");
    m_renderer.reset();
    m_initialized = false;
}

void RenderingModule::render(const Scene& scene, const MiniGPU::CameraBase& camera) {
    if (!m_renderer) {
        LOG_ERROR("Renderer is null!");
        return;
    }
    
    try {
        m_renderer->render(scene, camera);
    } catch (const std::exception& e) {
        LOG_ERROR("Render error: {}", e.what());
    }
}

void RenderingModule::clear() {
    if (!m_renderer) {
        return;
    }
    
    try {
        m_renderer->clear();
    } catch (const std::exception& e) {
        LOG_ERROR("Clear error: {}", e.what());
    }
}

void RenderingModule::set_viewport_size(int width, int height) {
    if (m_renderer) {
        m_renderer->setViewportSize(width, height);
    }
}

void RenderingModule::reload_shaders() {
    if (m_renderer) {
        m_renderer->reloadShaders();
        LOG_INFO("Shaders reloaded");
    }
}

} // namespace MiniGPU