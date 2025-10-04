#include "utils/ResourceManager.h"
#include "core/Logger.h"
#include <glad/glad.h>
#include "renderer/pathtracing/AdaptiveSampler.h"
#include <algorithm>
#include <numeric>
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

AdaptiveSampler::AdaptiveSampler() {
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

AdaptiveSampler::~AdaptiveSampler() {
    cleanup();
    
    if (m_quad_vao) {
        glDeleteVertexArrays(1, &m_quad_vao);
        glDeleteBuffers(1, &m_quad_vbo);
    }
}

void AdaptiveSampler::initialize(int width, int height) {
    m_width = width;
    m_height = height;
    
    m_variance_cpu.resize(width * height, 0.0f);
    
    load_shader();
    create_resources();
}

void AdaptiveSampler::resize(int width, int height) {
    cleanup();
    
    m_width = width;
    m_height = height;
    m_variance_cpu.resize(width * height, 0.0f);
    
    create_resources();
}

void AdaptiveSampler::create_resources() {
    glGenTextures(1, &m_variance_texture);
    glBindTexture(GL_TEXTURE_2D, m_variance_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R32F, m_width, m_height, 
                 0, GL_RED, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    
    glGenFramebuffers(1, &m_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, 
                           GL_TEXTURE_2D, m_variance_texture, 0);
    
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        LOG_ERROR("Variance framebuffer incomplete");
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void AdaptiveSampler::load_shader() {
    m_variance_shader = Rendering::ResourceManager::instance().load_shader(
        "variance_estimation",
        "shaders/fullscreen.vert",
        "shaders/variance_estimation.frag"
    );
}

void AdaptiveSampler::compute_variance(unsigned int radiance_texture, 
                                       unsigned int history_texture) {
    if (!m_variance_shader || !m_variance_shader->isValid()) {
        return;
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glViewport(0, 0, m_width, m_height);
    glClear(GL_COLOR_BUFFER_BIT);
    
    m_variance_shader->use();
    
    m_variance_shader->setInt("u_currentFrame", 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, radiance_texture);
    
    m_variance_shader->setInt("u_historyFrame", 1);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, history_texture);
    
    m_variance_shader->setVec2("u_texelSize", Vec2{
        1.0f / m_width, 
        1.0f / m_height
    });
    
    glBindVertexArray(m_quad_vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    
    m_variance_shader->unuse();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    
    readback_variance();
}

void AdaptiveSampler::readback_variance() {
    glBindTexture(GL_TEXTURE_2D, m_variance_texture);
    glGetTexImage(GL_TEXTURE_2D, 0, GL_RED, GL_FLOAT, m_variance_cpu.data());
    glBindTexture(GL_TEXTURE_2D, 0);
}

float AdaptiveSampler::get_average_variance() const {
    if (m_variance_cpu.empty()) return 0.0f;
    
    float sum = std::accumulate(m_variance_cpu.begin(), m_variance_cpu.end(), 0.0f);
    return sum / m_variance_cpu.size();
}

float AdaptiveSampler::get_max_variance() const {
    if (m_variance_cpu.empty()) return 0.0f;
    
    return *std::max_element(m_variance_cpu.begin(), m_variance_cpu.end());
}

int AdaptiveSampler::compute_adaptive_spp(float variance, int base_spp) {
    if (variance < m_variance_threshold) {
        return base_spp;
    }
    
    constexpr float high_variance_threshold = 0.1f;
    
    if (variance > high_variance_threshold) {
        return base_spp * 4;
    } else if (variance > m_variance_threshold * 5.0f) {
        return base_spp * 2;
    }
    
    return base_spp;
}

void AdaptiveSampler::cleanup() {
    if (m_variance_texture) {
        glDeleteTextures(1, &m_variance_texture);
        m_variance_texture = 0;
    }
    
    if (m_fbo) {
        glDeleteFramebuffers(1, &m_fbo);
        m_fbo = 0;
    }
}

} // namespace PathTracing