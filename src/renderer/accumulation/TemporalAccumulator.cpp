#include "renderer/accumulation/TemporalAccumulator.h"
#include "scene/CameraBase.h"
#include "utils/ResourceManager.h"
#include "debug/MemoryDebugger.h"
#include "core/Logger.h"
#include "math/Mat4.h"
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

TemporalAccumulator::TemporalAccumulator() {
    MEM_DEBUG_INIT("TemporalAccumulator");
    
    create_fullscreen_quad();
    
    MEM_DEBUG_RETURN();
}

TemporalAccumulator::~TemporalAccumulator() {
    MEM_DEBUG_SHUTDOWN("TemporalAccumulator");
    
    cleanup_resources();
    
    if (m_quad_vao) {
        glDeleteVertexArrays(1, &m_quad_vao);
        glDeleteBuffers(1, &m_quad_vbo);
    }
}

void TemporalAccumulator::initialize(int width, int height) {
    MEM_DEBUG_FUNCTION();
    
    m_width = width;
    m_height = height;
    
    create_textures();
    create_framebuffers();
    load_shaders();
    
    LOG_INFO("TemporalAccumulator initialized: {}x{}", width, height);
    
    MEM_DEBUG_RETURN();
}

void TemporalAccumulator::resize(int width, int height) {
    cleanup_resources();
    initialize(width, height);
}

void TemporalAccumulator::create_textures() {
    MEM_DEBUG_FUNCTION();
    
    const size_t pixel_count = m_width * m_height;
    const std::vector<float> clear_hdr(pixel_count * 4, 0.0f);
    const std::vector<uint8_t> clear_ldr(pixel_count * 4, 0);
    
    // Accumulated HDR buffer
    glGenTextures(1, &m_accumulated_texture);
    MEM_DEBUG_ALLOC(&m_accumulated_texture, pixel_count * 16, "Texture", "accumulated_hdr");
    
    glBindTexture(GL_TEXTURE_2D, m_accumulated_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, m_width, m_height, 
                 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, m_width, m_height,
                    GL_RGBA, GL_FLOAT, clear_hdr.data());
    
    // History buffer
    glGenTextures(1, &m_history_texture);
    MEM_DEBUG_ALLOC(&m_history_texture, pixel_count * 16, "Texture", "history_hdr");
    
    glBindTexture(GL_TEXTURE_2D, m_history_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, m_width, m_height, 
                 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, m_width, m_height,
                    GL_RGBA, GL_FLOAT, clear_hdr.data());
    
    // Motion vectors
    glGenTextures(1, &m_motion_vectors);
    glBindTexture(GL_TEXTURE_2D, m_motion_vectors);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RG16F, m_width, m_height, 
                 0, GL_RG, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    
    // Denoised output
    glGenTextures(1, &m_denoised_texture);
    MEM_DEBUG_ALLOC(&m_denoised_texture, pixel_count * 16, "Texture", "denoised_hdr");
    
    glBindTexture(GL_TEXTURE_2D, m_denoised_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, m_width, m_height, 
                 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, m_width, m_height,
                    GL_RGBA, GL_FLOAT, clear_hdr.data());
    
    // LDR output
    glGenTextures(1, &m_ldr_output_texture);
    MEM_DEBUG_ALLOC(&m_ldr_output_texture, pixel_count * 4, "Texture", "ldr_output");
    
    glBindTexture(GL_TEXTURE_2D, m_ldr_output_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, m_width, m_height, 
                 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, m_width, m_height,
                    GL_RGBA, GL_UNSIGNED_BYTE, clear_ldr.data());
    
    glBindTexture(GL_TEXTURE_2D, 0);
    
    MEM_DEBUG_RETURN();
}

void TemporalAccumulator::create_framebuffers() {
    glGenFramebuffers(1, &m_accumulation_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_accumulation_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, 
                           GL_TEXTURE_2D, m_accumulated_texture, 0);
    
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        LOG_ERROR("Accumulation framebuffer incomplete");
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void TemporalAccumulator::load_shaders() {
    m_accumulation_shader = ResourceManager::instance().loadShader(
        "temporal_accumulation",
        "shaders/fullscreen.vert",
        "shaders/temporal_accumulation.frag"
    );
    
    m_motion_vector_shader = ResourceManager::instance().loadShader(
        "motion_vectors",
        "shaders/fullscreen.vert",
        "shaders/motion_vectors.frag"
    );
}

void TemporalAccumulator::accumulate(unsigned int input_texture, 
                                     const MiniGPU::CameraBase& camera) {
    if (!m_accumulation_shader || !m_accumulation_shader->isValid()) {
        return;
    }
    
    const float blend_factor = compute_blend_factor();
    
    glBindFramebuffer(GL_FRAMEBUFFER, m_accumulation_fbo);
    glViewport(0, 0, m_width, m_height);
    
    m_accumulation_shader->use();
    
    m_accumulation_shader->setInt("u_currentFrame", 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, input_texture);
    
    m_accumulation_shader->setInt("u_historyFrame", 1);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, m_history_texture);
    
    m_accumulation_shader->setInt("u_motionVectors", 2);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, m_motion_vectors);
    
    m_accumulation_shader->setFloat("u_blendFactor", blend_factor);
    m_accumulation_shader->setInt("u_sampleCount", m_sample_count);
    m_accumulation_shader->setVec2("u_resolution", Vec2{
        static_cast<float>(m_width), 
        static_cast<float>(m_height)
    });
    
    m_accumulation_shader->setMat4("u_prevViewProj", m_prev_view_proj);
    m_accumulation_shader->setMat4("u_currViewProj", 
        camera.get_projection_matrix() * camera.get_view_matrix());
    
    glBindVertexArray(m_quad_vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    
    m_accumulation_shader->unuse();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    
    copy_texture(m_accumulated_texture, m_history_texture);
}

