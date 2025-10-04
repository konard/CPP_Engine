#pragma once

#include <memory>

namespace PathTracing {

class AdaptiveSampling {
public:
    AdaptiveSampling();
    ~AdaptiveSampling();
    
    void initialize(int width, int height);
    void resize(int width, int height);
    
    void compute_variance(unsigned int color_texture, 
                         unsigned int history_texture,
                         int frame_count);
    
    unsigned int get_variance_map() const { return m_variance_texture; }
    unsigned int get_sample_count_map() const { return m_sample_count_texture; }
    
    void set_variance_threshold(float threshold) { m_variance_threshold = threshold; }
    float get_variance_threshold() const { return m_variance_threshold; }
    
    void set_min_samples(int samples) { m_min_samples = samples; }
    void set_max_samples(int samples) { m_max_samples = samples; }

private:
    void create_textures();
    void cleanup();

private:
    int m_width = 0;
    int m_height = 0;
    
    unsigned int m_variance_texture = 0;
    unsigned int m_sample_count_texture = 0;
    unsigned int m_fbo = 0;
    
    unsigned int m_variance_shader = 0;
    
    float m_variance_threshold = 0.01f;
    int m_min_samples = 1;
    int m_max_samples = 64;
};

} // namespace PathTracing