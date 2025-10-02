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
    
    float compute_luminance(unsigned int input_hdr);
    float compute_exposure(float avg_luminance);
    
    void set_min_exposure(float min_exp);
    void set_max_exposure(float max_exp);
    void set_adaptation_speed(float speed);
    
private:
    void load_shader();
    void create_luminance_buffers();
    void cleanup_resources();
    
    std::shared_ptr<Shader> m_luminance_shader;
    
    unsigned int m_luminance_texture = 0;
    unsigned int m_fbo = 0;
    
    float m_current_exposure = 1.0f;
    float m_target_luminance = 0.18f;
    float m_min_exposure = 0.1f;
    float m_max_exposure = 10.0f;
    float m_adaptation_speed = 2.0f;
    
    int m_width = 0;
    int m_height = 0;
};

} // namespace PathTracing