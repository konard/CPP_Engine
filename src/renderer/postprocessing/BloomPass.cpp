#include "renderer/postprocessing/BloomPass.h"
#include "utils/ResourceManager.h"
#include "core/Logger.h"
#include <glad/glad.h>
#include <array>

namespace PathTracing {

BloomPass::BloomPass() {
    create_fullscreen_quad();
    LOG_INFO("BloomPass created");
}

BloomPass::~BloomPass() {
    cleanup_resources();
    
    if (m_quad_vao) {
        glDeleteVertexArrays(1, &m_quad_vao);
        glDeleteBuffers(1, &m_quad_vbo);
    }
    
    if (m_composite_fbo) {
        glDeleteFramebuffers(1, &m_composite_fbo);
    }
}

void BloomPass::initialize(int width, int height) {
    m_width = width;
    m_height = height;
    
    load_shaders();
    create_mip_chain();
    create_framebuffers();
    
    // Create FBO for composite pass
    glGenFramebuffers(1, &m_composite_fbo);
    
    LOG_INFO("BloomPass initialized: {}x{} with {} mip levels", 
             width, height, m_mip_levels);
}

void BloomPass::resize(int width, int height) {
    cleanup_resources();
    
    m_width = width;
    m_height = height;
    
    create_mip_chain();
    create_framebuffers();
    
    if (!m_composite_fbo) {
        glGenFramebuffers(1, &m_composite_fbo);
    }
}

void BloomPass::create_mip_chain() {
    m_mip_chain.clear();
    
    int mip_width = m_width / 2;
    int mip_height = m_height / 2;
    
    for (int i = 0; i < MAX_MIP_LEVELS && mip_width > 1 && mip_height > 1; ++i) {
        MipLevel mip;
        mip.width = mip_width;
        mip.height = mip_height;
        
        glGenTextures(1, &mip.texture);
        glBindTexture(GL_TEXTURE_2D, mip.texture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F, mip_width, mip_height,
                     0, GL_RGB, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        
        m_mip_chain.push_back(mip);
        
        mip_width /= 2;
        mip_height /= 2;
    }
    
    m_mip_levels = static_cast<int>(m_mip_chain.size());
    
    glBindTexture(GL_TEXTURE_2D, 0);
    
    // Create bright pass texture
    glGenTextures(1, &m_bright_texture);
    glBindTexture(GL_TEXTURE_2D, m_bright_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F, m_width, m_height,
                 0, GL_RGB, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    
    glBindTexture(GL_TEXTURE_2D, 0);
}

void BloomPass::create_framebuffers() {
    m_fbos.clear();
    m_fbos.resize(m_mip_levels);
    
    for (int i = 0; i < m_mip_levels; ++i) {
        glGenFramebuffers(1, &m_fbos[i]);
        glBindFramebuffer(GL_FRAMEBUFFER, m_fbos[i]);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                               GL_TEXTURE_2D, m_mip_chain[i].texture, 0);
        
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            LOG_ERROR("Bloom mip framebuffer {} incomplete", i);
        }
    }
    
    glGenFramebuffers(1, &m_bright_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_bright_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                           GL_TEXTURE_2D, m_bright_texture, 0);
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void BloomPass::load_shaders() {
    m_bright_pass_shader = ResourceManager::instance().loadShader(
        "bloom_bright",
        "shaders/fullscreen.vert",
        "shaders/bloom_bright.frag"
    );
    
    m_downsample_shader = ResourceManager::instance().loadShader(
        "bloom_downsample",
        "shaders/fullscreen.vert",
        "shaders/bloom_downsample.frag"
    );
    
    m_upsample_shader = ResourceManager::instance().loadShader(
        "bloom_upsample",
        "shaders/fullscreen.vert",
        "shaders/bloom_upsample.frag"
    );
    
    m_composite_shader = ResourceManager::instance().loadShader(
        "bloom_composite",
        "shaders/fullscreen.vert",
        "shaders/bloom_composite.frag"
    );
}

void BloomPass::apply(unsigned int input_hdr, unsigned int output_hdr) {
    if (m_mip_levels == 0) return;
    
    extract_bright_areas(input_hdr);
    downsample_pass();
    upsample_pass();
    composite_pass(input_hdr, output_hdr);
}

void BloomPass::extract_bright_areas(unsigned int input_hdr) {
    if (!m_bright_pass_shader || !m_bright_pass_shader->isValid()) return;
    
    glBindFramebuffer(GL_FRAMEBUFFER, m_bright_fbo);
    glViewport(0, 0, m_width, m_height);
    glClear(GL_COLOR_BUFFER_BIT);
    
    m_bright_pass_shader->use();
    m_bright_pass_shader->setInt("u_hdrTexture", 0);
    m_bright_pass_shader->setFloat("u_threshold", m_threshold);
    m_bright_pass_shader->setFloat("u_softThreshold", m_soft_threshold);
    
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, input_hdr);
    
    glBindVertexArray(m_quad_vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    
    m_bright_pass_shader->unuse();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void BloomPass::downsample_pass() {
    if (!m_downsample_shader || !m_downsample_shader->isValid()) return;
    
    m_downsample_shader->use();
    
    unsigned int prev_texture = m_bright_texture;
    
    for (int i = 0; i < m_mip_levels; ++i) {
        const MipLevel& mip = m_mip_chain[i];
        
        glBindFramebuffer(GL_FRAMEBUFFER, m_fbos[i]);
        glViewport(0, 0, mip.width, mip.height);
        glClear(GL_COLOR_BUFFER_BIT);
        
        m_downsample_shader->setInt("u_sourceTexture", 0);
        m_downsample_shader->setVec2("u_texelSize", Vec2{
            1.0f / mip.width,
            1.0f / mip.height
        });
        
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, prev_texture);
        
        glBindVertexArray(m_quad_vao);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);
        
        prev_texture = mip.texture;
    }
    
    m_downsample_shader->unuse();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void BloomPass::upsample_pass() {
    if (!m_upsample_shader || !m_upsample_shader->isValid()) return;
    
    m_upsample_shader->use();
    
    for (int i = m_mip_levels - 1; i > 0; --i) {
        const MipLevel& current_mip = m_mip_chain[i];
        const MipLevel& target_mip = m_mip_chain[i - 1];
        
        glBindFramebuffer(GL_FRAMEBUFFER, m_fbos[i - 1]);
        glViewport(0, 0, target_mip.width, target_mip.height);
        
        m_upsample_shader->setInt("u_sourceTexture", 0);
        m_upsample_shader->setFloat("u_filterRadius", m_filter_radius);
        
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, current_mip.texture);
        
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_ONE);
        
        glBindVertexArray(m_quad_vao);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);
        
