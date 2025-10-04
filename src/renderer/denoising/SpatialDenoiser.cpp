#include "SpatialDenoiser.h"
#include "utils/ResourceManager.h"
#include "core/Logger.h"
#include <glad/glad.h>
#include <array>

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

SpatialDenoiser::SpatialDenoiser() {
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

SpatialDenoiser::~SpatialDenoiser() {
    if (m_fbo) glDeleteFramebuffers(1, &m_fbo);
    if (m_temp_textures[0]) glDeleteTextures(2, m_temp_textures);
    if (m_quad_vao) {
        glDeleteVertexArrays(1, &m_quad_vao);
        glDeleteBuffers(1, &m_quad_vbo);
    }
}

void SpatialDenoiser::initialize(int width, int height) {
    m_width = width;
    m_height = height;
    
    load_shader();
    create_fullscreen_quad();
    
    for (int i = 0; i < 2; ++i) {
        glGenTextures(1, &m_temp_textures[i]);
        glBindTexture(GL_TEXTURE_2D, m_temp_textures[i]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, width, height, 
                     0, GL_RGBA, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
    
    glGenFramebuffers(1, &m_fbo);
    glBindTexture(GL_TEXTURE_2D, 0);
    
    LOG_INFO("Spatial denoiser initialized: {}x{}", width, height);
}

void SpatialDenoiser::resize(int width, int height) {
    if (m_temp_textures[0]) glDeleteTextures(2, m_temp_textures);
    
    m_width = width;
    m_height = height;
    
    for (int i = 0; i < 2; ++i) {
        glGenTextures(1, &m_temp_textures[i]);
        glBindTexture(GL_TEXTURE_2D, m_temp_textures[i]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, width, height, 
                     0, GL_RGBA, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    }
    
    glBindTexture(GL_TEXTURE_2D, 0);
}

void SpatialDenoiser::load_shader() {
    m_shader = Rendering::ResourceManager::instance().load_shader(
        "spatial_denoise",
        "shaders/fullscreen.vert",
        "shaders/spatial_denoise.frag"
    );
}

void SpatialDenoiser::denoise(unsigned int input_texture, 
                              unsigned int output_texture, 
                              int iterations) {
    if (!m_shader || !m_shader->isValid()) {
        return;
    }
    
    unsigned int src = input_texture;
    unsigned int dst = m_temp_textures[0];
    
    m_shader->use();
    
    for (int i = 0; i < iterations; ++i) {
        glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, 
                               GL_TEXTURE_2D, dst, 0);
        
        glViewport(0, 0, m_width, m_height);
        glClear(GL_COLOR_BUFFER_BIT);
        
        m_shader->setInt("u_inputTexture", 0);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, src);
        
        m_shader->setFloat("u_filterRadius", m_filter_radius);
        m_shader->setVec2("u_texelSize", Vec2{1.0f / m_width, 1.0f / m_height});
        
        glBindVertexArray(m_quad_vao);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);
        
        src = dst;
        dst = (dst == m_temp_textures[0]) ? m_temp_textures[1] : m_temp_textures[0];
    }
    
    m_shader->unuse();
    
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, 
                           GL_TEXTURE_2D, output_texture, 0);
    
    glBindTexture(GL_TEXTURE_2D, src);
    glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, m_width, m_height);
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void SpatialDenoiser::create_fullscreen_quad() {
    // Already created in constructor
}

} // namespace PathTracing