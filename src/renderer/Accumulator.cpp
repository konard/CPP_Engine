#include "Accumulator.h"
#include "Shader.h"
#include "core/Logger.h"
#include "utils/ResourceManager.h"
#include <glad/glad.h>

Accumulator::Accumulator() {
    // Create fullscreen quad
    float quad_vertices[] = {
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
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad_vertices), quad_vertices, GL_STATIC_DRAW);
    
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    
    glBindVertexArray(0);
    
    LOG_INFO("Accumulator initialized");
}

Accumulator::~Accumulator() {
    cleanup_resources();
    
    if (m_quad_vao) {
        glDeleteVertexArrays(1, &m_quad_vao);
        glDeleteBuffers(1, &m_quad_vbo);
    }
}

void Accumulator::initialize(int width, int height) {
    if (m_width == width && m_height == height && m_accum_texture != 0) {
        return;
    }
    
    cleanup_resources();
    
    m_width = width;
    m_height = height;
    
    create_resources();
    reset();
    
}

void Accumulator::resize(int width, int height) {
    initialize(width, height);
}

void Accumulator::create_resources() {
    // Create HDR accumulation texture (RGBA32F for high precision)
    glGenTextures(1, &m_accum_texture);
    glBindTexture(GL_TEXTURE_2D, m_accum_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, m_width, m_height, 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);
    
    // Create framebuffer
    glGenFramebuffers(1, &m_accum_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_accum_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_accum_texture, 0);
    
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        LOG_ERROR("Accumulation framebuffer incomplete!");
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    
    // Load accumulation shader
    m_accum_shader = ResourceManager::instance().loadShader(
        "accum_blit", "shaders/accum_blit.vert", "shaders/accum_blit.frag");
}

void Accumulator::cleanup_resources() {
    if (m_accum_texture) {
        glDeleteTextures(1, &m_accum_texture);
        m_accum_texture = 0;
    }
    
    if (m_accum_fbo) {
        glDeleteFramebuffers(1, &m_accum_fbo);
        m_accum_fbo = 0;
    }
}

void Accumulator::reset() {
    if (!m_accum_fbo) return;
    
    // Clear accumulation buffer to black
    glBindFramebuffer(GL_FRAMEBUFFER, m_accum_fbo);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    
    m_sample_count = 0;
    m_needs_reset = false;
    
    LOG_DEBUG("Accumulation buffer reset");
}

void Accumulator::accumulate(unsigned int source_texture) {
    if (!m_accum_shader || !m_accum_shader->isValid()) {
        LOG_ERROR("Accumulation shader invalid!");
        return;
    }
    
    if (m_needs_reset) {
        reset();
    }
    
    // Bind accumulation FBO
    glBindFramebuffer(GL_FRAMEBUFFER, m_accum_fbo);
    
    // CRITICAL: Use additive blending to accumulate samples
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);
    glBlendEquation(GL_FUNC_ADD);
    
    // Blit source texture to accumulation buffer
    m_accum_shader->use();
    m_accum_shader->setInt("u_source_texture", 0);
    
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, source_texture);
    
    glBindVertexArray(m_quad_vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    
    m_accum_shader->unuse();
    
    glDisable(GL_BLEND);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}