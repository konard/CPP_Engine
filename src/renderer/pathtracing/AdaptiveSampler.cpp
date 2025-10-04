#include "renderer/pathtracing/AdaptiveSampling.h"
#include "renderer/Shader.h"
#include "core/Logger.h"
#include <glad/glad.h>

namespace PathTracing {

AdaptiveSampling::AdaptiveSampling() {
    LOG_INFO("AdaptiveSampling created");
}

AdaptiveSampling::~AdaptiveSampling() {
    cleanup();
}

void AdaptiveSampling::initialize(int width, int height) {
    m_width = width;
    m_height = height;
    
    create_textures();
    
    glGenFramebuffers(1, &m_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, 
                          GL_TEXTURE_2D, m_variance_texture, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1,
                          GL_TEXTURE_2D, m_sample_count_texture, 0);
    
    GLenum buffers[] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
    glDrawBuffers(2, buffers);
    
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        LOG_ERROR("Adaptive sampling framebuffer incomplete");
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    
    LOG_INFO("AdaptiveSampling initialized: {}x{}", width, height);
}

void AdaptiveSampling::resize(int width, int height) {
    if (width == m_width && height == m_height) {
        return;
    }
    
    cleanup();
    initialize(width, height);
}

void AdaptiveSampling::create_textures() {
    glGenTextures(1, &m_variance_texture);
    glBindTexture(GL_TEXTURE_2D, m_variance_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R16F, m_width, m_height, 0,
                 GL_RED, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    
    glGenTextures(1, &m_sample_count_texture);
    glBindTexture(GL_TEXTURE_2D, m_sample_count_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R16UI, m_width, m_height, 0,
                 GL_RED_INTEGER, GL_UNSIGNED_SHORT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    
    glBindTexture(GL_TEXTURE_2D, 0);
}

void AdaptiveSampling::compute_variance(unsigned int color_texture,
                                       unsigned int history_texture,
                                       int frame_count) {
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glViewport(0, 0, m_width, m_height);
    
    
    // TODO: Load and bind variance computation shader
    // For now, just clear to sensible defaults
    
    glClearColor(0.01f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void AdaptiveSampling::cleanup() {
    if (m_variance_texture) {
        glDeleteTextures(1, &m_variance_texture);
        m_variance_texture = 0;
    }
    if (m_sample_count_texture) {
        glDeleteTextures(1, &m_sample_count_texture);
        m_sample_count_texture = 0;
    }
    if (m_fbo) {
        glDeleteFramebuffers(1, &m_fbo);
        m_fbo = 0;
    }
}

} // namespace PathTracing