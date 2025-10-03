#include "utils/ResourceManager.h"
#include "core/Logger.h"
#include "core/Time.h"
#include <glad/glad.h>
#include <array>
#include <algorithm>
#include <cmath>

namespace PathTracing {

namespace {
    constexpr std::array<float, 24> QUAD_VERTICES = {
        -1.0f, -1.0f, 0.0f, 0.0f,
         1.0f, -1.0f, 1.0f, 0.0f,
         1.0f,  1.0f, 1.0f, 1.0f,
        -1.0f, -1.0f, 0.0f, 0.0f,
         1.0f,  1.0f, 1.0f, 1.0f,
        -1.0f,  1.0f, 0.0f, 1.0f
    };
}

AutoExposurePass::AutoExposurePass() {
    create_fullscreen_quad();
}

AutoExposurePass::~AutoExposurePass() {
    cleanup();
    
    if (m_quad_vao) {
        glDeleteVertexArrays(1, &m_quad_vao);
        glDeleteBuffers(1, &m_quad_vbo);
    }
}

void AutoExposurePass::initialize(int width, int height) {
    m_width = width;
    m_height = height;
    
    load_shaders();
    create_resources();
}

void AutoExposurePass::resize(int width, int height) {
    cleanup();
    
    m_width = width;
    m_height = height;
    
    create_resources();
}

void AutoExposurePass::create_resources() {
    glGenTextures(1, &m_luminance_texture);
    glBindTexture(GL_TEXTURE_2D, m_luminance_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R16F, m_width, m_height, 
                 0, GL_RED, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    
    int mip_width = m_width / 2;
    int mip_height = m_height / 2;
    m_mip_count = 0;
    
    while (mip_width > 1 && mip_height > 1 && m_mip_count < 8) {
        glGenTextures(1, &m_mip_chain[m_mip_count]);
        glBindTexture(GL_TEXTURE_2D, m_mip_chain[m_mip_count]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R16F, mip_width, mip_height, 
                     0, GL_RED, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        
        ++m_mip_count;
        mip_width /= 2;
        mip_height /= 2;
    }
    
    glGenFramebuffers(1, &m_fbo);
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void AutoExposurePass::load_shaders() {
    m_luminance_shader = ResourceManager::instance().loadShader(
        "luminance",
        "shaders/fullscreen.vert",
        "shaders/luminance.frag"
    );
    
    m_downsample_shader = ResourceManager::instance().loadShader(
        "downsample_luminance",
        "shaders/fullscreen.vert",
        "shaders/downsample_luminance.frag"
    );
}

void AutoExposurePass::compute_exposure(unsigned int input_hdr) {
    compute_average_luminance(input_hdr);
    
    float current_time = Time::getTime();
    float delta_time = current_time - m_last_time;
    m_last_time = current_time;
    
    adapt_exposure(delta_time);
}

void AutoExposurePass::compute_average_luminance(unsigned int input_hdr) {
    if (!m_luminance_shader || !m_luminance_shader->isValid()) {
        return;
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, 
                           GL_TEXTURE_2D, m_luminance_texture, 0);
    
    glViewport(0, 0, m_width, m_height);
    glClear(GL_COLOR_BUFFER_BIT);
    
    m_luminance_shader->use();
    m_luminance_shader->setInt("u_hdrTexture", 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, input_hdr);
    
    glBindVertexArray(m_quad_vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    
    m_luminance_shader->unuse();
    
    if (!m_downsample_shader || !m_downsample_shader->isValid()) {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        return;
    }
    
    m_downsample_shader->use();
    
    unsigned int prev_texture = m_luminance_texture;
    int prev_width = m_width;
    int prev_height = m_height;
    
    for (int i = 0; i < m_mip_count; ++i) {
        int mip_width = prev_width / 2;
        int mip_height = prev_height / 2;
        
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, 
                               GL_TEXTURE_2D, m_mip_chain[i], 0);
        
        glViewport(0, 0, mip_width, mip_height);
        glClear(GL_COLOR_BUFFER_BIT);
        
        m_downsample_shader->setInt("u_sourceTexture", 0);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, prev_texture);
        
        glBindVertexArray(m_quad_vao);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);
        
        prev_texture = m_mip_chain[i];
        prev_width = mip_width;
        prev_height = mip_height;
    }
    
    m_downsample_shader->unuse();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    
    if (m_mip_count > 0) {
        glBindTexture(GL_TEXTURE_2D, m_mip_chain[m_mip_count - 1]);
        
        float avg_luminance = 0.0f;
        glGetTexImage(GL_TEXTURE_2D, 0, GL_RED, GL_FLOAT, &avg_luminance);
        
        constexpr float key_value = 0.18f;
        m_target_exposure = key_value / std::max(avg_luminance, 0.001f);
        m_target_exposure = std::clamp(m_target_exposure, m_min_exposure, m_max_exposure);
        
        glBindTexture(GL_TEXTURE_2D, 0);
    }
}

void AutoExposurePass::adapt_exposure(float delta_time) {
    float lerp_factor = 1.0f - std::exp(-m_adaptation_speed * delta_time);
    m_current_exposure = m_current_exposure + (m_target_exposure - m_current_exposure) * lerp_factor;
}

void AutoExposurePass::create_fullscreen_quad() {
    glGenVertexArrays(1, &m_quad_vao);
    glGenBuffers(1, &m_quad_vbo);
    
    glBindVertexArray(m_quad_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_quad_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(QUAD_VERTICES), 
                 QUAD_VERTICES.data(), GL_STATIC_DRAW);
    
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);
    
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), 
                         reinterpret_cast<void*>(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    
    glBindVertexArray(0);
}

void AutoExposurePass::cleanup() {
    if (m_luminance_texture) {
        glDeleteTextures(1, &m_luminance_texture);
        m_luminance_texture = 0;
    }
    
    for (int i = 0; i < m_mip_count; ++i) {
        if (m_mip_chain[i]) {
            glDeleteTextures(1, &m_mip_chain[i]);
            m_mip_chain[i] = 0;
        }
    }
    m_mip_count = 0;
    
    if (m_fbo) {
        glDeleteFramebuffers(1, &m_fbo);
        m_fbo = 0;
    }
}

} // namespace PathTracing