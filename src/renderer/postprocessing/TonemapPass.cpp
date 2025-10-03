#include "renderer/postprocessing/TonemapPass.h"
#include "utils/ResourceManager.h"
#include "core/Logger.h"
#include <glad/glad.h>
#include <array>

namespace PathTracing {

TonemapPass::TonemapPass() {
    create_fullscreen_quad();
    LOG_INFO("TonemapPass created");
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
    
    LOG_INFO("TonemapPass initialized: {}x{}", width, height);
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
    
    GLint input_width = 0;
    glBindTexture(GL_TEXTURE_2D, input_hdr);
    glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &input_width);
    glBindTexture(GL_TEXTURE_2D, 0);
    
    if (input_width == 0 || input_width != m_width) {
        LOG_ERROR("TonemapPass: Invalid input HDR texture (width={}, expected={})", 
                  input_width, m_width);
        return;
    }
    
    GLint output_width = 0;
    glBindTexture(GL_TEXTURE_2D, output_ldr);
    glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &output_width);
    glBindTexture(GL_TEXTURE_2D, 0);
    
    if (output_width == 0 || output_width != m_width) {
        LOG_ERROR("TonemapPass: Invalid output LDR texture (width={}, expected={})", 
                  output_width, m_width);
        return;
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                           GL_TEXTURE_2D, output_ldr, 0);
    
    GLenum fbo_status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (fbo_status != GL_FRAMEBUFFER_COMPLETE) {
        LOG_ERROR("TonemapPass FBO incomplete: 0x{:X}", fbo_status);
        
        switch (fbo_status) {
            case GL_FRAMEBUFFER_INCOMPLETE_ATTACHMENT:
                LOG_ERROR("  - GL_FRAMEBUFFER_INCOMPLETE_ATTACHMENT");
                LOG_ERROR("  - Output texture ID: {}", output_ldr);
                GLint tex_internal_format;
                glBindTexture(GL_TEXTURE_2D, output_ldr);
                glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_INTERNAL_FORMAT, &tex_internal_format);
                LOG_ERROR("  - Output texture internal format: 0x{:X}", tex_internal_format);
                glBindTexture(GL_TEXTURE_2D, 0);
                break;
            case GL_FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT:
                LOG_ERROR("  - GL_FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT");
                break;
            case GL_FRAMEBUFFER_UNSUPPORTED:
                LOG_ERROR("  - GL_FRAMEBUFFER_UNSUPPORTED");
                break;
        }
        
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        return;
    }
    
    GLenum draw_buffers[] = { GL_COLOR_ATTACHMENT0 };
    glDrawBuffers(1, draw_buffers);
    
    glViewport(0, 0, m_width, m_height);
    
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    
    m_shader->use();
    
    // Input HDR texture
    m_shader->setInt("u_hdrTexture", 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, input_hdr);
    
    // Parameters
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
    
    GLenum err = glGetError();
    if (err != GL_NO_ERROR) {
        LOG_ERROR("OpenGL error in TonemapPass: 0x{:X}", err);
    }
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