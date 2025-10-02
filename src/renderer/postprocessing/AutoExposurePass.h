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
    
    // Calculate luminance and return adaptive exposure value
    float calculate(unsigned int input_hdr, float delta_time);
    
    void set_min_luminance(float min_lum) { m_min_luminance = min_lum; }
    void set_max_luminance(float max_lum) { m_max_luminance = max_lum; }
    void set_adaptation_speed(float speed) { m_adaptation_speed = speed; }
    
private:
    void create_luminance_chain();
    void cleanup_luminance_chain();
    
    std::shared_ptr<Shader> m_luminance_shader;
    std::shared_ptr<Shader> m_average_shader;
    
    // Mip chain for progressive averaging (1x1 at end)
    static constexpr int MAX_MIPS = 10;
    unsigned int m_luminance_textures[MAX_MIPS] = {0};
    unsigned int m_luminance_fbos[MAX_MIPS] = {0};
    int m_mip_count = 0;
    
    unsigned int m_quad_vao = 0;
    unsigned int m_quad_vbo = 0;
    
    float m_current_exposure = 1.0f;
    float m_target_exposure = 1.0f;
    
    float m_min_luminance = 0.1f;
    float m_max_luminance = 10.0f;
    float m_adaptation_speed = 3.0f;  // Smooth transition
    
    int m_width = 0;
    int m_height = 0;
};

} // namespace PathTracing