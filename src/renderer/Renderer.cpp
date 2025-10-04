#include "renderer/Renderer.h"
#include "renderer/pathtracing/PathTracingPipeline.h"
#include "renderer/ResourceManager.h"
#include "scene/Scene.h"
#include "scene/Object.h"
#include "scene/CameraBase.h"
#include "core/Logger.h"
#include "core/Time.h"

#include <glad/glad.h>
#include <cstring>

Renderer::Renderer() {
    m_pipeline = std::make_unique<PathTracing::PathTracingPipeline>();
    m_resource_manager = std::make_unique<ResourceManager>();
    
    std::memset(m_frame_times, 0, sizeof(m_frame_times));
    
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
    
    m_pipeline->set_use_fp16(true);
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
    
    m_draw_calls = 0;
    
    m_pipeline->render(scene, camera);
    
    m_frame_count++;
    update_fps();
}

void Renderer::clear() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void Renderer::update_fps() {
    const float current_time = Time::deltaTime();
    m_frame_times[m_frame_time_index] = current_time;
    m_frame_time_index = (m_frame_time_index + 1) % 60;
    
    float average_time = 0.0f;
    for (int i = 0; i < 60; i++) {
        average_time += m_frame_times[i];
    }
    average_time /= 60.0f;
    
    m_fps = average_time > 0.0f ? (1.0f / average_time) : 60.0f;
}

unsigned int Renderer::getOutputTexture() const {
    return m_pipeline->get_output_texture();
}

void Renderer::resetAccumulation() {
    m_pipeline->reset_accumulation();
}

// Quality settings
void Renderer::setSamplesPerFrame(int samples) {
    m_samples_per_pixel = samples;
    m_pipeline->set_samples_per_frame(samples);
}

void Renderer::setMaxBounces(int bounces) {
    m_max_bounces = bounces;
    m_pipeline->set_max_bounces(bounces);
}

void Renderer::setUseFP16(bool enable) {
    m_pipeline->set_use_fp16(enable);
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
    m_bloom_enabled = enable;
    m_pipeline->set_bloom_enabled(enable);
}

void Renderer::setDOF(bool enable) {
    m_dof_enabled = enable;
    m_pipeline->set_dof_enabled(enable);
}

void Renderer::setChromaticAberration(bool enable) {
    m_chromatic_aberration = enable;
    m_pipeline->set_chromatic_aberration(enable);
}

void Renderer::setVignette(bool enable) {
    m_vignette_enabled = enable;
    m_pipeline->set_vignette_enabled(enable);
}

void Renderer::setExposure(float exposure) {
    m_exposure = exposure;
    m_pipeline->set_exposure(exposure);
}

void Renderer::setFocusDistance(float distance) {
    m_focus_distance = distance;
    m_pipeline->set_focus_distance(distance);
}

void Renderer::setAperture(float aperture) {
    m_aperture = aperture;
    m_pipeline->set_aperture(aperture);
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

// Selection/Picking (stub for editor)
void Renderer::renderSelectionOutline(const Object& object, const MiniGPU::CameraBase& camera) {
    // TODO: Implement selection outline rendering
    (void)object;
    (void)camera;
}

void Renderer::renderHoverOutline(const Object& object, const MiniGPU::CameraBase& camera) {
    // TODO: Implement hover outline rendering
    (void)object;
    (void)camera;
}

void Renderer::reloadShaders() {
    LOG_INFO("Reloading all shaders...");
    m_resource_manager->reload_all_shaders();
    LOG_INFO("Shaders reloaded successfully");
}