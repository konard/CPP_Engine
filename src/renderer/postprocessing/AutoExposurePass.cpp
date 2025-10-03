#include "renderer/postprocessing/AutoExposurePass.h"
#include "utils/ResourceManager.h"
#include "core/Logger.h"
#include "core/Time.h"
#include <glad/glad.h>
#include <cmath>
#include <array>

namespace PathTracing {

AutoExposurePass::AutoExposurePass() {
    create_fullscreen_quad();
    LOG_INFO("AutoExposurePass created");
}

AutoExposurePass::~AutoExposurePass() {
    cleanup_resources();
    
    if (m_quad_vao) {
        glDeleteVertexArrays(1, &m_quad_vao);
        glDeleteBuffers(1, &m_quad_vbo);
    }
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
        return 0.18f;
    }
    
    m_frame_counter++;
    if (m_frame_counter % 4 != 0 && m_cached_luminance > 0.0f) {
        return m_cached_luminance;
    }
    
    // Compute average luminance
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glViewport(0, 0, 1, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    
    m_luminance_shader->use();
    m_luminance_shader->setInt("u_hdrTexture", 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, input_hdr);
    
    glBindVertexArray(m_quad_vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    
    m_luminance_shader->unuse();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    
    // Read back luminance value
    float luminance = 0.18f;
    glBindTexture(GL_TEXTURE_2D, m_luminance_texture);
    glGetTexImage(GL_TEXTURE_2D, 0, GL_RED, GL_FLOAT, &luminance);
    glBindTexture(GL_TEXTURE_2D, 0);
    
    // Clamp to reasonable range
    luminance = std::clamp(luminance, 0.001f, 10.0f);
    
    m_cached_luminance = luminance;
    return luminance;
}

float AutoExposurePass::compute_exposure(float avg_luminance) {
    // exposure = key / avg_luminance
    constexpr float middle_gray = 0.18f;
    float target_exposure = middle_gray / (avg_luminance + 0.001f);
    
    float dt = 0.016f; // ~60 FPS
    float adaptation_speed = 2.0f;
    float t = 1.0f - std::exp(-adaptation_speed * dt);
    
    m_current_exposure = m_current_exposure * (1.0f - t) + target_exposure * t;
    
    m_current_exposure = std::clamp(m_current_exposure, 0.1f, 10.0f);
    
    return m_current_exposure;
}

void AutoExposurePass::create_fullscreen_quad() {
    constexpr std::array<float, 24> quad_vertices = {
        -1.0f, -1.0f, 0.0f, 0.0f,
         1.0f, -1.0f, 1.0f, 0.0f,
         1.0f,  1.0f, 1.0f, 1.0f,
        -1.0f, -1.0f, 0.0f, 0.0f,
         1.0f,  1.0f, 1.0f, 1.0f,
        -1.0f,  1.0f, 0.0f, 1.0f
    };
    
    glGenVertexArrays(1, &m_quad_vao);
    glGenBuffers(1, &m_quad_vbo);
    
    glBindVertexArray(m_quad_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_quad_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad_vertices),
                 quad_vertices.data(), GL_STATIC_DRAW);
    
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);
    
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float),
                         (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    
    glBindVertexArray(0);
}

void AutoExposurePass::cleanup_resources() {
    if (m_luminance_texture) glDeleteTextures(1, &m_luminance_texture);
    if (m_fbo) glDeleteFramebuffers(1, &m_fbo);
    
    m_luminance_texture = 0;
    m_fbo = 0;
}

} // namespace PathTracing