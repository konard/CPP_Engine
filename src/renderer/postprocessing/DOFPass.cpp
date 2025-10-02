#include "renderer/postprocessing/DOFPass.h"
#include "utils/ResourceManager.h"
#include "core/Logger.h"
#include <glad/glad.h>
#include <array>

namespace PathTracing {

DOFPass::DOFPass() {
    create_fullscreen_quad();
    LOG_INFO("DOFPass created");
}

DOFPass::~DOFPass() {
    if (m_fbo) glDeleteFramebuffers(1, &m_fbo);
    if (m_quad_vao) {
        glDeleteVertexArrays(1, &m_quad_vao);
        glDeleteBuffers(1, &m_quad_vbo);
    }
}

void DOFPass::initialize(int width, int height) {
    m_width = width;
    m_height = height;
    
    load_shader();
    
    glGenFramebuffers(1, &m_fbo);
    
    LOG_INFO("DOFPass initialized: {}x{}", width, height);
}

void DOFPass::resize(int width, int height) {
    m_width = width;
    m_height = height;
}

void DOFPass::load_shader() {
    m_shader = ResourceManager::instance().loadShader(
        "dof",
        "shaders/fullscreen.vert",
        "shaders/dof.frag"
    );
}

void DOFPass::apply(unsigned int input, unsigned int output) {
    if (!m_shader || !m_shader->isValid()) {
        // Fallback: copy input to output
        glCopyImageSubData(input, GL_TEXTURE_2D, 0, 0, 0, 0,
                          output, GL_TEXTURE_2D, 0, 0, 0, 0,
                          m_width, m_height, 1);
        return;
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, 
                           GL_TEXTURE_2D, output, 0);
    glViewport(0, 0, m_width, m_height);
    
    m_shader->use();
    
    m_shader->setInt("u_inputTexture", 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, input);
    
    m_shader->setFloat("u_focusDistance", m_focus_distance);
    m_shader->setFloat("u_aperture", m_aperture);
    m_shader->setVec2("u_texelSize", Vec2{1.0f / m_width, 1.0f / m_height});
    
    glBindVertexArray(m_quad_vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    
    m_shader->unuse();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void DOFPass::set_focus_distance(float distance) {
    m_focus_distance = distance;
}

void DOFPass::set_aperture(float aperture) {
    m_aperture = aperture;
}

void DOFPass::create_fullscreen_quad() {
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