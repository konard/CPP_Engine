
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

DOFPass::DOFPass() {
    create_fullscreen_quad();
}

DOFPass::~DOFPass() {
    cleanup();
    
    if (m_quad_vao) {
        glDeleteVertexArrays(1, &m_quad_vao);
        glDeleteBuffers(1, &m_quad_vbo);
    }
}

void DOFPass::initialize(int width, int height) {
    m_width = width;
    m_height = height;
    
    load_shader();
    create_resources();
}

void DOFPass::resize(int width, int height) {
    cleanup();
    
    m_width = width;
    m_height = height;
    
    create_resources();
}

void DOFPass::create_resources() {
    glGenTextures(1, &m_coc_texture);
    glBindTexture(GL_TEXTURE_2D, m_coc_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R16F, m_width, m_height, 
                 0, GL_RED, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    
    glGenFramebuffers(1, &m_fbo);
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void DOFPass::load_shader() {
    m_shader = ResourceManager::instance().loadShader(
        "depth_of_field",
        "shaders/fullscreen.vert",
        "shaders/depth_of_field.frag"
    );
}

void DOFPass::apply(unsigned int input_texture, unsigned int output_texture) {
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
    
    m_shader->setVec2("u_texelSize", Vec2{1.0f / m_width, 1.0f / m_height});
    m_shader->setFloat("u_focusDistance", m_focus_distance);
    m_shader->setFloat("u_aperture", m_aperture);
    m_shader->setFloat("u_focalLength", m_focal_length);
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

void DOFPass::create_fullscreen_quad() {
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

void DOFPass::cleanup() {
    if (m_coc_texture) {
        glDeleteTextures(1, &m_coc_texture);
        m_coc_texture = 0;
    }
    
    if (m_fbo) {
        glDeleteFramebuffers(1, &m_fbo);
        m_fbo = 0;
    }
}

} // namespace PathTracing