        glDisable(GL_BLEND);
    }
    
    m_upsample_shader->unuse();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void BloomPass::composite_pass(unsigned int input_hdr, unsigned int output_hdr) {
    if (!m_composite_shader || !m_composite_shader->isValid()) return;
    
    glBindFramebuffer(GL_FRAMEBUFFER, m_composite_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                           GL_TEXTURE_2D, output_hdr, 0);
    glViewport(0, 0, m_width, m_height);
    glClear(GL_COLOR_BUFFER_BIT);
    
    m_composite_shader->use();
    
    m_composite_shader->setInt("u_hdrTexture", 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, input_hdr);
    
    m_composite_shader->setInt("u_bloomTexture", 1);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, m_mip_chain[0].texture);
    
    m_composite_shader->setFloat("u_bloomIntensity", m_intensity);
    
    glBindVertexArray(m_quad_vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    
    m_composite_shader->unuse();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void BloomPass::set_intensity(float intensity) {
    m_intensity = intensity;
}

void BloomPass::set_threshold(float threshold) {
    m_threshold = threshold;
}

void BloomPass::set_filter_radius(float radius) {
    m_filter_radius = radius;
}

void BloomPass::create_fullscreen_quad() {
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

void BloomPass::cleanup_resources() {
    for (auto& mip : m_mip_chain) {
        if (mip.texture) glDeleteTextures(1, &mip.texture);
    }
    m_mip_chain.clear();
    
    for (auto fbo : m_fbos) {
        if (fbo) glDeleteFramebuffers(1, &fbo);
    }
    m_fbos.clear();
    
    if (m_bright_texture) glDeleteTextures(1, &m_bright_texture);
    if (m_bright_fbo) glDeleteFramebuffers(1, &m_bright_fbo);
    
    m_bright_texture = 0;
    m_bright_fbo = 0;
}

} // namespace PathTracing