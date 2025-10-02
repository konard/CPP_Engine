#include "renderer/postprocessing/AutoExposurePass.h"
#include "utils/ResourceManager.h"
#include "core/Logger.h"
#include "core/Time.h"
#include <glad/glad.h>
#include <cmath>

namespace PathTracing {

AutoExposurePass::AutoExposurePass() {
    LOG_INFO("AutoExposurePass created");
}

AutoExposurePass::~AutoExposurePass() {
    cleanup_resources();
}

void AutoExposurePass::initialize(int width, int height) {
    m_width = width;
    m_height = height;
    
    load_shader();
    create_luminance_buffers();
    
    LOG_INFO("AutoExposurePass initialized: {}x{}", width, height);
}

void AutoExposurePass::resize(int width, int height) {
    cleanup_resources();
    
    m_width = width;
    m_height = height;
    
    create_luminance_buffers();
}

void AutoExposurePass::load_shader() {
    m_luminance_shader = ResourceManager::instance().loadShader(
        "luminance",
        "shaders/fullscreen.vert",
        "shaders/luminance.frag"
    );
}

void AutoExposurePass::create_luminance_buffers() {
    // Create 1x1 texture for average luminance
    glGenTextures(1, &m_luminance_texture);
    glBindTexture(GL_TEXTURE_2D, m_luminance_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R16F, 1, 1, 0, GL_RED, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindTexture(GL_TEXTURE_2D, 0);
    
    glGenFramebuffers(1, &m_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, 
                           GL_TEXTURE_2D, m_luminance_texture, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

float AutoExposurePass::compute_luminance(unsigned int input_hdr) {
    if (!m_luminance_shader || !m_luminance_shader->isValid()) {
        return 0.18f;  // Default middle gray
    }
    
    // Compute average luminance (simplified - in production use mip-map chain)
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glViewport(0, 0, 1, 1);
    
    m_luminance_shader->use();
    m_luminance_shader->setInt("u_hdrTexture", 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, input_hdr);
    
    // Render to 1x1 texture (GPU averages for us with bilinear filtering)
    // In production: use compute shader with parallel reduction
    
    m_luminance_shader->unuse();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    
    // Read back luminance value
    float luminance = 0.18f;
    glBindTexture(GL_TEXTURE_2D, m_luminance_texture);
    glGetTexImage(GL_TEXTURE_2D, 0, GL_RED, GL_FLOAT, &luminance);
    glBindTexture(GL_TEXTURE_2D, 0);
    
    return luminance;
}

float AutoExposurePass::compute_exposure(float avg_luminance) {
    if (avg_luminance <= 0.0f) return m_current_exposure;
    
    // EV100 based auto-exposure (like Unreal Engine)
    float target_exposure = m_target_luminance / avg_luminance;
    
    // Clamp to reasonable range
    target_exposure = std::clamp(target_exposure, m_min_exposure, m_max_exposure);
    
    // Smooth adaptation over time
    float dt = Time::deltaTime();
    float adaptation_factor = 1.0f - std::exp(-dt * m_adaptation_speed);
    m_current_exposure = m_current_exposure + (target_exposure - m_current_exposure) * adaptation_factor;
    
    return m_current_exposure;
}

void AutoExposurePass::set_min_exposure(float min_exp) {
    m_min_exposure = min_exp;
}

void AutoExposurePass::set_max_exposure(float max_exp) {
    m_max_exposure = max_exp;
}

void AutoExposurePass::set_adaptation_speed(float speed) {
    m_adaptation_speed = speed;
}

void AutoExposurePass::cleanup_resources() {
    if (m_luminance_texture) glDeleteTextures(1, &m_luminance_texture);
    if (m_fbo) glDeleteFramebuffers(1, &m_fbo);
    
    m_luminance_texture = 0;
    m_fbo = 0;
}
