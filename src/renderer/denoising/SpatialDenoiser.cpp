#include "renderer/denoising/SpatialDenoiser.h"
#include "utils/ResourceManager.h"
#include "core/Logger.h"
#include <glad/glad.h>
#include <array>

namespace PathTracing {

SpatialDenoiser::SpatialDenoiser() {
    create_fullscreen_quad();
    LOG_INFO("SpatialDenoiser created (bilateral filter)");
}

SpatialDenoiser::~SpatialDenoiser() {
    if (m_temp_fbo) glDeleteFramebuffers(1, &m_temp_fbo);
    if (m_quad_vao) {
        glDeleteVertexArrays(1, &m_quad_vao);
        glDeleteBuffers(1, &m_quad_vbo);
    }
}

void SpatialDenoiser::initialize(int width, int height) {
    m_width = width;
    m_height = height;
    
    load_shader();
    
    glGenFramebuffers(1, &m_temp_fbo);
    
    LOG_INFO("SpatialDenoiser initialized: {}x{}", width, height);
}

void SpatialDenoiser::resize(int width, int height) {
    if (m_temp_fbo) glDeleteFramebuffers(1, &m_temp_fbo);
    
    m_width = width;
    m_height = height;
    
    glGenFramebuffers(1, &m_temp_fbo);
}

void SpatialDenoiser::load_shader() {
    m_denoise_shader = ResourceManager::instance().loadShader(
        "spatial_denoise",
        "shaders/fullscreen.vert",
        "shaders/spatial_denoise.frag"
    );
}

void SpatialDenoiser::denoise(unsigned int input_texture, 
                              unsigned int output_texture,
                              int sample_count) {
    if (!m_denoise_shader || !m_denoise_shader->isValid()) {
        // Fallback: copy input to output
        glCopyImageSubData(input_texture, GL_TEXTURE_2D, 0, 0, 0, 0,
                          output_texture, GL_TEXTURE_2D, 0, 0, 0, 0,
                          m_width, m_height, 1);
        return;
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, m_temp_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, 
                           GL_TEXTURE_2D, output_texture, 0);
    glViewport(0, 0, m_width, m_height);
    
    m_denoise_shader->use();
    
    m_denoise_shader->setInt("u_inputTexture", 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, input_texture);
    
    // Adaptive parameters based on sample count
    float sigma_spatial = (sample_count < 16) ? 3.0f : 2.0f;
    float sigma_range = (sample_count < 16) ? 0.8f : 0.5f;
    
    m_denoise_shader->setInt("u_sampleCount", sample_count);
    m_denoise_shader->setFloat("u_sigma_spatial", sigma_spatial);
    m_denoise_shader->setFloat("u_sigma_range", sigma_range);
    m_denoise_shader->setVec2("u_texelSize", Vec2{
        1.0f / m_width, 
        1.0f / m_height
    });
    
    glBindVertexArray(m_quad_vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    
    m_denoise_shader->unuse();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void SpatialDenoiser::create_fullscreen_quad() {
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

} // namespace PathTracing