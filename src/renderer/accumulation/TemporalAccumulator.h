#pragma once

#include "math/Vec2.h"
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
    
    // Accumulate new sample
    void accumulate(unsigned int radiance_texture, 
                   const MiniGPU::CameraBase& camera);
    
    // Output: accumulated HDR buffer
    unsigned int get_accumulated_texture() const { return m_accum_texture; }
    
    // Sample count
    int get_sample_count() const { return m_sample_count; }
    void increment_samples(int count) { m_sample_count += count; }
    
    // Reset
    void reset();
    void mark_dirty() { m_needs_reset = true; }
    
    // Motion vectors (for temporal reprojection)
    void update_motion_vectors(const MiniGPU::CameraBase& camera);
    
private:
    void create_resources();
    void cleanup_resources();
    
    void render_motion_vectors(const MiniGPU::CameraBase& camera);
    void render_accumulation(unsigned int radiance_texture);
    
    // HDR accumulation buffer
    unsigned int m_accum_texture = 0;
    unsigned int m_accum_fbo = 0;
    
    // History buffer (previous frame)
    unsigned int m_history_texture = 0;
    unsigned int m_history_fbo = 0;
    
    // Motion vectors (RG16F: screen-space velocity)
    unsigned int m_motion_vectors_texture = 0;
    unsigned int m_motion_vectors_fbo = 0;
    
    // Depth buffer (for reprojection validation)
    unsigned int m_depth_texture = 0;
    
    // Shaders
    std::shared_ptr<Shader> m_motion_shader;
    std::shared_ptr<Shader> m_accumulate_shader;
    
    // Fullscreen quad
    unsigned int m_quad_vao = 0;
    unsigned int m_quad_vbo = 0;
    
    // Previous frame matrices
    Mat4 m_prev_view;
    Mat4 m_prev_projection;
    
    // State
    int m_sample_count = 0;
    bool m_needs_reset = true;
    bool m_first_frame = true;
    
    int m_width = 0;
    int m_height = 0;
};

} // namespace PathTracing