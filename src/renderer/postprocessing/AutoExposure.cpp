#include "renderer/postprocessing/AutoExposure.h"
#include "core/Logger.h"
#include <glad/glad.h>
#include <cmath>
#include <vector>

namespace PathTracing {

AutoExposure::AutoExposure() {
    LOG_INFO("AutoExposure created");
}

AutoExposure::~AutoExposure() {
    cleanup();
}

void AutoExposure::initialize(int width, int height) {
    m_width = width;
    m_height = height;
    
    create_mipmap_chain();
    
    glGenFramebuffers(1, &m_fbo);
    
    LOG_INFO("AutoExposure initialized: {}x{}", width, height);
}

void AutoExposure::resize(int width, int height) {
    if (width == m_width && height == m_height) {
        return;
    }
    
    cleanup();
    initialize(width, height);
}

void AutoExposure::create_mipmap_chain() {
    glGenTextures(1, &m_luminance_texture);
    glBindTexture(GL_TEXTURE_2D, m_luminance_texture);
    
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R16F, m_width, m_height, 0,
                 GL_RED, GL_FLOAT, nullptr);
    
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    
    glGenerateMipmap(GL_TEXTURE_2D);
    
    glBindTexture(GL_TEXTURE_2D, 0);
}

float AutoExposure::compute_average_luminance(unsigned int texture) {
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                          GL_TEXTURE_2D, m_luminance_texture, 0);
    
    glViewport(0, 0, m_width, m_height);
    
    // TODO: Use compute shader to extract luminance
    // For now, use CPU readback from smallest mip level
    
    glBindTexture(GL_TEXTURE_2D, texture);
    glGenerateMipmap(GL_TEXTURE_2D);
    
    int mip_level = static_cast<int>(std::log2(std::min(m_width, m_height)));
    
    std::vector<float> data(4);
    glGetTexImage(GL_TEXTURE_2D, mip_level, GL_RGBA, GL_FLOAT, data.data());
    
    float luminance = 0.2126f * data[0] + 0.7152f * data[1] + 0.0722f * data[2];
    luminance = std::clamp(luminance, m_min_luminance, m_max_luminance);
    
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    
    return luminance;
}

float AutoExposure::compute_exposure(unsigned int hdr_texture) {
    float avg_luminance = compute_average_luminance(hdr_texture);
    
    // EV100 calculation
    float ev100 = std::log2(avg_luminance * 100.0f / 12.5f);
    m_target_exposure = 1.0f / (std::pow(2.0f, ev100) * 1.2f);
    
    // Smooth adaptation
    float dt = 1.0f / 60.0f; // Assume 60 FPS
    float adaptation_factor = 1.0f - std::exp(-m_adaptation_speed * dt);
    
    m_current_exposure = m_current_exposure + 
                        (m_target_exposure - m_current_exposure) * adaptation_factor;
    
    return m_current_exposure;
}

void AutoExposure::cleanup() {
    if (m_luminance_texture) {
        glDeleteTextures(1, &m_luminance_texture);
        m_luminance_texture = 0;
    }
    if (m_fbo) {
        glDeleteFramebuffers(1, &m_fbo);
        m_fbo = 0;
    }
}

} // namespace PathTracing