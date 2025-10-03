#pragma once

#include <memory>
#include <vector>

class Scene;
namespace MiniGPU { class CameraBase; }

namespace PathTracing {

class PathTracerCore;
class MaterialSystem;
class LightingSystem;
class TemporalAccumulator;
class DenoiserInterface;
class PostProcessStack;
class TileScheduler;
class AdaptiveSampler;

enum class Quality {
    Preview,      // 1 SPP + spatial denoise (instant)
    Interactive,  // 2-4 SPP + temporal (60+ FPS)
    High,         // 8-16 SPP + OIDN (30+ FPS)
    Final         // 32+ SPP + full quality (offline)
};

struct PipelineConfig {
    Quality quality = Quality::Interactive;
    int max_bounces = 8;
    int target_spp = 32;
    
    bool enable_temporal_accumulation = true;
    bool enable_denoise = true;
    bool enable_bloom = true;
    bool enable_dof = false;
    bool enable_auto_exposure = true;
    bool enable_chromatic_aberration = false;
    bool enable_vignette = false;
    
    bool use_fp16_buffers = true;
    bool use_tile_rendering = true;
    bool use_adaptive_sampling = true;
    
    float variance_threshold = 0.01f;
};

struct RenderStats {
    float frame_time_ms = 0.0f;
    float path_trace_ms = 0.0f;
    float accumulation_ms = 0.0f;
    float denoise_ms = 0.0f;
    float post_process_ms = 0.0f;
    
    int samples_this_frame = 0;
    int total_samples = 0;
    float convergence = 0.0f;
    
    int active_tiles = 0;
    float avg_variance = 0.0f;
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
    
private:
    void determine_sampling_strategy();
    void render_path_trace_pass(const Scene& scene, const MiniGPU::CameraBase& camera);
    void render_accumulation_pass(const MiniGPU::CameraBase& camera);
    void render_denoise_pass();
    void render_post_process_pass();
    
    void detect_scene_changes(const Scene& scene, const MiniGPU::CameraBase& camera);
    void update_motion_vectors(const MiniGPU::CameraBase& camera);
    void compute_variance_map();
    void update_adaptive_sampling();
    
    std::unique_ptr<PathTracerCore> m_path_tracer;
    std::unique_ptr<MaterialSystem> m_materials;
    std::unique_ptr<LightingSystem> m_lighting;
    std::unique_ptr<TemporalAccumulator> m_accumulator;
    std::unique_ptr<DenoiserInterface> m_denoiser;
    std::unique_ptr<PostProcessStack> m_post_process;
    std::unique_ptr<TileScheduler> m_tile_scheduler;
    std::unique_ptr<AdaptiveSampler> m_adaptive_sampler;
    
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