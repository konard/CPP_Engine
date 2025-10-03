#pragma once

#include "math/Vec2.h"
#include <memory>

class Shader;

namespace PathTracing {

class DOFPass {
public:
    DOFPass();
    ~DOFPass();
    
    void initialize(int width, int height);
    void resize(int width, int height);
    
    void apply(unsigned int input_texture, unsigned int output_texture);
    
    void set_focus_distance(float distance) { m_focus_distance = distance; }
    void set_aperture(float aperture) { m_aperture = aperture; }
    void set_focal_length(float length) { m_focal_length = length; }
    
    float get_focus_distance() const { return m_focus_distance; }
    float get_aperture() const { return m_aperture; }
    float get_focal_length() const { return m_focal_length; }
    
private:
    void create_resources();
    void load_shader();
    void create_fullscreen_quad();
    void cleanup();
    
    std::shared_ptr<Shader> m_shader;
    
    unsigned int m_coc_texture = 0;
    unsigned int m_fbo = 0;
    
    unsigned int m_quad_vao = 0;
    unsigned int m_quad_vbo = 0;
    
    float m_focus_distance = 10.0f;
    float m_aperture = 0.5f;
    float m_focal_length = 50.0f;
    
    int m_width = 0;
    int m_height = 0;
};

} // namespace PathTracing