float TemporalAccumulator::compute_blend_factor() const {
    if (m_sample_count == 0) {
        return 1.0f;
    }
    
    const float alpha = 1.0f / static_cast<float>(m_sample_count + 1);
    return std::clamp(alpha, 0.05f, 1.0f);
}

void TemporalAccumulator::update_motion_vectors(const MiniGPU::CameraBase& camera) {
    const Mat4 curr_view_proj = camera.get_projection_matrix() * camera.get_view_matrix();
    
    if (m_sample_count > 0) {
        // TODO: Compute actual motion vectors
    }
    
    m_prev_view_proj = curr_view_proj;
}

void TemporalAccumulator::reset() {
    m_sample_count = 0;
    
    const size_t pixel_count = m_width * m_height;
    const std::vector<float> clear_hdr(pixel_count * 4, 0.0f);
    const std::vector<uint8_t> clear_ldr(pixel_count * 4, 0);
    
    if (m_accumulated_texture) {
        glBindTexture(GL_TEXTURE_2D, m_accumulated_texture);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, m_width, m_height, 
                       GL_RGBA, GL_FLOAT, clear_hdr.data());
    }
    
    if (m_history_texture) {
        glBindTexture(GL_TEXTURE_2D, m_history_texture);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, m_width, m_height, 
                       GL_RGBA, GL_FLOAT, clear_hdr.data());
    }
    
    if (m_denoised_texture) {
        glBindTexture(GL_TEXTURE_2D, m_denoised_texture);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, m_width, m_height,
                       GL_RGBA, GL_FLOAT, clear_hdr.data());
    }
    
    if (m_ldr_output_texture) {
        glBindTexture(GL_TEXTURE_2D, m_ldr_output_texture);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, m_width, m_height,
                       GL_RGBA, GL_UNSIGNED_BYTE, clear_ldr.data());
    }
    
    glBindTexture(GL_TEXTURE_2D, 0);
}

void TemporalAccumulator::increment_samples(int count) {
    m_sample_count += count;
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

int TemporalAccumulator::get_sample_count() const {
    return m_sample_count;
}

void TemporalAccumulator::create_fullscreen_quad() {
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

void TemporalAccumulator::copy_texture(unsigned int src, unsigned int dst) {
    glCopyImageSubData(src, GL_TEXTURE_2D, 0, 0, 0, 0,
                      dst, GL_TEXTURE_2D, 0, 0, 0, 0,
                      m_width, m_height, 1);
}

void TemporalAccumulator::cleanup_resources() {
    MEM_DEBUG_FUNCTION();
    
    if (m_accumulated_texture) {
        MEM_DEBUG_FREE(&m_accumulated_texture);
        glDeleteTextures(1, &m_accumulated_texture);
        m_accumulated_texture = 0;
    }
    
    if (m_history_texture) {
        MEM_DEBUG_FREE(&m_history_texture);
        glDeleteTextures(1, &m_history_texture);
        m_history_texture = 0;
    }
    
    if (m_motion_vectors) {
        glDeleteTextures(1, &m_motion_vectors);
        m_motion_vectors = 0;
    }
    
    if (m_denoised_texture) {
        MEM_DEBUG_FREE(&m_denoised_texture);
        glDeleteTextures(1, &m_denoised_texture);
        m_denoised_texture = 0;
    }
    
    if (m_ldr_output_texture) {
        MEM_DEBUG_FREE(&m_ldr_output_texture);
        glDeleteTextures(1, &m_ldr_output_texture);
        m_ldr_output_texture = 0;
    }
    
    if (m_accumulation_fbo) {
        glDeleteFramebuffers(1, &m_accumulation_fbo);
        m_accumulation_fbo = 0;
    }
    
    MEM_DEBUG_RETURN();
}

} // namespace PathTracing