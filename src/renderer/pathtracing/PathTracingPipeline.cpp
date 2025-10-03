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
#include <GLFW/glfw3.h>

namespace PathTracing {

PathTracingPipeline::PathTracingPipeline() {
    m_path_tracer = std::make_unique<PathTracerCore>();
    m_materials = std::make_unique<MaterialSystem>();
    m_lighting = std::make_unique<LightingSystem>();
    m_accumulator = std::make_unique<TemporalAccumulator>();
    m_denoiser = create_denoiser(DenoiserType::OIDN);
    m_post_process = std::make_unique<PostProcessStack>();
    
    LOG_INFO("PathTracingPipeline V2 created");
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
    
    LOG_INFO("PathTracingPipeline V2 initialized: {}x{}", width, height);
}

void PathTracingPipeline::resize(int width, int height) {
    if (width == m_width && height == m_height) {
        return;
    }
    
    m_width = width;
    m_height = height;
    
    m_path_tracer->resize(width, height);
    m_accumulator->resize(width, height);
    
    if (m_denoiser) {
        m_denoiser->resize(width, height);
    }
    
    m_post_process->resize(width, height);
    
    reset_accumulation();
}

void PathTracingPipeline::render(const Scene& scene, const MiniGPU::CameraBase& camera) {
    if (m_width <= 0 || m_height <= 0) {
        return;
    }
    
    const float frame_start = static_cast<float>(glfwGetTime());
    
    detect_scene_changes(scene, camera);
    update_motion_vectors(camera);
    determine_sampling_strategy();
    
    const float pt_start = static_cast<float>(glfwGetTime());
    render_path_trace_pass(scene, camera);
    m_stats.path_trace_ms = (static_cast<float>(glfwGetTime()) - pt_start) * 1000.0f;
    
    const float acc_start = static_cast<float>(glfwGetTime());
    render_accumulation_pass(camera);
    m_stats.accumulation_ms = (static_cast<float>(glfwGetTime()) - acc_start) * 1000.0f;
    
    const float denoise_start = static_cast<float>(glfwGetTime());
    render_denoise_pass();
    m_stats.denoise_ms = (static_cast<float>(glfwGetTime()) - denoise_start) * 1000.0f;
    
    const float pp_start = static_cast<float>(glfwGetTime());
    render_post_process_pass();
    m_stats.post_process_ms = (static_cast<float>(glfwGetTime()) - pp_start) * 1000.0f;
    
    ++m_frame_index;
    
    const float frame_end = static_cast<float>(glfwGetTime());
    m_stats.frame_time_ms = (frame_end - frame_start) * 1000.0f;
    
    m_stats.total_samples = m_accumulated_samples;
    m_stats.samples_this_frame = m_current_spp;
    m_stats.convergence = is_converged() ? 1.0f : 
                         static_cast<float>(m_accumulated_samples) / m_config.target_spp;
}

void PathTracingPipeline::determine_sampling_strategy() {
    if (m_scene_changed) {
        m_current_spp = 1;
        return;
    }
    
    switch (m_config.quality) {
        case Quality::Preview:
            m_current_spp = 1;
            break;
            
        case Quality::Interactive:
            if (m_accumulated_samples < 4) {
                m_current_spp = 1;
            } else if (m_accumulated_samples < 16) {
                m_current_spp = 2;
            } else {
                m_current_spp = 1;
            }
            break;
            
        case Quality::High:
            if (m_accumulated_samples < 8) {
                m_current_spp = 2;
            } else if (m_accumulated_samples < 32) {
                m_current_spp = 4;
            } else {
                m_current_spp = 2;
            }
            break;
            
        case Quality::Final:
            if (m_accumulated_samples < 16) {
                m_current_spp = 4;
            } else {
                m_current_spp = 8;
            }
            break;
    }
}

void PathTracingPipeline::render_path_trace_pass(const Scene& scene, 
                                                 const MiniGPU::CameraBase& camera) {
    m_path_tracer->update_scene(scene);
    m_materials->upload_to_shader(m_path_tracer->get_shader());
    m_lighting->upload_to_shader(m_path_tracer->get_shader());
    
    m_path_tracer->trace(scene, camera, m_current_spp, m_config.max_bounces, m_frame_index);
}

void PathTracingPipeline::render_accumulation_pass(const MiniGPU::CameraBase& camera) {
    if (!m_config.enable_temporal_accumulation) {
        return;
    }
    
    const unsigned int radiance_texture = m_path_tracer->get_radiance_texture();
    
    m_accumulator->accumulate(radiance_texture, camera);
    m_accumulator->increment_samples(m_current_spp);
    
    m_accumulated_samples = m_accumulator->get_sample_count();
}

void PathTracingPipeline::render_denoise_pass() {
    if (!m_config.enable_denoise || !m_denoiser) {
        return;
    }
    
    const bool should_denoise = (m_accumulated_samples >= 2 && m_accumulated_samples < 64) ||
                               (m_config.quality == Quality::Preview);
    
    if (!should_denoise) {
        return;
    }
    
    const unsigned int input_texture = m_accumulator->get_accumulated_texture();
    const unsigned int denoised_texture = m_accumulator->get_denoised_texture();
    
    const int denoise_iterations = (m_config.quality == Quality::Preview) ? 1 : 3;
    
    m_denoiser->denoise(input_texture, denoised_texture, denoise_iterations);
}

void PathTracingPipeline::render_post_process_pass() {
    const bool use_denoised = m_config.enable_denoise && 
                             m_accumulated_samples >= 2 &&
                             m_accumulated_samples < 64;
    
    const unsigned int input_hdr = use_denoised
        ? m_accumulator->get_denoised_texture()
        : m_accumulator->get_accumulated_texture();
    
    const unsigned int output_ldr = m_accumulator->get_ldr_output_texture();
    
    m_post_process->config().enable_bloom = m_config.enable_bloom;
    m_post_process->config().enable_dof = m_config.enable_dof;
    m_post_process->config().enable_auto_exposure = m_config.enable_auto_exposure;
    m_post_process->config().enable_vignette = m_config.enable_vignette;
    m_post_process->config().enable_chromatic_aberration = m_config.enable_chromatic_aberration;
    
    m_post_process->apply(input_hdr, output_ldr);
}

void PathTracingPipeline::detect_scene_changes(const Scene& scene, 
                                               const MiniGPU::CameraBase& camera) {
    const bool camera_changed = camera.has_changed();
    const bool scene_changed = scene.hasChanged();
    
    if (camera_changed || scene_changed) {
        reset_accumulation();
        m_scene_changed = true;
    } else {
        m_scene_changed = false;
    }
}

void PathTracingPipeline::update_motion_vectors(const MiniGPU::CameraBase& camera) {
    if (!m_config.enable_temporal_accumulation) {
        return;
    }
    
    m_accumulator->update_motion_vectors(camera);
}

unsigned int PathTracingPipeline::get_output_texture() const {
    return m_accumulator->get_ldr_output_texture();
}

void PathTracingPipeline::set_config(const PipelineConfig& config) {
    const bool quality_changed = (config.quality != m_config.quality);
    const bool bounces_changed = (config.max_bounces != m_config.max_bounces);
    
    m_config = config;
    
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
    m_frame_index = 0;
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