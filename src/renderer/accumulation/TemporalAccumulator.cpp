#include "utils/ResourceManager.h"
#include "core/Logger.h"
#include "scene/CameraBase.h"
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

TemporalAccumulator::TemporalAccumulator() {
    create_fullscreen_quad();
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
    
    load_shaders();
    create_textures();
    create_framebuffers();
    
    LOG_INFO("TemporalAccumulator V2 initialized: {}x{}", width, height);
}

void TemporalAccumulator::resize(int width, int height) {
    cleanup_resources();
    
    m_width = width;
    m_height = height;
    
    create_textures();
    create_framebuffers();
    
    reset();
}

void TemporalAccumulator::create_textures() {
    // Accumulated HDR texture
    glGenTextures(1, &m_accumulated_texture);
    glBindTexture(GL_TEXTURE_2D, m_accumulated_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, m_width, m_height, 
                 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    
    // Double-buffered history
    for (int i = 0; i < 2; ++i) {
        glGenTextures(1, &m_history_texture[i]);
        glBindTexture(GL_TEXTURE_2D, m_history_texture[i]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, m_width, m_height, 
                     0, GL_RGBA, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
    
    // Motion vectors (RG16F)
    glGenTextures(1, &m_motion_vectors);
    glBindTexture(GL_TEXTURE_2D, m_motion_vectors);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RG16F, m_width, m_height, 
                 0, GL_RG, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    
    // Variance texture
    glGenTextures(1, &m_variance_texture);
    glBindTexture(GL_TEXTURE_2D, m_variance_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R32F, m_width, m_height, 
                 0, GL_RED, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    
    // Temporal moments (for variance estimation)
    glGenTextures(1, &m_moments_texture);
    glBindTexture(GL_TEXTURE_2D, m_moments_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, m_width, m_height, 
                 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    
    // Denoised output
    glGenTextures(1, &m_denoised_texture);
    glBindTexture(GL_TEXTURE_2D, m_denoised_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, m_width, m_height, 
                 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    
    // LDR output
    glGenTextures(1, &m_ldr_output_texture);
    glBindTexture(GL_TEXTURE_2D, m_ldr_output_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, m_width, m_height, 
                 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    
    glBindTexture(GL_TEXTURE_2D, 0);
}

void TemporalAccumulator::create_framebuffers() {
    glGenFramebuffers(1, &m_accumulation_fbo);
    glGenFramebuffers(1, &m_motion_fbo);
    glGenFramebuffers(1, &m_variance_fbo);
}

void TemporalAccumulator::load_shaders() {
    m_accumulation_shader = Rendering::ResourceManager::instance().load_shader(
        "temporal_accumulation",
        "shaders/fullscreen.vert",
        "shaders/temporal_accumulation.frag"
    );
    
    m_motion_vector_shader = Rendering::ResourceManager::instance().load_shader(
        "motion_vectors",
        "shaders/fullscreen.vert",
        "shaders/motion_vectors.frag"
    );
    
    m_variance_shader = Rendering::ResourceManager::instance().load_shader(
        "variance_estimation",
        "shaders/fullscreen.vert",
        "shaders/variance_estimation.frag"
    );
}

void TemporalAccumulator::accumulate(unsigned int input_texture, 
                                    const MiniGPU::CameraBase& camera) {
    if (!m_accumulation_shader || !m_accumulation_shader->isValid()) {
        return;
    }
    
    unsigned int current_history = m_history_texture[m_current_history_idx];
    unsigned int prev_history = m_history_texture[1 - m_current_history_idx];
    
    // Bind accumulation FBO
    glBindFramebuffer(GL_FRAMEBUFFER, m_accumulation_fbo);
    
    GLenum draw_buffers[] = {
        GL_COLOR_ATTACHMENT0,
        GL_COLOR_ATTACHMENT1,
        GL_COLOR_ATTACHMENT2
    };
    
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, 
                           GL_TEXTURE_2D, m_accumulated_texture, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, 
                           GL_TEXTURE_2D, current_history, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT2, 
                           GL_TEXTURE_2D, m_moments_texture, 0);
    
    glDrawBuffers(3, draw_buffers);
    
    glViewport(0, 0, m_width, m_height);
    glClear(GL_COLOR_BUFFER_BIT);
    
    m_accumulation_shader->use();
    
    // Current frame
    m_accumulation_shader->setInt("u_currentFrame", 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, input_texture);
    
    // History
    m_accumulation_shader->setInt("u_historyFrame", 1);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, prev_history);
    
    // Motion vectors
    m_accumulation_shader->setInt("u_motionVectors", 2);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, m_motion_vectors);
    
    // Previous moments
    m_accumulation_shader->setInt("u_prevMoments", 3);
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, m_moments_texture);
    
    // Parameters
    float blend_factor = compute_blend_factor(m_sample_count);
    m_accumulation_shader->setFloat("u_blendFactor", blend_factor);
    m_accumulation_shader->setInt("u_frameCount", m_sample_count);
    m_accumulation_shader->setVec2("u_texelSize", Vec2(
        1.0f / m_width, 
        1.0f / m_height
    ));
    
    // Config
    m_accumulation_shader->setFloat("u_varianceClipGamma", m_config.variance_clip_gamma);
    m_accumulation_shader->setInt("u_enableVarianceClipping", 
                                  m_config.enable_variance_clipping ? 1 : 0);
    m_accumulation_shader->setFloat("u_disocclusionThreshold", 
                                    m_config.disocclusion_threshold);
    
    glBindVertexArray(m_quad_vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    
    m_accumulation_shader->unuse();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    
    swap_history_buffers();
}

void TemporalAccumulator::update_motion_vectors(const MiniGPU::CameraBase& camera) {
    if (!m_motion_vector_shader || !m_motion_vector_shader->isValid()) {
        return;
    }
    
    Mat4 current_view_proj = camera.get_projection_matrix() * camera.get_view_matrix();
    
    glBindFramebuffer(GL_FRAMEBUFFER, m_motion_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, 
                           GL_TEXTURE_2D, m_motion_vectors, 0);
    
    glViewport(0, 0, m_width, m_height);
    glClear(GL_COLOR_BUFFER_BIT);
    
    m_motion_vector_shader->use();
    
    m_motion_vector_shader->setMat4("u_currentViewProj", current_view_proj);
    m_motion_vector_shader->setMat4("u_prevViewProj", m_prev_view_proj);
    m_motion_vector_shader->setMat4("u_prevInvViewProj", m_prev_inv_view_proj);
    
    glBindVertexArray(m_quad_vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    
    m_motion_vector_shader->unuse();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    
    m_prev_view_proj = current_view_proj;
    m_prev_inv_view_proj = current_view_proj.inverse();
}

float TemporalAccumulator::compute_blend_factor(int sample_count) const {
    if (sample_count == 0) {
        return 1.0f;
    }
    
    float alpha = 1.0f / static_cast<float>(sample_count + 1);
    return std::clamp(alpha, m_config.blend_min, m_config.blend_max);
}

void TemporalAccumulator::swap_history_buffers() {
    m_current_history_idx = 1 - m_current_history_idx;
}

void TemporalAccumulator::increment_samples(int count) {
    m_sample_count += count;
}

int TemporalAccumulator::get_sample_count() const {
    return m_sample_count;
}

void TemporalAccumulator::reset() {
    m_sample_count = 0;
    m_current_history_idx = 0;
}

unsigned int TemporalAccumulator::get_accumulated_texture() const {
    return m_accumulated_texture;
}

unsigned int TemporalAccumulator::get_denoised_texture() const {
    return m_denoised_texture;
}

unsigned int TemporalAccumulator::get_ldr_output_texture() const {
    return m_ldr_output_texture;
}

unsigned int TemporalAccumulator::get_variance_texture() const {
    return m_variance_texture;
}

unsigned int TemporalAccumulator::get_motion_vector_texture() const {
    return m_motion_vectors;
}

void TemporalAccumulator::create_fullscreen_quad() {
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

void TemporalAccumulator::cleanup_resources() {
    if (m_accumulated_texture) glDeleteTextures(1, &m_accumulated_texture);
    if (m_history_texture[0]) glDeleteTextures(2, m_history_texture);
    if (m_motion_vectors) glDeleteTextures(1, &m_motion_vectors);
    if (m_variance_texture) glDeleteTextures(1, &m_variance_texture);
    if (m_denoised_texture) glDeleteTextures(1, &m_denoised_texture);
    if (m_ldr_output_texture) glDeleteTextures(1, &m_ldr_output_texture);
    if (m_moments_texture) glDeleteTextures(1, &m_moments_texture);
    
    if (m_accumulation_fbo) glDeleteFramebuffers(1, &m_accumulation_fbo);
    if (m_motion_fbo) glDeleteFramebuffers(1, &m_motion_fbo);
    if (m_variance_fbo) glDeleteFramebuffers(1, &m_variance_fbo);
    
    m_accumulated_texture = 0;
    m_history_texture[0] = m_history_texture[1] = 0;
    m_motion_vectors = 0;
    m_variance_texture = 0;
    m_denoised_texture = 0;
    m_ldr_output_texture = 0;
    m_moments_texture = 0;
    
    m_accumulation_fbo = 0;
    m_motion_fbo = 0;
    m_variance_fbo = 0;
}

} // namespace PathTracing