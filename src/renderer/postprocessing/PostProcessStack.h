#pragma once

#include <memory>

namespace PathTracing {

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
    
    // Main post-process pipeline
    void apply(unsigned int input_hdr, unsigned int output_ldr);
    
    // Configuration
    void set_bloom_enabled(bool enable);
    void set_dof_enabled(bool enable);
    void set_auto_exposure_enabled(bool enable);
    
    // Exposure control
    void set_exposure(float exposure);
    float get_exposure() const;
    
    // Tonemap settings
    void set_aces_tonemap(bool enable);
    bool is_aces_tonemap_enabled() const;
    
private:
    void create_intermediate_textures();
    void cleanup_resources();
    
    std::unique_ptr<TonemapPass> m_tonemap_pass;
    std::unique_ptr<BloomPass> m_bloom_pass;
    std::unique_ptr<DOFPass> m_dof_pass;
    std::unique_ptr<AutoExposurePass> m_auto_exposure_pass;
    
    // Intermediate textures
    unsigned int m_intermediate_hdr = 0;
    unsigned int m_intermediate_ldr = 0;
    
    // Configuration
    bool m_bloom_enabled = true;
    bool m_dof_enabled = false;
    bool m_auto_exposure_enabled = true;
    bool m_aces_tonemap = true;
    
    float m_current_exposure = 1.0f;
    
    int m_width = 0;
    int m_height = 0;
};

} // namespace PathTracing