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
    
    void denoise(unsigned int input_texture, 
                unsigned int output_texture,
                int sample_count) override;
    
    DenoiserType get_type() const override { return DenoiserType::Spatial; }
    
private:
    std::shared_ptr<Shader> m_denoise_shader;
    
    unsigned int m_temp_texture = 0;
    unsigned int m_temp_fbo = 0;
    
    unsigned int m_quad_vao = 0;
    unsigned int m_quad_vbo = 0;
    
    int m_width = 0;
    int m_height = 0;
};

} // namespace PathTracing