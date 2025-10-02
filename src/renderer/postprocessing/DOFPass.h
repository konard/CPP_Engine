#pragma once

#include <memory>

class Shader;

namespace PathTracing {

class DOFPass {
public:
    DOFPass();
    ~DOFPass();
    
    void initialize(int width, int height);
    void resize(int width, int height);
    
    void apply(unsigned int input, unsigned int output);
    
    void set_focus_distance(float distance);
    void set_aperture(float aperture);
    
private:
    void load_shader();
    void create_fullscreen_quad();
    
    std::shared_ptr<Shader> m_shader;
    
    unsigned int m_fbo = 0;
    unsigned int m_quad_vao = 0;
    unsigned int m_quad_vbo = 0;
    
    float m_focus_distance = 10.0f;
    float m_aperture = 0.1f;
    
    int m_width = 0;
    int m_height = 0;
};

} // namespace PathTracing