#pragma once

#include <string>
#include <optional>

namespace Rendering {

enum class QualityPreset {
    Low,          // Fast preview, minimal quality
    Medium,       // Balanced quality/performance
    High,         // High quality, slower
    Ultra,        // Maximum quality
    Custom        // User-defined settings
};

enum class DenoiserType {
    None,
    Spatial,      // Fast bilateral filter
    OIDN          // Intel Open Image Denoise
};

struct PathTracingConfig {
    int samples_per_pixel = 32;
    int max_bounces = 8;
    int tile_size = 64;
    
    bool use_adaptive_sampling = true;
    float adaptive_threshold = 0.01f;
    
    bool russian_roulette = true;
    int russian_roulette_start_bounce = 3;
    
    [[nodiscard]] constexpr bool validate() const {
        return samples_per_pixel > 0 &&
               max_bounces > 0 &&
               tile_size > 0 &&
               adaptive_threshold > 0.0f &&
               russian_roulette_start_bounce >= 0;
    }
};

struct AccumulationConfig {
    bool enable_temporal = true;
    bool enable_motion_vectors = true;
    
    float blend_factor = 0.1f;
    int max_history_frames = 64;
    
    bool clamp_history = true;
    float clamp_radius = 1.5f;
    
    [[nodiscard]] constexpr bool validate() const {
        return blend_factor > 0.0f && blend_factor <= 1.0f &&
               max_history_frames > 0 &&
               clamp_radius >= 0.0f;
    }
};

struct DenoiseConfig {
    DenoiserType type = DenoiserType::OIDN;
    
    int min_samples_before_denoise = 4;
    int max_samples_before_stop = 64;
    
    float spatial_radius = 3.0f;
    float spatial_sigma = 1.0f;
    
    [[nodiscard]] constexpr bool validate() const {
        return min_samples_before_denoise >= 0 &&
               max_samples_before_stop > min_samples_before_denoise &&
               spatial_radius >= 0.0f &&
               spatial_sigma > 0.0f;
    }
};

struct PostProcessConfig {
    bool enable_bloom = true;
    float bloom_intensity = 0.04f;
    float bloom_threshold = 1.0f;
    int bloom_iterations = 5;
    
    bool enable_dof = false;
    float dof_focus_distance = 10.0f;
    float dof_aperture = 0.1f;
    
    bool enable_auto_exposure = true;
    float manual_exposure = 1.0f;
    
    bool use_aces_tonemap = true;
    float gamma = 2.2f;
    float contrast = 1.05f;
    float saturation = 1.0f;
    
    [[nodiscard]] constexpr bool validate() const {
        return bloom_intensity >= 0.0f &&
               bloom_threshold >= 0.0f &&
               bloom_iterations > 0 &&
               dof_focus_distance > 0.0f &&
               dof_aperture >= 0.0f &&
               manual_exposure > 0.0f &&
               gamma > 0.0f &&
               contrast >= 0.0f &&
               saturation >= 0.0f;
    }
};

struct RenderConfig {
    PathTracingConfig path_tracing;
    AccumulationConfig accumulation;
    DenoiseConfig denoise;
    PostProcessConfig post_process;
    
    QualityPreset preset = QualityPreset::High;
    
    [[nodiscard]] bool validate() const {
        return path_tracing.validate() &&
               accumulation.validate() &&
               denoise.validate() &&
               post_process.validate();
    }
    
    static RenderConfig from_preset(QualityPreset preset);
    
    bool save_to_file(const std::string& path) const;
    static std::optional<RenderConfig> load_from_file(const std::string& path);
};

// Preset implementations
inline RenderConfig RenderConfig::from_preset(QualityPreset preset) {
    RenderConfig config;
    config.preset = preset;
    
    switch (preset) {
        case QualityPreset::Low:
            config.path_tracing.samples_per_pixel = 8;
            config.path_tracing.max_bounces = 4;
            config.denoise.type = DenoiserType::Spatial;
            config.post_process.enable_bloom = false;
            config.post_process.enable_auto_exposure = false;
            break;
            
        case QualityPreset::Medium:
            config.path_tracing.samples_per_pixel = 16;
            config.path_tracing.max_bounces = 6;
            config.denoise.type = DenoiserType::Spatial;
            config.post_process.enable_bloom = true;
            config.post_process.bloom_iterations = 3;
            break;
            
        case QualityPreset::High:
            config.path_tracing.samples_per_pixel = 32;
            config.path_tracing.max_bounces = 8;
            config.denoise.type = DenoiserType::OIDN;
            config.post_process.enable_bloom = true;
            config.post_process.bloom_iterations = 5;
            break;
            
        case QualityPreset::Ultra:
            config.path_tracing.samples_per_pixel = 64;
            config.path_tracing.max_bounces = 12;
            config.denoise.type = DenoiserType::OIDN;
            config.post_process.enable_bloom = true;
            config.post_process.bloom_iterations = 7;
            break;
            
        case QualityPreset::Custom:
            // Keep current settings
            break;
    }
    
    return config;
}

} // namespace Rendering