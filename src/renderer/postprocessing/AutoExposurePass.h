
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
    
    void compute_exposure(unsigned int input_hdr);
    
    float get_exposure() const { return m_current_exposure; }
    
    void set_adaptation_speed(float speed) { m_adaptation_speed = speed; }
    void set_min_exposure(float min_exp) { m_min_exposure = min_exp; }
    void set_max_exposure(float max_exp) { m_max_exposure = max_exp; }
    
private:
    void create_resources();
    void load_shaders();
    void create_fullscreen_quad();
    void compute_average_luminance(unsigned int input_hdr);
    void adapt_exposure(float delta_time);
    void cleanup();
    
    std::shared_ptr<Shader> m_luminance_shader;
    std::shared_ptr<Shader> m_downsample_shader;
    
    unsigned int m_luminance_texture = 0;
    unsigned int m_mip_chain[8] = {0};
    int m_mip_count = 0;
    
    unsigned int m_fbo = 0;
    
    unsigned int m_quad_vao = 0;
    unsigned int m_quad_vbo = 0;
    
    float m_current_exposure = 1.0f;
    float m_target_exposure = 1.0f;
    float m_adaptation_speed = 3.0f;
    float m_min_exposure = 0.1f;
    float m_max_exposure = 10.0f;
    
    float m_last_time = 0.0f;
    
    int m_width = 0;
    int m_height = 0;
};

} // namespace PathTracing
