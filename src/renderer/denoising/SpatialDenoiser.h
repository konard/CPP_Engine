#pragma once

#include "DenoiserInterface.h"
#include <memory>

class Shader;

namespace PathTracing {

class SpatialDenoiser : public DenoiserInterface {
public:
    SpatialDenoiser();
    ~SpatialDenoiser() override;
    
    void initialize(int width, int height) override;
    void resize(int width, int height) override;
    void denoise(unsigned int input_texture, unsigned int output_texture, int iterations) override;
    
    void set_filter_radius(float radius) { m_filter_radius = radius; }
    float get_filter_radius() const { return m_filter_radius; }

    DenoiserType get_type() const override { return DenoiserType::Spatial; }
    
private:
    void load_shader();
    void create_fullscreen_quad();
    
    std::shared_ptr<Shader> m_shader;  
    
    unsigned int m_fbo = 0;             
    unsigned int m_temp_textures[2] = {0, 0}; 
    
    unsigned int m_quad_vao = 0;
    unsigned int m_quad_vbo = 0;
    
    float m_filter_radius = 3.0f; 
    
    int m_width = 0;
    int m_height = 0;
};

} // namespace PathTracing