#pragma once

#include <memory>

class Scene;
namespace MiniGPU { class CameraBase; }

namespace PathTracing {

class PathTracerCore;
class MaterialSystem;
class LightingSystem;
class TemporalAccumulator;
class DenoiserInterface;
class PostProcessStack;

enum class Quality {
    Preview, 
    Interactive, 
    High, 
    Final
};

struct PipelineConfig {
    Quality quality = Quality::Interactive;
    int max_bounces = 8;
    int target_spp = 32;
    bool enable_denoise = true;
    bool enable_bloom = true;
    bool enable_dof = false;
    bool enable_auto_exposure = true;
    
    // V2 additions
    bool enable_temporal_accumulation = true;
    bool use_tile_rendering = true;
    bool use_adaptive_sampling = true;
    bool use_fp16_buffers = true;
    float variance_threshold = 0.01f;
    bool enable_vignette = false;
    bool enable_chromatic_aberration = false;
};

struct RenderStats {
    float frame_time_ms = 0.0f;
    float path_trace_ms = 0.0f;
    float accumulation_ms = 0.0f;
    float denoise_ms = 0.0f;
    float post_process_ms = 0.0f;
    int total_samples = 0;
    int samples_this_frame = 0;
    float convergence = 0.0f;
};

class PathTracingPipeline {
public:
    PathTracingPipeline();
    ~PathTracingPipeline();
    
    void initialize(int width, int height);
    void resize(int width, int height);
    
    void render(const Scene& scene, const MiniGPU::CameraBase& camera);
    
    unsigned int get_output_texture() const;
    
    void set_config(const PipelineConfig& config);
    PipelineConfig& config() { return m_config; }
    const PipelineConfig& config() const { return m_config; }
    
    int get_accumulated_samples() const;
    bool is_converged() const;
    void reset_accumulation();
    
    void set_exposure(float exposure);
    float get_exposure() const;
    void set_aces_tonemap(bool enable);
    bool is_aces_tonemap_enabled() const;
    
    const RenderStats& get_stats() const { return m_stats; }
    float get_render_time_ms() const { return m_stats.frame_time_ms; }
    
private:
    void determine_sampling_strategy();
    void render_path_trace_pass(const Scene& scene, const MiniGPU::CameraBase& camera);
    void render_accumulation_pass(const MiniGPU::CameraBase& camera);
    void render_denoise_pass();
    void render_post_process_pass();
    
    void detect_scene_changes(const Scene& scene, const MiniGPU::CameraBase& camera);
    void update_motion_vectors(const MiniGPU::CameraBase& camera);
    
    std::unique_ptr<PathTracerCore> m_path_tracer;
    std::unique_ptr<MaterialSystem> m_materials;
    std::unique_ptr<LightingSystem> m_lighting;
    std::unique_ptr<TemporalAccumulator> m_accumulator;
    std::unique_ptr<DenoiserInterface> m_denoiser;
    std::unique_ptr<PostProcessStack> m_post_process;
    
    PipelineConfig m_config;
    RenderStats m_stats;
    
    int m_accumulated_samples = 0;
    int m_current_spp = 1;
    
    int m_frame_index = 0;
    bool m_scene_changed = true;
    
    int m_width = 0;
    int m_height = 0;
};

} // namespace PathTracing