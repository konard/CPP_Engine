#include "PathTracingPipeline.h"
#include "PathTracerCore.h"
#include "MaterialSystem.h"
#include "LightingSystem.h"
#include "renderer/accumulation/TemporalAccumulator.h"
#include "renderer/denoising/DenoiserInterface.h"
#include "renderer/denoising/OIDNDenoiser.h"
#include "renderer/postprocessing/PostProcessStack.h"
#include "scene/Scene.h"
#include "scene/CameraBase.h"
#include "core/Logger.h"
#include "core/Time.h"
#include <glad/glad.h>

namespace PathTracing {

PathTracingPipeline::PathTracingPipeline() {
    m_path_tracer = std::make_unique<PathTracerCore>();
    m_materials = std::make_unique<MaterialSystem>();
    m_lighting = std::make_unique<LightingSystem>();
    m_accumulator = std::make_unique<TemporalAccumulator>();
    m_denoiser = create_denoiser(DenoiserType::OIDN);
    m_post_process = std::make_unique<PostProcessStack>();
    
    LOG_INFO("PathTracingPipeline created");
}

PathTracingPipeline::~PathTracingPipeline() = default;

void PathTracingPipeline::initialize(int width, int height) {
    m_width = width;
    m_height = height;
    
    m_path_tracer->initialize(width, height);
    m_accumulator->initialize(width, height);
    m_denoiser->initialize(width, height);
    m_post_process->initialize(width, height);
    
    LOG_INFO("PathTracingPipeline initialized: {}x{}", width, height);
}

void PathTracingPipeline::resize(int width, int height) {
    if (width == m_width && height == m_height) return;
    
    m_width = width;
    m_height = height;
    
    m_path_tracer->resize(width, height);
    m_accumulator->resize(width, height);
    m_denoiser->resize(width, height);
    m_post_process->resize(width, height);
    
    reset_accumulation();
    
    LOG_INFO("PathTracingPipeline resized: {}x{}", width, height);
}

void PathTracingPipeline::render(const Scene& scene, const MiniGPU::CameraBase& camera) {
    float start_time = static_cast<float>(glfwGetTime());
    
    // Detect scene changes (camera movement, object edits, etc.)
    detect_scene_changes(scene, camera);
    
    // Update motion vectors for temporal reprojection
    update_motion_vectors(camera);
    
    // Progressive refinement: start with low SPP, increase over time
    if (m_accumulated_samples == 0) {
        m_current_spp = (m_config.quality == Quality::Preview) ? 1 : 
                       (m_config.quality == Quality::Interactive) ? 2 : 4;
    } else if (m_accumulated_samples < 16) {
        m_current_spp = 2;
    } else if (m_accumulated_samples < 64) {
        m_current_spp = 4;
    } else {
        m_current_spp = m_config.target_spp;
    }
    
    // Step 1: Path tracing
    render_path_trace_pass(scene, camera);
    
    // Step 2: Temporal accumulation
    m_accumulator->accumulate(
        m_path_tracer->get_radiance_texture(),
        camera
    );
    m_accumulator->increment_samples(m_current_spp);
    m_accumulated_samples = m_accumulator->get_sample_count();
    
    // Step 3: Denoising (if enabled)
    unsigned int denoised_texture = m_accumulator->get_accumulated_texture();
    
    if (m_config.enable_denoise && m_accumulated_samples < 64) {
        // Create temporary denoised buffer
        // TODO: implement denoising step
        render_denoise_pass();
    }
    
    // Step 4: Post-processing (bloom, tonemap, etc.)
    render_post_process_pass();
    
    m_frame_index++;
    
    float end_time = static_cast<float>(glfwGetTime());
    m_render_time_ms = (end_time - start_time) * 1000.0f;
}

void PathTracingPipeline::render_path_trace_pass(const Scene& scene, 
                                                 const MiniGPU::CameraBase& camera) {
    m_path_tracer->trace(scene, camera, m_current_spp, m_config.max_bounces, m_frame_index);
}

void PathTracingPipeline::render_denoise_pass() {
    if (!m_denoiser || !m_config.enable_denoise) return;
    
    // For now, denoise accumulated buffer in-place
    // TODO: create separate denoised buffer
}

void PathTracingPipeline::render_post_process_pass() {
    // Apply bloom, tonemap, etc.
    unsigned int input_hdr = m_accumulator->get_accumulated_texture();
    
    // Post-processing stack handles all passes
    // Output goes to final display texture (managed externally)
}

void PathTracingPipeline::detect_scene_changes(const Scene& scene, 
                                               const MiniGPU::CameraBase& camera) {
    bool camera_changed = camera.has_changed();
    bool scene_changed_flag = scene.hasChanged();
    
    if (camera_changed || scene_changed_flag) {
        reset_accumulation();
        m_scene_changed = true;
    } else {
        m_scene_changed = false;
    }
}

void PathTracingPipeline::update_motion_vectors(const MiniGPU::CameraBase& camera) {
    m_accumulator->update_motion_vectors(camera);
}

unsigned int PathTracingPipeline::get_output_texture() const {
    // Return final LDR texture after all post-processing
    return m_accumulator->get_accumulated_texture();
}

void PathTracingPipeline::set_config(const PipelineConfig& config) {
    bool quality_changed = (config.quality != m_config.quality);
    bool bounces_changed = (config.max_bounces != m_config.max_bounces);
    
    m_config = config;
    
    m_post_process->set_bloom_enabled(config.enable_bloom);
    m_post_process->set_dof_enabled(config.enable_dof);
    m_post_process->set_auto_exposure_enabled(config.enable_auto_exposure);
    
    if (quality_changed || bounces_changed) {
        reset_accumulation();
    }
}

int PathTracingPipeline::get_accumulated_samples() const {
    return m_accumulated_samples;
}

bool PathTracingPipeline::is_converged() const {
    return m_accumulated_samples >= m_config.target_spp;
}

void PathTracingPipeline::reset_accumulation() {
    m_accumulator->reset();
    m_accumulated_samples = 0;
    m_current_spp = 1;
    LOG_DEBUG("Accumulation reset");
}

} // namespace PathTracing