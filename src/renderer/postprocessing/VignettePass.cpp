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

VignettePass::VignettePass() {
    create_fullscreen_quad();
}

VignettePass::~VignettePass() {
    if (m_fbo) glDeleteFramebuffers(1, &m_fbo);
    if (m_quad_vao) {
        glDeleteVertexArrays(1, &m_quad_vao);
        glDeleteBuffers(1, &m_quad_vbo);
    }
}

void VignettePass::initialize(int width, int height) {
    m_width = width;
    m_height = height;
    
    load_shader();
    glGenFramebuffers(1, &m_fbo);
}

void VignettePass::resize(int width, int height) {
    m_width = width;
    m_height = height;
}

void VignettePass::load_shader() {
    m_shader = ResourceManager::instance().loadShader(
        "vignette",
        "shaders/fullscreen.vert",
        "shaders/vignette.frag"
    );
}

void VignettePass::apply(unsigned int input_texture, unsigned int output_texture) {
    if (!m_shader || !m_shader->isValid()) {
        return;
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, 
                           GL_TEXTURE_2D, output_texture, 0);
    
    glViewport(0, 0, m_width, m_height);
    glClear(GL_COLOR_BUFFER_BIT);
    
    m_shader->use();
    
    m_shader->setInt("u_colorTexture", 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, input_texture);
    
    m_shader->setFloat("u_intensity", m_intensity);
    m_shader->setFloat("u_smoothness", m_smoothness);
    m_shader->setVec2("u_resolution", Vec2{
        static_cast<float>(m_width), 
        static_cast<float>(m_height)
    });
    
    glBindVertexArray(m_quad_vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    
    m_shader->unuse();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void VignettePass::create_fullscreen_quad() {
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

} // namespace PathTracing