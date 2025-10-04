#pragma once

namespace PathTracing {

class AutoExposure {
public:
    AutoExposure();
    ~AutoExposure();
    
    void initialize(int width, int height);
    void resize(int width, int height);
    
    float compute_exposure(unsigned int hdr_texture);
    
    void set_adaptation_speed(float speed) { m_adaptation_speed = speed; }
    void set_min_luminance(float lum) { m_min_luminance = lum; }
    void set_max_luminance(float lum) { m_max_luminance = lum; }
    
    float get_current_exposure() const { return m_current_exposure; }

private:
    void create_mipmap_chain();
    void cleanup();
    float compute_average_luminance(unsigned int texture);

private:
    int m_width = 0;
    int m_height = 0;
    
    unsigned int m_luminance_texture = 0;
    unsigned int m_fbo = 0;
    
    float m_current_exposure = 1.0f;
    float m_target_exposure = 1.0f;
    float m_adaptation_speed = 2.0f;
    
    float m_min_luminance = 0.001f;
    float m_max_luminance = 10.0f;
};

} // namespace PathTracing