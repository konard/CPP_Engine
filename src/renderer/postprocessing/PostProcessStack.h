#pragma once

#include <memory>

namespace PathTracing {

class BloomPass;
class TonemapPass;
class DOFPass;
class VignettePass;
class ChromaticAberrationPass;
class AutoExposurePass;

struct PostProcessConfig {
    bool enable_bloom = true;
    bool enable_dof = false;
    bool enable_vignette = false;
    bool enable_chromatic_aberration = false;
    bool enable_auto_exposure = true;
    bool enable_aces_tonemap = true;
    
    float exposure = 1.0f;
    float bloom_intensity = 0.15f;
    float bloom_threshold = 1.0f;
    
    float dof_focus_distance = 10.0f;
    float dof_aperture = 0.5f;
    float dof_focal_length = 50.0f;
    
    float vignette_intensity = 0.3f;
    float vignette_smoothness = 0.5f;
    
    float chromatic_aberration_strength = 0.5f;
    
    float auto_exposure_speed = 1.0f;
    float auto_exposure_min = 0.1f;
    float auto_exposure_max = 10.0f;
};

class PostProcessStack {
public:
    PostProcessStack();
    ~PostProcessStack();
    
    void initialize(int width, int height);
    void resize(int width, int height);
    
    void apply(unsigned int input_hdr, unsigned int output_ldr);
    
    void set_bloom_enabled(bool enable) { m_config.enable_bloom = enable; }
    void set_dof_enabled(bool enable) { m_config.enable_dof = enable; }
    void set_auto_exposure_enabled(bool enable) { m_config.enable_auto_exposure = enable; }
    
    void set_exposure(float exposure) { m_config.exposure = exposure; }
    float get_exposure() const { return m_config.exposure; }

    void set_vignette_enabled(bool enable) { m_config.enable_vignette = enable; }
    void set_chromatic_aberration_enabled(bool enable) { m_config.enable_chromatic_aberration = enable; }

    void set_focus_distance(float distance) { m_config.dof_focus_distance = distance; }
    void set_aperture(float aperture) { m_config.dof_aperture = aperture; }

    void set_bloom_intensity(float intensity) { m_config.bloom_intensity = intensity; }
    void set_bloom_threshold(float threshold) { m_config.bloom_threshold = threshold; }
    
    void set_aces_tonemap(bool enable) { m_config.enable_aces_tonemap = enable; }
    bool is_aces_tonemap_enabled() const { return m_config.enable_aces_tonemap; }
    
    PostProcessConfig& config() { return m_config; }
    const PostProcessConfig& config() const { return m_config; }
    
private:
    void create_intermediate_textures();
    void cleanup();
    
    std::unique_ptr<BloomPass> m_bloom;
    std::unique_ptr<TonemapPass> m_tonemap;
    std::unique_ptr<DOFPass> m_dof;
    std::unique_ptr<VignettePass> m_vignette;
    std::unique_ptr<ChromaticAberrationPass> m_chromatic_aberration;
    std::unique_ptr<AutoExposurePass> m_auto_exposure;
    
    unsigned int m_temp_texture[2] = {0, 0};
    
    PostProcessConfig m_config;
    
    int m_width = 0;
    int m_height = 0;
};

} // namespace PathTracing