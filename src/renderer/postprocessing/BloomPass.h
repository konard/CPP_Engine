#pragma once

#include "math/Vec2.h"
#include <memory>
#include <vector>

class Shader;

namespace PathTracing {

class BloomPass {
public:
    BloomPass();
    ~BloomPass();
    
    void initialize(int width, int height);
    void resize(int width, int height);
    
    void apply(unsigned int input_hdr, unsigned int output_hdr);
    
    void set_intensity(float intensity);
    void set_threshold(float threshold);
    void set_filter_radius(float radius);
    
private:
    struct MipLevel {
        unsigned int texture = 0;
        int width = 0;
        int height = 0;
    };
    
    void create_mip_chain();
    void create_framebuffers();
    void load_shaders();
    void create_fullscreen_quad();
    
    void extract_bright_areas(unsigned int input_hdr);
    void downsample_pass();
    void upsample_pass();
    void composite_pass(unsigned int input_hdr, unsigned int output_hdr);
    
    void cleanup_resources();
    
    std::shared_ptr<Shader> m_bright_pass_shader;
    std::shared_ptr<Shader> m_downsample_shader;
    std::shared_ptr<Shader> m_upsample_shader;
    std::shared_ptr<Shader> m_composite_shader;
    
    std::vector<MipLevel> m_mip_chain;
    std::vector<unsigned int> m_fbos;
    
    unsigned int m_bright_texture = 0;
    unsigned int m_bright_fbo = 0;
    unsigned int m_composite_fbo = 0;
    
    unsigned int m_quad_vao = 0;
    unsigned int m_quad_vbo = 0;
    
    static constexpr int MAX_MIP_LEVELS = 8;
    int m_mip_levels = 0;
    
    float m_intensity = 0.04f;
    float m_threshold = 1.0f;
    float m_soft_threshold = 0.5f;
    float m_filter_radius = 0.005f;
    
    int m_width = 0;
    int m_height = 0;
};

} // namespace PathTracing