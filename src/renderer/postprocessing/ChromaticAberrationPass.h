#pragma once

#include "math/Vec2.h"
#include <memory>

class Shader;

namespace PathTracing {

class ChromaticAberrationPass {
public:
    ChromaticAberrationPass();
    ~ChromaticAberrationPass();
    
    void initialize(int width, int height);
    void resize(int width, int height);
    void apply(unsigned int input_texture, unsigned int output_texture);
    
    void set_strength(float strength) { m_strength = strength; }
    
private:
    void load_shader();
    void create_fullscreen_quad();
    
    std::shared_ptr<Shader> m_shader;
    unsigned int m_fbo = 0;
    unsigned int m_quad_vao = 0;
    unsigned int m_quad_vbo = 0;
    
    float m_strength = 0.5f;
    
    int m_width = 0;
    int m_height = 0;
};

} // namespace PathTracing