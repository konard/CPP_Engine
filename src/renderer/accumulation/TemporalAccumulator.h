#pragma once

#include "math/Mat4.h"
#include "math/Vec2.h"
#include <memory>

class Shader;
namespace MiniGPU { class CameraBase; }

namespace PathTracing {

struct TemporalConfig {
    float blend_min = 0.02f;
    float blend_max = 0.2f;
    float variance_clip_gamma = 1.5f;
    bool enable_variance_clipping = true;
    bool enable_history_validation = true;
    float disocclusion_threshold = 0.1f;
};

class TemporalAccumulator {
public:
    TemporalAccumulator();
    ~TemporalAccumulator();
    
    void initialize(int width, int height);
    void resize(int width, int height);
    
    void accumulate(unsigned int input_texture, const MiniGPU::CameraBase& camera);
    
    void update_motion_vectors(const MiniGPU::CameraBase& camera);
    
    void increment_samples(int count);
    int get_sample_count() const;
    void reset();
    
    unsigned int get_accumulated_texture() const;
    unsigned int get_denoised_texture() const;
    unsigned int get_ldr_output_texture() const;
    unsigned int get_variance_texture() const;
    unsigned int get_motion_vector_texture() const;
    
    void set_config(const TemporalConfig& config) { m_config = config; }
    const TemporalConfig& get_config() const { return m_config; }
    
    float get_average_variance() const;
    
private:
    void create_textures();
    void create_framebuffers();
    void load_shaders();
    void create_fullscreen_quad();
    void cleanup_resources();
    
    float compute_blend_factor(int sample_count) const;
    void swap_history_buffers();
    
    // Textures
    unsigned int m_accumulated_texture = 0;
    unsigned int m_history_texture[2] = {0, 0};
    int m_current_history_idx = 0;
    
    unsigned int m_motion_vectors = 0;
    unsigned int m_variance_texture = 0;
    unsigned int m_denoised_texture = 0;
    unsigned int m_ldr_output_texture = 0;
    
    unsigned int m_depth_texture = 0;
    unsigned int m_moments_texture = 0;
    
    // Framebuffers
    unsigned int m_accumulation_fbo = 0;
    unsigned int m_motion_fbo = 0;
    unsigned int m_variance_fbo = 0;
    
    // Shaders
    std::shared_ptr<Shader> m_accumulation_shader;
    std::shared_ptr<Shader> m_motion_vector_shader;
    std::shared_ptr<Shader> m_variance_shader;
    
    // Fullscreen quad
    unsigned int m_quad_vao = 0;
    unsigned int m_quad_vbo = 0;
    
    // Camera tracking
    Mat4 m_prev_view_proj;
    Mat4 m_prev_inv_view_proj;
    Vec2 m_prev_jitter;
    
    // Config
    TemporalConfig m_config;
    
    // State
    int m_sample_count = 0;
    
    // Viewport
    int m_width = 0;
    int m_height = 0;
};

} // namespace PathTracing