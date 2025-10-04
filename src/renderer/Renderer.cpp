#include "renderer/Renderer.h"
#include "renderer/pathtracing/PathTracingPipeline.h"
#include "renderer/ResourceManager.h"
#include "scene/Scene.h"
#include "scene/CameraBase.h"
#include "core/Logger.h"

#include <glad/glad.h>

Renderer::Renderer() {
    m_pipeline = std::make_unique<PathTracing::PathTracingPipeline>();
    m_resource_manager = std::make_unique<ResourceManager>();
    
    LOG_INFO("Renderer V2 created");
}

Renderer::~Renderer() = default;

void Renderer::initialize(int width, int height) {
    m_width = width;
    m_height = height;
    
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
    
    m_pipeline->initialize(width, height);
    m_resource_manager->initialize();
    
    // Enable FP16 by default for 50% memory savings
    m_pipeline->set_use_fp16(true);
    
    // Enable adaptive sampling by default
    m_pipeline->set_adaptive_sampling(true);
    
    LOG_INFO("Renderer initialized: {}x{}", width, height);
}

void Renderer::resize(int width, int height) {
    if (width == m_width && height == m_height) {
        return;
    }
    
    m_width = width;
    m_height = height;
    
    glViewport(0, 0, width, height);
    m_pipeline->resize(width, height);
    
    LOG_INFO("Renderer resized: {}x{}", width, height);
}

void Renderer::render(const Scene& scene, const MiniGPU::CameraBase& camera) {
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    m_pipeline->render(scene, camera);
    
    m_frame_count++;
}

unsigned int Renderer::getOutputTexture() const {
    return m_pipeline->get_output_texture();
}

void Renderer::resetAccumulation() {
    m_pipeline->reset_accumulation();
}

// Denoising
void Renderer::setDenoise(bool enable) {
    m_pipeline->set_denoise_enabled(enable);
}

bool Renderer::isDenoiseEnabled() const {
    return m_pipeline->is_denoise_enabled();
}

bool Renderer::hasOIDN() const {
    return m_pipeline->has_oidn();
}

// Adaptive Sampling
void Renderer::setAdaptiveSampling(bool enable) {
    m_pipeline->set_adaptive_sampling(enable);
}

bool Renderer::isAdaptiveSamplingEnabled() const {
    return m_pipeline->is_adaptive_sampling();
}

// Auto Exposure
void Renderer::setAutoExposure(bool enable) {
    m_pipeline->set_auto_exposure(enable);
}

bool Renderer::isAutoExposureEnabled() const {
    return m_pipeline->is_auto_exposure();
}

// Post-processing
void Renderer::setBloom(bool enable) {
    m_pipeline->set_bloom_enabled(enable);
}

void Renderer::setDOF(bool enable) {
    m_pipeline->set_dof_enabled(enable);
}

void Renderer::setChromaticAberration(bool enable) {
    m_pipeline->set_chromatic_aberration(enable);
}

void Renderer::setVignette(bool enable) {
    m_pipeline->set_vignette_enabled(enable);
}

void Renderer::setExposure(float exposure) {
    m_pipeline->set_exposure(exposure);
}

void Renderer::setFocusDistance(float distance) {
    m_pipeline->set_focus_distance(distance);
}

void Renderer::setAperture(float aperture) {
    m_pipeline->set_aperture(aperture);
}

// Render settings
void Renderer::setSamplesPerFrame(int samples) {
    m_pipeline->set_samples_per_frame(samples);
}

void Renderer::setMaxBounces(int bounces) {
    m_pipeline->set_max_bounces(bounces);
}

void Renderer::setUseFP16(bool enable) {
    m_pipeline->set_use_fp16(enable);
    if (enable) {
        LOG_INFO("FP16 buffers enabled (50% memory reduction)");
    } else {
        LOG_INFO("FP32 buffers enabled (full precision)");
    }
}

// Performance metrics
int Renderer::getAccumulatedFrames() const {
    return m_pipeline->get_accumulated_frames();
}

float Renderer::getRenderTime() const {
    return m_pipeline->get_render_time();
}

float Renderer::getDenoiseTime() const {
    return m_pipeline->get_denoise_time();
}

void Renderer::reloadShaders() {
    LOG_INFO("Reloading all shaders...");
    m_resource_manager->reload_all_shaders();
    LOG_INFO("Shaders reloaded successfully");
}