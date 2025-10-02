#include "renderer/Renderer.h"
#include "renderer/pathtracing/PathTracingPipeline.h"
#include "scene/Scene.h"
#include "scene/Object.h"
#include "core/Logger.h"
#include "core/Time.h"
#include <glad/glad.h>

Renderer::Renderer() {
    // Initialize path tracing pipeline
    m_pt_pipeline = std::make_unique<PathTracing::PathTracingPipeline>();
    m_pt_pipeline->initialize(
        static_cast<int>(m_viewportSize.x),
        static_cast<int>(m_viewportSize.y)
    );
    
    // Set default config (Interactive quality)
    PathTracing::PipelineConfig config;
    config.quality = PathTracing::Quality::Interactive;
    config.max_bounces = 8;
    config.target_spp = 32;
    config.enable_denoise = true;
    config.enable_bloom = true;
    m_pt_pipeline->set_config(config);
    
    createGrid();
    createDisplayTexture();
    
    LOG_INFO("Renderer initialized with PathTracingPipeline");
}

void Renderer::render(const Scene& scene, const MiniGPU::CameraBase& camera) {
    clear();
    
    switch (m_renderMode) {
        case RenderMode::PathTracing:
        case RenderMode::Lit: {
            // Main path tracing render
            m_pt_pipeline->render(scene, camera);
            
            // Copy PT output to display texture
            unsigned int pt_output = m_pt_pipeline->get_output_texture();
            
            glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);  // PT pipeline's internal FBO
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER, m_displayFramebuffer);
            
            // Blit or render fullscreen quad with PT output
            // For now, assume PT pipeline outputs to m_displayTexture directly
            
            break;
        }
        
        case RenderMode::Wireframe: {
            renderWireframeMode(scene, camera);
            break;
        }
        
        case RenderMode::Normals: {
            renderNormalsMode(scene, camera);
            break;
        }
        
        default:
            break;
    }
    
    // Always render grid in editor
    if (m_gridShader) {
        renderGrid(camera);
    }
    
    updateStats();
}

void Renderer::setRenderMode(RenderMode mode) {
    if (m_renderMode != mode) {
        m_renderMode = mode;
        resetAccumulation();
        LOG_INFO("Render mode changed to {}", 
                 static_cast<int>(mode));
    }
}

void Renderer::setSamplesPerPixel(int spp) {
    auto& config = m_pt_pipeline->config();
    if (config.target_spp != spp) {
        config.target_spp = spp;
        resetAccumulation();
    }
}

void Renderer::setMaxBounces(int bounces) {
    auto& config = m_pt_pipeline->config();
    if (config.max_bounces != bounces) {
        config.max_bounces = bounces;
        resetAccumulation();
    }
}

int Renderer::getSamplesPerPixel() const {
    return m_pt_pipeline->config().target_spp;
}

int Renderer::getMaxBounces() const {
    return m_pt_pipeline->config().max_bounces;
}

int Renderer::getAccumulatedSamples() const {
    return m_pt_pipeline->get_accumulated_samples();
}

unsigned int Renderer::getDisplayTexture() const {
    return m_displayTexture;
}

void Renderer::resetAccumulation() {
    m_pt_pipeline->reset_accumulation();
}

void Renderer::setViewportSize(int width, int height) {
    if (width == static_cast<int>(m_viewportSize.x) && 
        height == static_cast<int>(m_viewportSize.y)) return;
    
    m_viewportSize = Vec2{static_cast<float>(width), static_cast<float>(height)};
    
    // Resize path tracing pipeline
    m_pt_pipeline->resize(width, height);
    
    // Recreate display texture
    if (m_displayTexture) {
        glDeleteTextures(1, &m_displayTexture);
    }
    if (m_displayFramebuffer) {
        glDeleteFramebuffers(1, &m_displayFramebuffer);
    }
    createDisplayTexture();
    
    LOG_INFO("Viewport resized to {}x{}", width, height);
}