#pragma once

#include <memory>

namespace MiniGPU {
    class CameraBase;
}

namespace PathTracing {

class Scene;
class PathTracerCore;
class MaterialSystem;
class LightingSystem;
class TemporalAccumulator;
class DenoiserInterface;
class PostProcessStack;
class AdaptiveSampling;
class AutoExposure;

class PathTracingPipeline {
public:
    PathTracingPipeline();
    ~PathTracingPipeline();
    
    void initialize(int width, int height);
    void resize(int width, int height);
    void render(const Scene& scene, const MiniGPU::CameraBase& camera);
    
    unsigned int get_output_texture() const { return m_final_output; }
    
    // Rendering settings
    void set_samples_per_frame(int samples) { m_samples_per_frame = samples; }
    void set_max_bounces(int bounces) { m_max_bounces = bounces; }
    void set_use_fp16(bool enable) { m_use_fp16 = enable; }
    
    // Accumulation
    void reset_accumulation();
    int get_accumulated_frames() const { return m_accumulated_frames; }
    
    // Denoising
    void set_denoise_enabled(bool enable) { m_denoise_enabled = enable; }
    bool is_denoise_enabled() const { return m_denoise_enabled; }
    
    // Adaptive sampling
    void set_adaptive_sampling(bool enable) { m_adaptive_sampling = enable; }
    bool is_adaptive_sampling() const { return m_adaptive_sampling; }
    
    // Auto exposure
    void set_auto_exposure(bool enable) { m_auto_exposure = enable; }
    bool is_auto_exposure() const { return m_auto_exposure; }
    float get_computed_exposure() const;
    
    // Post-processing
    void set_bloom_enabled(bool enable);
    void set_dof_enabled(bool enable);
    void set_chromatic_aberration(bool enable);
    void set_vignette_enabled(bool enable);
    
    void set_exposure(float exposure);
    void set_focus_distance(float distance);
    void set_aperture(float aperture);
    
    // Performance
    float get_render_time() const { return m_render_time; }
    float get_denoise_time() const { return m_denoise_time; }
    
    bool has_oidn() const;

private:
    void create_render_targets();
    void detect_scene_changes(const Scene& scene, const MiniGPU::CameraBase& camera);
    void update_motion_vectors(const MiniGPU::CameraBase& camera);
    void determine_sampling_strategy();
    void render_path_traced_frame(const Scene& scene, const MiniGPU::CameraBase& camera);
    void apply_temporal_accumulation();
    void apply_denoising();
    void apply_post_processing();

private:
    int m_width = 0;
    int m_height = 0;
    
    // Core components
    std::unique_ptr<PathTracerCore> m_path_tracer;
    std::unique_ptr<MaterialSystem> m_materials;
    std::unique_ptr<LightingSystem> m_lighting;
    std::unique_ptr<TemporalAccumulator> m_accumulator;
    std::unique_ptr<DenoiserInterface> m_denoiser;
    std::unique_ptr<PostProcessStack> m_post_process;
    std::unique_ptr<AdaptiveSampling> m_adaptive;
    std::unique_ptr<AutoExposure> m_auto_exp;
    
    // Render targets
    unsigned int m_raw_output = 0;
    unsigned int m_accumulated_output = 0;
    unsigned int m_denoised_output = 0;
    unsigned int m_final_output = 0;
    
    unsigned int m_motion_vectors = 0;
    unsigned int m_depth_buffer = 0;
    
    // Settings
    int m_samples_per_frame = 1;
    int m_max_bounces = 8;
    int m_accumulated_frames = 0;
    
    bool m_use_fp16 = true;
    bool m_denoise_enabled = true;
    bool m_adaptive_sampling = true;
    bool m_auto_exposure = false;
    
    // Performance tracking
    float m_render_time = 0.0f;
    float m_denoise_time = 0.0f;
    
    // Previous frame data
    struct {
        float view_matrix[16];
        float proj_matrix[16];
        int object_count;
        uint64_t scene_hash;
    } m_previous_frame;
};

} // namespace PathTracing