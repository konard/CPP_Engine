#include "renderer/pathtracing/PathTracingPipeline.h"
#include "renderer/pathtracing/PathTracerCore.h"
#include "renderer/pathtracing/MaterialSystem.h"
#include "renderer/pathtracing/LightingSystem.h"
#include "renderer/accumulation/TemporalAccumulator.h"
#include "renderer/denoising/DenoiserInterface.h"
#include "renderer/postprocessing/PostProcessStack.h"
#include "scene/Scene.h"
#include "scene/CameraBase.h"
#include "core/Logger.h"
#include "core/Time.h"
#include <glad/glad.h>
#include <GLFW/glfw3.h>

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
    
    if (m_denoiser) {
        m_denoiser->initialize(width, height);
    }
    
    m_post_process->initialize(width, height);
    
    LOG_INFO("PathTracingPipeline initialized: {}x{}", width, height);
}

void PathTracingPipeline::resize(int width, int height) {
    if (width == m_width && height == m_height) return;
    
    m_width = width;
    m_height = height;
    
    m_path_tracer->resize(width, height);
    m_accumulator->resize(width, height);
    
    if (m_denoiser) {
        m_denoiser->resize(width, height);
    }
    
    m_post_process->resize(width, height);
    
    reset_accumulation();
    
    LOG_INFO("PathTracingPipeline resized: {}x{}", width, height);
}

void PathTracingPipeline::render(const Scene& scene, const MiniGPU::CameraBase& camera) {
    float start_time = static_cast<float>(glfwGetTime());
    
    // Detect scene changes
    detect_scene_changes(scene, camera);
    
    // Update motion vectors for temporal reprojection
    update_motion_vectors(camera);
    
    // Progressive refinement: start with low SPP, increase over time
    determine_current_spp();
    
    // Step 1: Path tracing (raw HDR output with noise)
    render_path_trace_pass(scene, camera);
    
    // Step 2: Temporal accumulation (motion reprojection + blend with history)
    render_accumulation_pass(camera);
    
    // Step 3: Denoising (optional, for low-sample previews)
    render_denoise_pass();
    
    // Step 4: Post-processing (bloom, tonemap, DOF, auto-exposure)
    render_post_process_pass();
    
    m_frame_index++;
    
    float end_time = static_cast<float>(glfwGetTime());
    m_render_time_ms = (end_time - start_time) * 1000.0f;
}

void PathTracingPipeline::determine_current_spp() {
    // Progressive refinement strategy
    if (m_accumulated_samples == 0) {
        // First frame after reset: quick preview
        m_current_spp = (m_config.quality == Quality::Preview) ? 1 : 
                       (m_config.quality == Quality::Interactive) ? 2 : 4;
    } else if (m_accumulated_samples < 8) {
        m_current_spp = 1;
    } else if (m_accumulated_samples < 16) {
        m_current_spp = 2;
    } else if (m_accumulated_samples < 64) {
        m_current_spp = 4;
    } else {
        // Final quality
        m_current_spp = (m_config.quality == Quality::Final) ? 8 : 4;
    }
}

void PathTracingPipeline::render_path_trace_pass(const Scene& scene, 
                                                 const MiniGPU::CameraBase& camera) {
    // Update scene geometry
    m_path_tracer->update_scene(scene);
    
    // Update materials
    m_materials->upload_to_shader(m_path_tracer->get_shader());
    
    // Update lighting
    m_lighting->upload_to_shader(m_path_tracer->get_shader());
    
    // Trace rays (outputs HDR radiance texture)
    m_path_tracer->trace(scene, camera, m_current_spp, m_config.max_bounces, m_frame_index);
}

void PathTracingPipeline::render_accumulation_pass(const MiniGPU::CameraBase& camera) {
    unsigned int radiance_texture = m_path_tracer->get_radiance_texture();
    
    m_accumulator->accumulate(radiance_texture, camera);
    m_accumulator->increment_samples(m_current_spp);
    m_accumulated_samples = m_accumulator->get_sample_count();
}

void PathTracingPipeline::render_denoise_pass() {
    if (!m_config.enable_denoise || !m_denoiser) return;
    
    // Only denoise if we haven't converged yet (< 64 samples)
    if (m_accumulated_samples >= 64) return;
    
    unsigned int input_texture = m_accumulator->get_accumulated_texture();
    unsigned int denoised_texture = m_accumulator->get_denoised_texture();
    
    m_denoiser->denoise(input_texture, denoised_texture, m_accumulated_samples);
}

void PathTracingPipeline::render_post_process_pass() {
    // Choose input: denoised or raw accumulated
    unsigned int input_hdr = (m_config.enable_denoise && m_accumulated_samples < 64)
                            ? m_accumulator->get_denoised_texture()
                            : m_accumulator->get_accumulated_texture();
    
    unsigned int output_ldr = m_accumulator->get_ldr_output_texture();
    
    m_post_process->apply(input_hdr, output_ldr);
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
    return m_accumulator->get_ldr_output_texture();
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

void PathTracingPipeline::set_exposure(float exposure) {
    m_post_process->set_exposure(exposure);
}

float PathTracingPipeline::get_exposure() const {
    return m_post_process->get_exposure();
}

void PathTracingPipeline::set_aces_tonemap(bool enable) {
    m_post_process->set_aces_tonemap(enable);
}

bool PathTracingPipeline::is_aces_tonemap_enabled() const {
    return m_post_process->is_aces_tonemap_enabled();
}

} // namespace PathTracing