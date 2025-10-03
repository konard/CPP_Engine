#pragma once

#include "renderer/Shader.h"
#include "math/Vec2.h"
#include <memory>
#include <vector>

namespace PathTracing {

class AdaptiveSampler {
public:
    AdaptiveSampler();
    ~AdaptiveSampler();
    
    void initialize(int width, int height);
    void resize(int width, int height);
    
    void compute_variance(unsigned int radiance_texture, 
                         unsigned int history_texture);
    
    const std::vector<float>& get_variance_map() const { return m_variance_cpu; }
    unsigned int get_variance_texture() const { return m_variance_texture; }
    
    float get_average_variance() const;
    float get_max_variance() const;
    
    int compute_adaptive_spp(float variance, int base_spp = 1);
    
    void set_variance_threshold(float threshold) { m_variance_threshold = threshold; }
    float get_variance_threshold() const { return m_variance_threshold; }
    
private:
    void create_resources();
    void load_shader();
    void cleanup();
    void readback_variance();
    
    std::shared_ptr<Shader> m_variance_shader;
    
    unsigned int m_variance_texture = 0;
    unsigned int m_fbo = 0;
    
    unsigned int m_quad_vao = 0;
    unsigned int m_quad_vbo = 0;
    
    std::vector<float> m_variance_cpu;
    
    float m_variance_threshold = 0.01f;
    
    int m_width = 0;
    int m_height = 0;
};

} // namespace PathTracing