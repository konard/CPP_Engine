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
    Preview,      // 1 SPP + spatial denoise (instant preview)
    Interactive,  // 2-4 SPP + temporal accumulation (editor work)
    Final         // 8+ SPP + OIDN (final render)
};

struct PipelineConfig {
    Quality quality = Quality::Interactive;
    int max_bounces = 8;
    int target_spp = 32;
    bool enable_denoise = true;
    bool enable_bloom = true;
    bool enable_dof = false;
    bool enable_auto_exposure = true;
};

class PathTracingPipeline {
public:
    PathTracingPipeline();
    ~PathTracingPipeline();
    
    void initialize(int width, int height);
    void resize(int width, int height);
    
    void render(const Scene& scene, const MiniGPU::CameraBase& camera);
    
    // Output texture (LDR, ready for ImGui display)
    unsigned int get_output_texture() const;
    
    // Configuration
    void set_config(const PipelineConfig& config);
    PipelineConfig& config() { return m_config; }
    const PipelineConfig& config() const { return m_config; }
    
    // Progressive state
    int get_accumulated_samples() const;
    bool is_converged() const;
    void reset_accumulation();
    
    // Post-process settings
    void set_exposure(float exposure);
    float get_exposure() const;
    void set_aces_tonemap(bool enable);
    bool is_aces_tonemap_enabled() const;
    
    // Stats
    float get_render_time_ms() const { return m_render_time_ms; }
    
private:
    void determine_current_spp();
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
    
    // Progressive refinement
    int m_accumulated_samples = 0;
    int m_current_spp = 1;
    
    // Frame tracking
    int m_frame_index = 0;
    bool m_scene_changed = true;
    
    // Timing
    float m_render_time_ms = 0.0f;
    
    // Viewport
    int m_width = 0;
    int m_height = 0;
};

} // namespace PathTracing