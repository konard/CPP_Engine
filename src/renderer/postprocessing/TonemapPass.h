#pragma once

#include "math/Vec2.h"
#include <memory>

class Shader;

namespace PathTracing {

class TonemapPass {
public:
    TonemapPass();
    ~TonemapPass();
    
    void initialize(int width, int height);
    void resize(int width, int height);
    
    void apply(unsigned int input_hdr, unsigned int output_ldr);
    
    void set_exposure(float exposure);
    float get_exposure() const;
    
    void set_aces_enabled(bool enable);
    bool is_aces_enabled() const;
    
private:
    void load_shader();
    void create_framebuffer();
    void create_fullscreen_quad();
    
    std::shared_ptr<Shader> m_shader;
    
    unsigned int m_fbo = 0;
    unsigned int m_quad_vao = 0;
    unsigned int m_quad_vbo = 0;
    
    float m_exposure = 1.0f;
    bool m_aces_enabled = true;
    
    int m_width = 0;
    int m_height = 0;
};

} // namespace PathTracing