#include "TemporalAccumulator.h"
#include "renderer/Shader.h"
#include "scene/CameraBase.h"
#include "utils/ResourceManager.h"
#include "core/Logger.h"
#include <glad/glad.h>

namespace PathTracing {

TemporalAccumulator::TemporalAccumulator() {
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
    
    LOG_INFO("TemporalAccumulator created");
}

TemporalAccumulator::~TemporalAccumulator() {
    cleanup_resources();
    
    if (m_quad_vao) {
        glDeleteVertexArrays(1, &m_quad_vao);
        glDeleteBuffers(1, &m_quad_vbo);
    }
}

void TemporalAccumulator::initialize(int width, int height) {
    m_width = width;
    m_height = height;
    
    auto& rm = ResourceManager::instance();
    m_motion_shader = rm.loadShader(
        "motion_vectors",
        "shaders/accumulation/motion_vectors.vert",
        "shaders/accumulation/motion_vectors.frag"
    );
    
    m_accumulate_shader = rm.loadShader(
        "temporal_accumulate",
        "shaders/accumulation/temporal_accumulate.vert",
        "shaders/accumulation/temporal_accumulate.frag"
    );
    
    create_resources();
    
    LOG_INFO("TemporalAccumulator initialized: {}x{}", width, height);
}

void TemporalAccumulator::resize(int width, int height) {
    cleanup_resources();
    m_width = width;
    m_height = height;
    create_resources();
    reset();
}

void TemporalAccumulator::create_resources() {
    // HDR accumulation buffer (RGBA32F)
    glGenTextures(1, &m_accum_texture);
    glBindTexture(GL_TEXTURE_2D, m_accum_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, m_width, m_height, 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    
    glGenFramebuffers(1, &m_accum_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_accum_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_accum_texture, 0);
    
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        LOG_ERROR("Accumulation FBO incomplete");
    }
    
    // History buffer (copy of previous accumulation)
    glGenTextures(1, &m_history_texture);
    glBindTexture(GL_TEXTURE_2D, m_history_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, m_width, m_height, 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    
    glGenFramebuffers(1, &m_history_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_history_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_history_texture, 0);
    
    // Motion vectors (RG16F: screen-space velocity)
    glGenTextures(1, &m_motion_vectors_texture);
    glBindTexture(GL_TEXTURE_2D, m_motion_vectors_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RG16F, m_width, m_height, 0, GL_RG, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    
    glGenFramebuffers(1, &m_motion_vectors_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_motion_vectors_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_motion_vectors_texture, 0);
    
    // Depth buffer (for disocclusion detection)
    glGenTextures(1, &m_depth_texture);
    glBindTexture(GL_TEXTURE_2D, m_depth_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32F, m_width, m_height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void TemporalAccumulator::cleanup_resources() {
    if (m_accum_texture) glDeleteTextures(1, &m_accum_texture);
    if (m_accum_fbo) glDeleteFramebuffers(1, &m_accum_fbo);
    if (m_history_texture) glDeleteTextures(1, &m_history_texture);
    if (m_history_fbo) glDeleteFramebuffers(1, &m_history_fbo);
    if (m_motion_vectors_texture) glDeleteTextures(1, &m_motion_vectors_texture);
    if (m_motion_vectors_fbo) glDeleteFramebuffers(1, &m_motion_vectors_fbo);
    if (m_depth_texture) glDeleteTextures(1, &m_depth_texture);
    
    m_accum_texture = 0;
    m_accum_fbo = 0;
    m_history_texture = 0;
    m_history_fbo = 0;
    m_motion_vectors_texture = 0;
    m_motion_vectors_fbo = 0;
    m_depth_texture = 0;
}

void TemporalAccumulator::accumulate(unsigned int radiance_texture, 
                                    const MiniGPU::CameraBase& camera) {
    if (m_needs_reset || m_first_frame) {
        reset();
        
        // First frame: just copy radiance to accumulation
        glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, m_accum_fbo);
        
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, radiance_texture);
        
        // Simple blit
        glBindFramebuffer(GL_FRAMEBUFFER, m_accum_fbo);
        glClearColor(0, 0, 0, 0);
        glClear(GL_COLOR_BUFFER_BIT);
        
        // Copy radiance to accumulation
        m_accumulate_shader->use();
        m_accumulate_shader->setInt("u_currentRadiance", 0);
        m_accumulate_shader->setInt("u_sampleCount", 0);
        m_accumulate_shader->setInt("u_resetAccumulation", 1);
        
        glBindVertexArray(m_quad_vao);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);
        
        m_first_frame = false;
        m_needs_reset = false;
        
        // Copy to history
        glBindFramebuffer(GL_READ_FRAMEBUFFER, m_accum_fbo);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, m_history_fbo);
        glBlitFramebuffer(0, 0, m_width, m_height, 0, 0, m_width, m_height,
                         GL_COLOR_BUFFER_BIT, GL_NEAREST);
        
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        return;
    }
    
    // Render motion vectors
    render_motion_vectors(camera);
    
    // Temporal accumulation with reprojection
    render_accumulation(radiance_texture);
    
    // Copy current to history for next frame
    glBindFramebuffer(GL_READ_FRAMEBUFFER, m_accum_fbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, m_history_fbo);
    glBlitFramebuffer(0, 0, m_width, m_height, 0, 0, m_width, m_height,
                     GL_COLOR_BUFFER_BIT, GL_NEAREST);
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void TemporalAccumulator::render_motion_vectors(const MiniGPU::CameraBase& camera) {
    if (!m_motion_shader || !m_motion_shader->isValid()) return;
    
    glBindFramebuffer(GL_FRAMEBUFFER, m_motion_vectors_fbo);
    glClearColor(0, 0, 0, 0);
    glClear(GL_COLOR_BUFFER_BIT);
    
    m_motion_shader->use();
    
    Mat4 current_view = camera.get_view_matrix();
    Mat4 current_proj = camera.get_projection_matrix();
    Mat4 prev_view = m_prev_view;
    Mat4 prev_proj = m_prev_projection;
    
    Mat4 current_vp = current_proj * current_view;
    Mat4 prev_vp = prev_proj * prev_view;
    
    m_motion_shader->setMat4("u_currentVP", current_vp);
    m_motion_shader->setMat4("u_previousVP", prev_vp);
    
    glBindVertexArray(m_quad_vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    
    m_motion_shader->unuse();
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void TemporalAccumulator::render_accumulation(unsigned int radiance_texture) {
    if (!m_accumulate_shader || !m_accumulate_shader->isValid()) return;
    
    glBindFramebuffer(GL_FRAMEBUFFER, m_accum_fbo);
    
    m_accumulate_shader->use();
    m_accumulate_shader->setInt("u_currentRadiance", 0);
    m_accumulate_shader->setInt("u_historyRadiance", 1);
    m_accumulate_shader->setInt("u_motionVectors", 2);
    m_accumulate_shader->setInt("u_currentDepth", 3);
    m_accumulate_shader->setInt("u_historyDepth", 4);
    m_accumulate_shader->setInt("u_sampleCount", m_sample_count);
    m_accumulate_shader->setInt("u_resetAccumulation", 0);
    
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, radiance_texture);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, m_history_texture);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, m_motion_vectors_texture);
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, m_depth_texture);
    glActiveTexture(GL_TEXTURE4);
    glBindTexture(GL_TEXTURE_2D, m_depth_texture);  // TODO: separate history depth
    
    glBindVertexArray(m_quad_vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    
    m_accumulate_shader->unuse();
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void TemporalAccumulator::update_motion_vectors(const MiniGPU::CameraBase& camera) {
    m_prev_view = camera.get_view_matrix();
    m_prev_projection = camera.get_projection_matrix();
}

void TemporalAccumulator::reset() {
    if (!m_accum_fbo) return;
    
    glBindFramebuffer(GL_FRAMEBUFFER, m_accum_fbo);
    glClearColor(0, 0, 0, 0);
    glClear(GL_COLOR_BUFFER_BIT);
    
    glBindFramebuffer(GL_FRAMEBUFFER, m_history_fbo);
    glClearColor(0, 0, 0, 0);
    glClear(GL_COLOR_BUFFER_BIT);
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    
    m_sample_count = 0;
    m_needs_reset = false;
    m_first_frame = true;
    
    LOG_DEBUG("TemporalAccumulator reset");
}

} // namespace PathTracing