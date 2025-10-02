#pragma once

#include <memory>
#include <vector>

namespace PathTracing {

class PostProcessPass;
class TonemapPass;
class BloomPass;
class DOFPass;
class AutoExposurePass;

class PostProcessStack {
public:
    PostProcessStack();
    ~PostProcessStack();
    
    void initialize(int width, int height);
    void resize(int width, int height);
    
    // Process: HDR input → LDR output
    void process(unsigned int hdr_texture, unsigned int output_texture);
    
    // Enable/disable passes
    void set_bloom_enabled(bool enabled);
    void set_dof_enabled(bool enabled);
    void set_auto_exposure_enabled(bool enabled);
    
    // Parameters
    void set_exposure(float exposure);
    void set_bloom_intensity(float intensity);
    void set_dof_focus_distance(float distance);
    void set_dof_aperture(float aperture);
    
private:
    void create_intermediate_buffers();
    void cleanup_buffers();
    
    std::unique_ptr<TonemapPass> m_tonemap;
    std::unique_ptr<BloomPass> m_bloom;
    std::unique_ptr<DOFPass> m_dof;
    std::unique_ptr<AutoExposurePass> m_auto_exposure;
    
    // Intermediate buffers (ping-pong)
    unsigned int m_temp_texture_a = 0;
    unsigned int m_temp_texture_b = 0;
    unsigned int m_temp_fbo = 0;
    
    int m_width = 0;
    int m_height = 0;
    
    // Settings
    bool m_bloom_enabled = true;
    bool m_dof_enabled = false;
    bool m_auto_exposure_enabled = true;
};

} // namespace PathTracing