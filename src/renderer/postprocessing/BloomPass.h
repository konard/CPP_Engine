#pragma once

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
    
    void set_intensity(float intensity) { m_intensity = intensity; }
    void set_threshold(float threshold) { m_threshold = threshold; }
    void set_radius(float radius) { m_radius = radius; }
    
private:
    void create_mip_chain();
    void cleanup_mip_chain();
    
    void downsample(unsigned int src, unsigned int dst, int level);
    void upsample(unsigned int src, unsigned int dst, int level);
    
    std::shared_ptr<Shader> m_threshold_shader;
    std::shared_ptr<Shader> m_downsample_shader;
    std::shared_ptr<Shader> m_upsample_shader;
    std::shared_ptr<Shader> m_composite_shader;
    
    // Mip chain (progressive downsampling)
    static constexpr int MAX_MIPS = 6;
    unsigned int m_mip_textures[MAX_MIPS] = {0};
    unsigned int m_mip_fbos[MAX_MIPS] = {0};
    int m_mip_widths[MAX_MIPS] = {0};
    int m_mip_heights[MAX_MIPS] = {0};
    int m_mip_count = 0;
    
    unsigned int m_quad_vao = 0;
    unsigned int m_quad_vbo = 0;
    
    float m_intensity = 0.04f;
    float m_threshold = 1.0f;  // Brightness threshold
    float m_radius = 1.0f;
    
    int m_width = 0;
    int m_height = 0;
};

} // namespace PathTracing