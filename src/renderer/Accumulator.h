#pragma once

#include "math/Vec2.h"
#include <memory>

class Shader;

class Accumulator {
public:
    Accumulator();
    ~Accumulator();
    
    // Initialize/resize accumulation buffers
    void initialize(int width, int height);
    void resize(int width, int height);
    
    // Accumulation control
    void reset();
    void accumulate(unsigned int source_texture);
    unsigned int get_result_texture() const { return m_accum_texture; }
    
    // Sample counting
    int get_sample_count() const { return m_sample_count; }
    void increment_samples(int count) { m_sample_count += count; }
    
    // State
    bool needs_reset() const { return m_needs_reset; }
    void mark_dirty() { m_needs_reset = true; }
    
private:
    void create_resources();
    void cleanup_resources();
    
    // HDR accumulation buffer (float32 RGBA)
    unsigned int m_accum_texture = 0;
    unsigned int m_accum_fbo = 0;
    
    // Accumulation shader (additive blend)
    std::shared_ptr<Shader> m_accum_shader;
    
    // Fullscreen quad for blitting
    unsigned int m_quad_vao = 0;
    unsigned int m_quad_vbo = 0;
    
    int m_width = 0;
    int m_height = 0;
    int m_sample_count = 0;
    bool m_needs_reset = true;
};