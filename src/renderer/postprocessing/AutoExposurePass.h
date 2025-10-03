#pragma once

#include <memory>

class Shader;

namespace PathTracing {

class AutoExposurePass {
public:
    AutoExposurePass();
    ~AutoExposurePass();
    
    void initialize(int width, int height);
    void resize(int width, int height);
    
    // Compute average scene luminance
    float compute_luminance(unsigned int input_hdr);
    
    // Compute exposure from luminance
    float compute_exposure(float avg_luminance);
    
private:
    void load_shader();
    void create_luminance_buffers();
    void create_fullscreen_quad();
    void cleanup_resources();
    
    std::shared_ptr<Shader> m_luminance_shader;
    
    unsigned int m_luminance_texture = 0;
    unsigned int m_fbo = 0;
    
    unsigned int m_quad_vao = 0;
    unsigned int m_quad_vbo = 0;
    
    float m_current_exposure = 1.0f;
    float m_cached_luminance = 0.18f;  
    int m_frame_counter = 0;     
    
    int m_width = 0;
    int m_height = 0;
};

} // namespace PathTracing