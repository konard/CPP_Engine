#include "TonemapPass.h"
#include "renderer/Shader.h"
#include "utils/ResourceManager.h"
#include "core/Logger.h"
#include <glad/glad.h>

namespace PathTracing {

TonemapPass::TonemapPass() {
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
}

TonemapPass::~TonemapPass() {
    cleanup_resources();
    
    if (m_quad_vao) {
        glDeleteVertexArrays(1, &m_quad_vao);
        glDeleteBuffers(1, &m_quad_vbo);
    }
}

void TonemapPass::initialize(int width, int height) {
    m_width = width;
    m_height = height;
    
    m_shader = ResourceManager::instance().loadShader(
        "tonemap_aces", 
        "shaders/postprocess/tonemap.vert",
        "shaders/postprocess/tonemap.frag"
    );
}

void TonemapPass::resize(int width, int height) {
    m_width = width;
    m_height = height;
}

void TonemapPass::apply(unsigned int input_hdr, unsigned int output_ldr) {
    if (!m_shader || !m_shader->isValid()) {
        LOG_ERROR("Tonemap shader invalid");
        return;
    }
    
    m_shader->use();
    m_shader->setInt("u_hdrTexture", 0);
    m_shader->setInt("u_operator", static_cast<int>(m_operator));
    m_shader->setFloat("u_exposure", m_exposure);
    m_shader->setFloat("u_whitePoint", m_white_point);
    
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, input_hdr);
    
    glBindVertexArray(m_quad_vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    
    m_shader->unuse();
}

void TonemapPass::create_resources() {
    // Resources created in constructor
}

void TonemapPass::cleanup_resources() {
    // Shader managed by ResourceManager
}

} // namespace PathTracing