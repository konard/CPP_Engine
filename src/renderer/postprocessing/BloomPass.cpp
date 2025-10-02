#include "BloomPass.h"
#include "renderer/Shader.h"
#include "utils/ResourceManager.h"
#include "core/Logger.h"
#include <glad/glad.h>
#include <algorithm>

namespace PathTracing {

BloomPass::BloomPass() {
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
}

BloomPass::~BloomPass() {
    cleanup_mip_chain();
    
    if (m_quad_vao) {
        glDeleteVertexArrays(1, &m_quad_vao);
        glDeleteBuffers(1, &m_quad_vbo);
    }
}

void BloomPass::initialize(int width, int height) {
    m_width = width;
    m_height = height;
    
    auto& rm = ResourceManager::instance();
    m_threshold_shader = rm.loadShader("bloom_threshold", 
        "shaders/postprocess/bloom.vert", "shaders/postprocess/bloom_threshold.frag");
    m_downsample_shader = rm.loadShader("bloom_downsample", 
        "shaders/postprocess/bloom.vert", "shaders/postprocess/bloom_downsample.frag");
    m_upsample_shader = rm.loadShader("bloom_upsample", 
        "shaders/postprocess/bloom.vert", "shaders/postprocess/bloom_upsample.frag");
    m_composite_shader = rm.loadShader("bloom_composite", 
        "shaders/postprocess/bloom.vert", "shaders/postprocess/bloom_composite.frag");
    
    create_mip_chain();
}

void BloomPass::resize(int width, int height) {
    cleanup_mip_chain();
    m_width = width;
    m_height = height;
    create_mip_chain();
}

void BloomPass::create_mip_chain() {
    int w = m_width;
    int h = m_height;
    
    m_mip_count = 0;
    
    for (int i = 0; i < MAX_MIPS; i++) {
        w = std::max(1, w / 2);
        h = std::max(1, h / 2);
        
        if (w < 2 || h < 2) break;
        
        m_mip_widths[i] = w;
        m_mip_heights[i] = h;
        
        // Create texture
        glGenTextures(1, &m_mip_textures[i]);
        glBindTexture(GL_TEXTURE_2D, m_mip_textures[i]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, w, h, 0, GL_RGBA, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        
        // Create FBO
        glGenFramebuffers(1, &m_mip_fbos[i]);
        glBindFramebuffer(GL_FRAMEBUFFER, m_mip_fbos[i]);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, 
                              GL_TEXTURE_2D, m_mip_textures[i], 0);
        
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            LOG_ERROR("Bloom mip FBO {} incomplete", i);
        }
        
        m_mip_count++;
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);
    
    LOG_INFO("Bloom mip chain created: {} levels", m_mip_count);
}

void BloomPass::cleanup_mip_chain() {
    for (int i = 0; i < m_mip_count; i++) {
        if (m_mip_textures[i]) {
            glDeleteTextures(1, &m_mip_textures[i]);
            m_mip_textures[i] = 0;
        }
        if (m_mip_fbos[i]) {
            glDeleteFramebuffers(1, &m_mip_fbos[i]);
            m_mip_fbos[i] = 0;
        }
    }
    m_mip_count = 0;
}

void BloomPass::apply(unsigned int input_hdr, unsigned int output_hdr) {
    if (m_mip_count == 0) return;
    
    glDisable(GL_DEPTH_TEST);
    
    glBindFramebuffer(GL_FRAMEBUFFER, m_mip_fbos[0]);
    glViewport(0, 0, m_mip_widths[0], m_mip_heights[0]);
    
    m_threshold_shader->use();
    m_threshold_shader->setInt("u_sourceTexture", 0);
    m_threshold_shader->setFloat("u_threshold", m_threshold);
    
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, input_hdr);
    
    glBindVertexArray(m_quad_vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    
    for (int i = 1; i < m_mip_count; i++) {
        glBindFramebuffer(GL_FRAMEBUFFER, m_mip_fbos[i]);
        glViewport(0, 0, m_mip_widths[i], m_mip_heights[i]);
        
        m_downsample_shader->use();
        m_downsample_shader->setInt("u_sourceTexture", 0);
        
        glBindTexture(GL_TEXTURE_2D, m_mip_textures[i - 1]);
        glDrawArrays(GL_TRIANGLES, 0, 6);
    }
    
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);
    glBlendEquation(GL_FUNC_ADD);
    
    for (int i = m_mip_count - 2; i >= 0; i--) {
        glBindFramebuffer(GL_FRAMEBUFFER, m_mip_fbos[i]);
        glViewport(0, 0, m_mip_widths[i], m_mip_heights[i]);
        
        m_upsample_shader->use();
        m_upsample_shader->setInt("u_sourceTexture", 0);
        m_upsample_shader->setFloat("u_filterRadius", m_radius);
        
        glBindTexture(GL_TEXTURE_2D, m_mip_textures[i + 1]);
        glDrawArrays(GL_TRIANGLES, 0, 6);
    }
    
    glDisable(GL_BLEND);
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);  // Output to provided FBO
    glViewport(0, 0, m_width, m_height);
    
    m_composite_shader->use();
    m_composite_shader->setInt("u_originalTexture", 0);
    m_composite_shader->setInt("u_bloomTexture", 1);
    m_composite_shader->setFloat("u_bloomIntensity", m_intensity);
    
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, input_hdr);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, m_mip_textures[0]);
    
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    
    glEnable(GL_DEPTH_TEST);
}

} // namespace PathTracing