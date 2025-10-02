#include "SpatialDenoiser.h"
#include "renderer/Shader.h"
#include "utils/ResourceManager.h"
#include "core/Logger.h"
#include <glad/glad.h>

namespace PathTracing {

SpatialDenoiser::SpatialDenoiser() {
    // Create quad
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
    
    LOG_INFO("SpatialDenoiser created");
}

SpatialDenoiser::~SpatialDenoiser() {
    if (m_temp_texture) glDeleteTextures(1, &m_temp_texture);
    if (m_temp_fbo) glDeleteFramebuffers(1, &m_temp_fbo);
    if (m_quad_vao) {
        glDeleteVertexArrays(1, &m_quad_vao);
        glDeleteBuffers(1, &m_quad_vbo);
    }
}

void SpatialDenoiser::initialize(int width, int height) {
    m_width = width;
    m_height = height;
    
    m_denoise_shader = ResourceManager::instance().loadShader(
        "spatial_denoise",
        "shaders/denoising/spatial_denoise.vert",
        "shaders/denoising/spatial_denoise.frag"
    );
    
    // Temp buffer
    glGenTextures(1, &m_temp_texture);
    glBindTexture(GL_TEXTURE_2D, m_temp_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, width, height, 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    
    glGenFramebuffers(1, &m_temp_fbo);
}

void SpatialDenoiser::resize(int width, int height) {
    if (m_temp_texture) glDeleteTextures(1, &m_temp_texture);
    if (m_temp_fbo) glDeleteFramebuffers(1, &m_temp_fbo);
    
    initialize(width, height);
}

void SpatialDenoiser::denoise(unsigned int input_texture, 
                              unsigned int output_texture,
                              int sample_count) {
    if (!m_denoise_shader || !m_denoise_shader->isValid()) return;
    
    // Simple bilateral filter (edge-aware blur)
    glBindFramebuffer(GL_FRAMEBUFFER, m_temp_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, output_texture, 0);
    glViewport(0, 0, m_width, m_height);
    
    m_denoise_shader->use();
    m_denoise_shader->setInt("u_inputTexture", 0);
    m_denoise_shader->setInt("u_sampleCount", sample_count);
    m_denoise_shader->setFloat("u_sigma_spatial", 2.0f);
    m_denoise_shader->setFloat("u_sigma_range", 0.5f);
    
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, input_texture);
    
    glBindVertexArray(m_quad_vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    
    m_denoise_shader->unuse();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

} // namespace PathTracing