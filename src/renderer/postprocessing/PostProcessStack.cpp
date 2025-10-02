#include "PostProcessStack.h"
#include "TonemapPass.h"
#include "BloomPass.h"
#include "DOFPass.h"
#include "AutoExposurePass.h"
#include "core/Logger.h"
#include <glad/glad.h>

namespace PathTracing {

PostProcessStack::PostProcessStack() {
    m_tonemap = std::make_unique<TonemapPass>();
    m_bloom = std::make_unique<BloomPass>();
    m_dof = std::make_unique<DOFPass>();
    m_auto_exposure = std::make_unique<AutoExposurePass>();
    
    LOG_INFO("PostProcessStack created");
}

PostProcessStack::~PostProcessStack() {
    cleanup_buffers();
}

void PostProcessStack::initialize(int width, int height) {
    m_width = width;
    m_height = height;
    
    m_tonemap->initialize(width, height);
    m_bloom->initialize(width, height);
    m_dof->initialize(width, height);
    m_auto_exposure->initialize(width, height);
    
    create_intermediate_buffers();
    
    LOG_INFO("PostProcessStack initialized: {}x{}", width, height);
}

void PostProcessStack::resize(int width, int height) {
    m_width = width;
    m_height = height;
    
    m_tonemap->resize(width, height);
    m_bloom->resize(width, height);
    m_dof->resize(width, height);
    m_auto_exposure->resize(width, height);
    
    cleanup_buffers();
    create_intermediate_buffers();
}

void PostProcessStack::create_intermediate_buffers() {
    // Temporary HDR buffers (ping-pong for multi-pass effects)
    glGenTextures(1, &m_temp_texture_a);
    glBindTexture(GL_TEXTURE_2D, m_temp_texture_a);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, m_width, m_height, 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    
    glGenTextures(1, &m_temp_texture_b);
    glBindTexture(GL_TEXTURE_2D, m_temp_texture_b);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, m_width, m_height, 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    
    glGenFramebuffers(1, &m_temp_fbo);
    
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void PostProcessStack::cleanup_buffers() {
    if (m_temp_texture_a) glDeleteTextures(1, &m_temp_texture_a);
    if (m_temp_texture_b) glDeleteTextures(1, &m_temp_texture_b);
    if (m_temp_fbo) glDeleteFramebuffers(1, &m_temp_fbo);
    
    m_temp_texture_a = 0;
    m_temp_texture_b = 0;
    m_temp_fbo = 0;
}

void PostProcessStack::process(unsigned int hdr_texture, unsigned int output_texture) {
    // Pipeline: HDR input → Bloom → Auto-exposure → Tonemap → DOF → output
    
    unsigned int current = hdr_texture;
    
    if (m_bloom_enabled) {
        glBindFramebuffer(GL_FRAMEBUFFER, m_temp_fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_temp_texture_a, 0);
        glViewport(0, 0, m_width, m_height);
        
        m_bloom->apply(current, m_temp_texture_a);
        current = m_temp_texture_a;
    }
    
    float adaptive_exposure = 1.0f;
    if (m_auto_exposure_enabled) {
        adaptive_exposure = m_auto_exposure->calculate(current, 0.016f);  // 60 FPS delta
        m_tonemap->set_exposure(adaptive_exposure);
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, m_temp_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_temp_texture_b, 0);
    glViewport(0, 0, m_width, m_height);
    
    m_tonemap->apply(current, m_temp_texture_b);
    current = m_temp_texture_b;
    

    if (m_dof_enabled) {
        glBindFramebuffer(GL_FRAMEBUFFER, m_temp_fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, output_texture, 0);
        glViewport(0, 0, m_width, m_height);
        
        m_dof->apply(current, output_texture);
    } else {
        // Copy to output
        glBindFramebuffer(GL_READ_FRAMEBUFFER, m_temp_fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, current, 0);
        
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);  // Assume output is bound externally
        glBlitFramebuffer(0, 0, m_width, m_height, 0, 0, m_width, m_height,
                         GL_COLOR_BUFFER_BIT, GL_NEAREST);
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void PostProcessStack::set_bloom_enabled(bool enabled) {
    m_bloom_enabled = enabled;
}

void PostProcessStack::set_dof_enabled(bool enabled) {
    m_dof_enabled = enabled;
}

void PostProcessStack::set_auto_exposure_enabled(bool enabled) {
    m_auto_exposure_enabled = enabled;
}

void PostProcessStack::set_exposure(float exposure) {
    m_tonemap->set_exposure(exposure);
}

void PostProcessStack::set_bloom_intensity(float intensity) {
    m_bloom->set_intensity(intensity);
}

void PostProcessStack::set_dof_focus_distance(float distance) {
    m_dof->set_focus_distance(distance);
}

void PostProcessStack::set_dof_aperture(float aperture) {
    m_dof->set_aperture(aperture);
}

} // namespace PathTracing