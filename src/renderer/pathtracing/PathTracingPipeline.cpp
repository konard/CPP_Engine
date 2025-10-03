#include "renderer/pathtracing/PathTracingPipeline.h"
#include "renderer/pathtracing/PathTracerCore.h"
#include "renderer/pathtracing/MaterialSystem.h"
#include "renderer/pathtracing/LightingSystem.h"
#include "renderer/accumulation/TemporalAccumulator.h"
#include "renderer/denoising/DenoiserInterface.h"
#include "renderer/postprocessing/PostProcessStack.h"
#include "debug/MemoryDebugger.h"
#include "debug/RenderDebugger.h"
#include "scene/Scene.h"
#include "scene/CameraBase.h"
#include "core/Logger.h"
#include "core/Time.h"
#include <glad/glad.h>
#include <GLFW/glfw3.h>

namespace PathTracing {

PathTracingPipeline::PathTracingPipeline() {
    MEM_DEBUG_INIT("PathTracingPipeline");
    
    MEM_DEBUG_CALL("PathTracerCore::create", "Creating path tracer core");
    m_path_tracer = std::make_unique<PathTracerCore>();
    MEM_DEBUG_PARAM("address", std::to_string(reinterpret_cast<uintptr_t>(m_path_tracer.get())));
    MEM_DEBUG_RETURN();
    
    MEM_DEBUG_CALL("MaterialSystem::create", "Creating material system");
    m_materials = std::make_unique<MaterialSystem>();
    MEM_DEBUG_RETURN();
    
    MEM_DEBUG_CALL("LightingSystem::create", "Creating lighting system");
    m_lighting = std::make_unique<LightingSystem>();
    MEM_DEBUG_RETURN();
    
    MEM_DEBUG_CALL("TemporalAccumulator::create", "Creating temporal accumulator");
    m_accumulator = std::make_unique<TemporalAccumulator>();
    MEM_DEBUG_RETURN();
    
    MEM_DEBUG_CALL("create_denoiser", "Creating denoiser (OIDN)");
    m_denoiser = create_denoiser(DenoiserType::OIDN);
    MEM_DEBUG_RETURN();
    
    MEM_DEBUG_CALL("PostProcessStack::create", "Creating post-process stack");
    m_post_process = std::make_unique<PostProcessStack>();
    MEM_DEBUG_RETURN();
    
    LOG_INFO("PathTracingPipeline created");
    
    MEM_DEBUG_RETURN();
}

PathTracingPipeline::~PathTracingPipeline() {
    MEM_DEBUG_SHUTDOWN("PathTracingPipeline");
}

void PathTracingPipeline::initialize(int width, int height) {
    MEM_DEBUG_FUNCTION();
    MEM_DEBUG_PARAM("width", std::to_string(width));
    MEM_DEBUG_PARAM("height", std::to_string(height));
    
    m_width = width;
    m_height = height;
    
    MEM_DEBUG_CALL("PathTracerCore::initialize", "Initializing path tracer");
    m_path_tracer->initialize(width, height);
    MEM_DEBUG_RETURN();
    
    MEM_DEBUG_CALL("TemporalAccumulator::initialize", "Initializing accumulator");
    m_accumulator->initialize(width, height);
    MEM_DEBUG_RETURN();
    
    if (m_denoiser) {
        MEM_DEBUG_CALL("Denoiser::initialize", "Initializing denoiser");
        m_denoiser->initialize(width, height);
        MEM_DEBUG_RETURN();
    }
    
    MEM_DEBUG_CALL("PostProcessStack::initialize", "Initializing post-processing");
    m_post_process->initialize(width, height);
    MEM_DEBUG_RETURN();
    
    LOG_INFO("PathTracingPipeline initialized: {}x{}", width, height);
    
    MEM_DEBUG_RETURN();
}

void PathTracingPipeline::resize(int width, int height) {
    if (width == m_width && height == m_height) return;
    
    LOG_INFO("PathTracingPipeline resizing from {}x{} to {}x{}", 
             m_width, m_height, width, height);
    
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
    MEM_DEBUG_FUNCTION();
    
    if (m_width <= 0 || m_height <= 0) {
        LOG_ERROR("Invalid viewport dimensions: {}x{}", m_width, m_height);
        MEM_DEBUG_RETURN();
        return;
    }
    
    float start_time = static_cast<float>(glfwGetTime());
    
    MEM_DEBUG_CALL("detect_scene_changes", "Detecting scene/camera changes");
    detect_scene_changes(scene, camera);
    MEM_DEBUG_RETURN();
    
    MEM_DEBUG_CALL("update_motion_vectors", "Updating motion vectors");
    update_motion_vectors(camera);
    MEM_DEBUG_RETURN();
    
    MEM_DEBUG_CALL("determine_current_spp", "Determining SPP for this frame");
    determine_current_spp();
    MEM_DEBUG_PARAM("spp", std::to_string(m_current_spp));
    MEM_DEBUG_RETURN();
    
    MEM_DEBUG_CALL("render_path_trace_pass", "Path tracing pass");
    render_path_trace_pass(scene, camera);
    MEM_DEBUG_RETURN();

    #ifdef _DEBUG
    debug::RenderDebugger::check_texture(
        m_path_tracer->get_radiance_texture(), 
        "PathTracer_Radiance"
    );
    #endif
    
    MEM_DEBUG_CALL("render_accumulation_pass", "Temporal accumulation");
    render_accumulation_pass(camera);
    MEM_DEBUG_RETURN();

     #ifdef _DEBUG
    debug::RenderDebugger::check_texture(
        m_accumulator->get_accumulated_texture(),
        "Accumulator_Accumulated"
    );
    debug::RenderDebugger::check_texture(
        m_accumulator->get_ldr_output_texture(),
        "Accumulator_LDR"
    );
    #endif
    
    MEM_DEBUG_CALL("render_denoise_pass", "Denoising pass");
    render_denoise_pass();
    MEM_DEBUG_RETURN();
    
    MEM_DEBUG_CALL("render_post_process_pass", "Post-processing pass");
    render_post_process_pass();
    MEM_DEBUG_RETURN();

    #ifdef _DEBUG
    unsigned int output = get_output_texture();
    debug::RenderDebugger::check_texture(output, "Final_Output");
    #endif
    
    m_frame_index++;
    
    float end_time = static_cast<float>(glfwGetTime());
    m_render_time_ms = (end_time - start_time) * 1000.0f;
    
    MEM_DEBUG_RETURN_VALUE(std::to_string(m_render_time_ms) + "ms");
}

void PathTracingPipeline::determine_current_spp() {
    if (m_accumulated_samples == 0) {
        m_current_spp = 1;
    } else if (m_accumulated_samples < 4) {
        m_current_spp = 1;  // Build up samples quickly
    } else if (m_accumulated_samples < 16) {
        m_current_spp = 2;  // Medium quality
    } else if (m_accumulated_samples < 64) {
        m_current_spp = 4;  // High quality
    } else {
        // Converged
        m_current_spp = (m_config.quality == Quality::Final) ? 8 : 4;
    }
}

void PathTracingPipeline::render_path_trace_pass(const Scene& scene, 
                                                 const MiniGPU::CameraBase& camera) {
    MEM_DEBUG_FUNCTION();
    
    MEM_DEBUG_CALL("PathTracerCore::update_scene", "Uploading scene data to GPU");
    m_path_tracer->update_scene(scene);
    MEM_DEBUG_PARAM("object_count", std::to_string(scene.getObjects().size()));
    MEM_DEBUG_RETURN();
    
    MEM_DEBUG_CALL("MaterialSystem::upload_to_shader", "Uploading material data");
    m_materials->upload_to_shader(m_path_tracer->get_shader());
    MEM_DEBUG_RETURN();
    
    MEM_DEBUG_CALL("LightingSystem::upload_to_shader", "Uploading lighting data");
    m_lighting->upload_to_shader(m_path_tracer->get_shader());
    MEM_DEBUG_RETURN();
    
    MEM_DEBUG_CALL("PathTracerCore::trace", "Ray tracing execution");
    MEM_DEBUG_PARAM("spp", std::to_string(m_current_spp));
    MEM_DEBUG_PARAM("max_bounces", std::to_string(m_config.max_bounces));
    MEM_DEBUG_PARAM("frame_index", std::to_string(m_frame_index));
    m_path_tracer->trace(scene, camera, m_current_spp, m_config.max_bounces, m_frame_index);
    MEM_DEBUG_RETURN();

    #ifdef _DEBUG
    unsigned int radiance_tex = m_path_tracer->get_radiance_texture();
    LOG_DEBUG("[PIPELINE] After PathTrace: radiance texture = {}", radiance_tex);
    debug::RenderDebugger::check_texture(radiance_tex, "PathTrace_Output");
    #endif
    
    MEM_DEBUG_RETURN();
}

void PathTracingPipeline::render_accumulation_pass(const MiniGPU::CameraBase& camera) {
    MEM_DEBUG_FUNCTION();
    
    unsigned int radiance_texture = m_path_tracer->get_radiance_texture();
    MEM_DEBUG_PARAM("radiance_texture_id", std::to_string(radiance_texture));
    
    MEM_DEBUG_CALL("TemporalAccumulator::accumulate", "Accumulating samples");
    m_accumulator->accumulate(radiance_texture, camera);
    MEM_DEBUG_RETURN();
    
    MEM_DEBUG_CALL("TemporalAccumulator::increment_samples", "Incrementing sample count");
    m_accumulator->increment_samples(m_current_spp);
    MEM_DEBUG_RETURN();
    
    m_accumulated_samples = m_accumulator->get_sample_count();
    MEM_DEBUG_PARAM("total_accumulated", std::to_string(m_accumulated_samples));

    #ifdef _DEBUG
    unsigned int accumulated_tex = m_accumulator->get_accumulated_texture();
    unsigned int ldr_tex = m_accumulator->get_ldr_output_texture();
    LOG_DEBUG("[PIPELINE] After Accumulation: accumulated={}, ldr={}", accumulated_tex, ldr_tex);
    debug::RenderDebugger::check_texture(accumulated_tex, "Accumulation_HDR");
    debug::RenderDebugger::check_texture(ldr_tex, "Accumulation_LDR");
    #endif
    
    MEM_DEBUG_RETURN();
}

void PathTracingPipeline::render_denoise_pass() {
    MEM_DEBUG_FUNCTION();
    
    if (!m_config.enable_denoise || !m_denoiser) {
        MEM_DEBUG_RETURN_VALUE("skipped (disabled)");
        return;
    }
    
    if (m_accumulated_samples < 4) {
        MEM_DEBUG_RETURN_VALUE("skipped (too few samples)");
        return;
    }
    
    if (m_accumulated_samples >= 64) {
        MEM_DEBUG_RETURN_VALUE("skipped (converged)");
        return;
    }
    
    unsigned int input_texture = m_accumulator->get_accumulated_texture();
    unsigned int denoised_texture = m_accumulator->get_denoised_texture();
    
    MEM_DEBUG_CALL("Denoiser::denoise", "Applying denoiser");
    MEM_DEBUG_PARAM("input_texture_id", std::to_string(input_texture));
    MEM_DEBUG_PARAM("output_texture_id", std::to_string(denoised_texture));
    MEM_DEBUG_PARAM("sample_count", std::to_string(m_accumulated_samples));
    m_denoiser->denoise(input_texture, denoised_texture, m_accumulated_samples);
    MEM_DEBUG_RETURN();
    
    MEM_DEBUG_RETURN_VALUE("denoised");
}

void PathTracingPipeline::render_post_process_pass() {
    MEM_DEBUG_FUNCTION();
    
    // ✅ ФИКС: Используем denoised только если denoiser РЕАЛЬНО применялся
    bool actually_denoised = m_config.enable_denoise && 
                             m_accumulated_samples >= 4 &&  // denoiser требует минимум 4 samples
                             m_accumulated_samples < 64;
    
    unsigned int input_hdr = actually_denoised
                            ? m_accumulator->get_denoised_texture()
                            : m_accumulator->get_accumulated_texture();
    
    unsigned int output_ldr = m_accumulator->get_ldr_output_texture();
    
    MEM_DEBUG_PARAM("input_hdr_id", std::to_string(input_hdr));
    MEM_DEBUG_PARAM("output_ldr_id", std::to_string(output_ldr));
    MEM_DEBUG_PARAM("using_denoised", actually_denoised ? "yes" : "no");
    
    #ifdef _DEBUG
    LOG_DEBUG("[PIPELINE] Before PostProcess: input_hdr={}, output_ldr={}, denoised={}", 
              input_hdr, output_ldr, actually_denoised);
    debug::RenderDebugger::check_texture(input_hdr, "PostProcess_Input");
    debug::RenderDebugger::check_texture(output_ldr, "PostProcess_Output_Before");
    #endif
    
    MEM_DEBUG_CALL("PostProcessStack::apply", "Applying post-processing");
    m_post_process->apply(input_hdr, output_ldr);
    MEM_DEBUG_RETURN();
    
    #ifdef _DEBUG
    LOG_DEBUG("[PIPELINE] After PostProcess: output_ldr={}", output_ldr);
    debug::RenderDebugger::check_texture(output_ldr, "PostProcess_Output_After");
    #endif
    
    MEM_DEBUG_RETURN();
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
    #ifdef _DEBUG
    bool bypass_pipeline = false;  // УСТАНОВИТЕ false когда найдем проблему
    
    if (bypass_pipeline) {
        LOG_DEBUG("[PIPELINE] 🔧 BYPASS MODE: Showing PathTracer output directly");
        return m_path_tracer->get_radiance_texture();
    }
    #endif
    
    // Обычный режим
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