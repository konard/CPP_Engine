#include "renderer/postprocessing/TonemapPass.h"
#include "utils/ResourceManager.h"
#include "core/Logger.h"
#include <glad/glad.h>
#include <array>

namespace PathTracing {

namespace {
    constexpr std::array<float, 24> FULLSCREEN_QUAD = {
        -1.0f, -1.0f, 0.0f, 0.0f,
         1.0f, -1.0f, 1.0f, 0.0f,
         1.0f,  1.0f, 1.0f, 1.0f,
        -1.0f, -1.0f, 0.0f, 0.0f,
         1.0f,  1.0f, 1.0f, 1.0f,
        -1.0f,  1.0f, 0.0f, 1.0f
    };
}

TonemapPass::TonemapPass() {
    create_fullscreen_quad();
}

TonemapPass::~TonemapPass() {
    if (m_fbo) glDeleteFramebuffers(1, &m_fbo);
    if (m_quad_vao) {
        glDeleteVertexArrays(1, &m_quad_vao);
        glDeleteBuffers(1, &m_quad_vbo);
    }
}

void TonemapPass::initialize(int width, int height) {
    m_width = width;
    m_height = height;
    
    load_shader();
    create_framebuffer();
}

void TonemapPass::resize(int width, int height) {
    if (m_fbo) glDeleteFramebuffers(1, &m_fbo);
    
    m_width = width;
    m_height = height;
    
    create_framebuffer();
}

void TonemapPass::load_shader() {
    m_shader = ResourceManager::instance().loadShader(
        "tonemap",
        "shaders/fullscreen.vert",
        "shaders/tonemap.frag"
    );
}

void TonemapPass::create_framebuffer() {
    glGenFramebuffers(1, &m_fbo);
}

void TonemapPass::apply(unsigned int input_hdr, unsigned int output_ldr) {
    if (!m_shader || !m_shader->isValid()) {
        LOG_ERROR("Tonemap shader invalid");
        return;
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                           GL_TEXTURE_2D, output_ldr, 0);
    
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        LOG_ERROR("Tonemap FBO incomplete");
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        return;
    }
    
    const GLenum draw_buffers[] = { GL_COLOR_ATTACHMENT0 };
    glDrawBuffers(1, draw_buffers);
    
    glViewport(0, 0, m_width, m_height);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    
    m_shader->use();
    
    m_shader->setInt("u_hdrTexture", 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, input_hdr);
    
    m_shader->setFloat("u_exposure", m_exposure);
    m_shader->setInt("u_useACES", m_aces_enabled ? 1 : 0);
    m_shader->setFloat("u_gamma", 2.2f);
    m_shader->setFloat("u_contrast", 1.05f);
    m_shader->setFloat("u_saturation", 1.0f);
     
    glBindVertexArray(m_quad_vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    
    m_shader->unuse();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void TonemapPass::set_exposure(float exposure) {
    m_exposure = exposure;
}

float TonemapPass::get_exposure() const {
    return m_exposure;
}

void TonemapPass::set_aces_enabled(bool enable) {
    m_aces_enabled = enable;
}

bool TonemapPass::is_aces_enabled() const {
    return m_aces_enabled;
}

void TonemapPass::create_fullscreen_quad() {
    glGenVertexArrays(1, &m_quad_vao);
    glGenBuffers(1, &m_quad_vbo);
    
    glBindVertexArray(m_quad_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_quad_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(FULLSCREEN_QUAD),
                 FULLSCREEN_QUAD.data(), GL_STATIC_DRAW);
    
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);
    
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float),
                         reinterpret_cast<void*>(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    
    glBindVertexArray(0);
}

} // namespace PathTracing