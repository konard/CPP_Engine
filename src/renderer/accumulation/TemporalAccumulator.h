#pragma once

#include "math/Mat4.h"
#include <memory>

class Shader;
namespace MiniGPU { class CameraBase; }

namespace PathTracing {

class TemporalAccumulator {
public:
    TemporalAccumulator();
    ~TemporalAccumulator();
    
    void initialize(int width, int height);
    void resize(int width, int height);
    
    // Main accumulation pass
    void accumulate(unsigned int input_texture, const MiniGPU::CameraBase& camera);
    
    // Motion vector management
    void update_motion_vectors(const MiniGPU::CameraBase& camera);
    
    // Sample tracking
    void increment_samples(int count);
    int get_sample_count() const;
    void reset();
    
    // Output textures
    unsigned int get_accumulated_texture() const;
    unsigned int get_denoised_texture() const;
    unsigned int get_ldr_output_texture() const;
    
private:
    void create_textures();
    void create_framebuffers();
    void load_shaders();
    void create_fullscreen_quad();
    void copy_texture(unsigned int src, unsigned int dst);
    void cleanup_resources();
    
    float compute_blend_factor() const;
    
    // Textures
    unsigned int m_accumulated_texture = 0;    // HDR accumulated result
    unsigned int m_history_texture = 0;        // Previous frame for reprojection
    unsigned int m_motion_vectors = 0;         // Per-pixel motion vectors
    unsigned int m_denoised_texture = 0;       // Denoised output
    unsigned int m_ldr_output_texture = 0;     // Final LDR output
    
    // Framebuffers
    unsigned int m_accumulation_fbo = 0;
    
    // Shaders
    std::shared_ptr<Shader> m_accumulation_shader;
    std::shared_ptr<Shader> m_motion_vector_shader;
    
    // Fullscreen quad
    unsigned int m_quad_vao = 0;
    unsigned int m_quad_vbo = 0;
    
    // Camera tracking for motion vectors
    Mat4 m_prev_view_proj;
    
    // Accumulation state
    int m_sample_count = 0;
    
    // Viewport
    int m_width = 0;
    int m_height = 0;
};

} // namespace PathTracing