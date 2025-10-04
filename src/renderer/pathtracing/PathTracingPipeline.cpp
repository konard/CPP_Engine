#include "renderer/pathtracing/PathTracingPipeline.h"
#include "renderer/pathtracing/PathTracerCore.h"
#include "renderer/pathtracing/MaterialSystem.h"
#include "renderer/pathtracing/LightingSystem.h"
#include "renderer/pathtracing/AdaptiveSampling.h"
#include "renderer/accumulation/TemporalAccumulator.h"
#include "renderer/denoising/DenoiserInterface.h"
#include "renderer/postprocessing/PostProcessStack.h"
#include "renderer/postprocessing/AutoExposure.h"
#include "scene/Scene.h"
#include "scene/CameraBase.h"
#include "core/Logger.h"
#include <GLFW/glfw3.h>
#include <cstring>

namespace PathTracing {

PathTracingPipeline::PathTracingPipeline() {
    m_path_tracer = std::make_unique<PathTracerCore>();
    m_materials = std::make_unique<MaterialSystem>();
    m_lighting = std::make_unique<LightingSystem>();
    m_accumulator = std::make_unique<TemporalAccumulator>();
    m_denoiser = create_denoiser(DenoiserType::OIDN);
    m_post_process = std::make_unique<PostProcessStack>();
    m_adaptive = std::make_unique<AdaptiveSampling>();
    m_auto_exp = std::make_unique<AutoExposure>();
    
    std::memset(&m_previous_frame, 0, sizeof(m_previous_frame));
    
    LOG_INFO("PathTracingPipeline V2 created");
}

PathTracingPipeline::~PathTracingPipeline() {
    if (m_raw_output) glDeleteTextures(1, &m_raw_output);
    if (m_accumulated_output) glDeleteTextures(1, &m_accumulated_output);
    if (m_denoised_output) glDeleteTextures(1, &m_denoised_output);
    if (m_final_output) glDeleteTextures(1, &m_final_output);
    if (m_motion_vectors) glDeleteTextures(1, &m_motion_vectors);
    if (m_depth_buffer) glDeleteTextures(1, &m_depth_buffer);
}

void PathTracingPipeline::initialize(int width, int height) {
    m_width = width;
    m_height = height;
    
    create_render_targets();
    
    m_path_tracer->initialize(width, height);
    m_accumulator->initialize(width, height);
    
    if (m_denoiser) {
        m_denoiser->initialize(width, height);
    }
    
    m_post_process->initialize(width, height);
    
    if (m_adaptive_sampling) {
        m_adaptive->initialize(width, height);
    }
    
    if (m_auto_exposure) {
        m_auto_exp->initialize(width, height);
    }
    
    LOG_INFO("PathTracingPipeline V2 initialized: {}x{}", width, height);
}

void PathTracingPipeline::create_render_targets() {
    const GLenum format = m_use_fp16 ? GL_RGB16F : GL_RGB32F;
    const GLenum type = m_use_fp16 ? GL_HALF_FLOAT : GL_FLOAT;
    
    // Raw path tracing output
    glGenTextures(1, &m_raw_output);
    glBindTexture(GL_TEXTURE_2D, m_raw_output);
    glTexImage2D(GL_TEXTURE_2D, 0, format, m_width, m_height, 0, GL_RGB, type, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    
    // Accumulated output
    glGenTextures(1, &m_accumulated_output);
    glBindTexture(GL_TEXTURE_2D, m_accumulated_output);
    glTexImage2D(GL_TEXTURE_2D, 0, format, m_width, m_height, 0, GL_RGB, type, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    
    // Denoised output
    glGenTextures(1, &m_denoised_output);
    glBindTexture(GL_TEXTURE_2D, m_denoised_output);
    glTexImage2D(GL_TEXTURE_2D, 0, format, m_width, m_height, 0, GL_RGB, type, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    
    // Final LDR output
    glGenTextures(1, &m_final_output);
    glBindTexture(GL_TEXTURE_2D, m_final_output);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, m_width, m_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    
    // Motion vectors
    glGenTextures(1, &m_motion_vectors);
    glBindTexture(GL_TEXTURE_2D, m_motion_vectors);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RG16F, m_width, m_height, 0, GL_RG, GL_HALF_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    
    // Depth buffer
    glGenTextures(1, &m_depth_buffer);
    glBindTexture(GL_TEXTURE_2D, m_depth_buffer);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32F, m_width, m_height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    
    glBindTexture(GL_TEXTURE_2D, 0);
}

void PathTracingPipeline::resize(int width, int height) {
    if (width == m_width && height == m_height) {
        return;
    }
    
    m_width = width;
    m_height = height;
    
    // Delete old render targets
    if (m_raw_output) glDeleteTextures(1, &m_raw_output);
    if (m_accumulated_output) glDeleteTextures(1, &m_accumulated_output);
    if (m_denoised_output) glDeleteTextures(1, &m_denoised_output);
    if (m_final_output) glDeleteTextures(1, &m_final_output);
    if (m_motion_vectors) glDeleteTextures(1, &m_motion_vectors);
    if (m_depth_buffer) glDeleteTextures(1, &m_depth_buffer);
    
    create_render_targets();
    
    m_path_tracer->resize(width, height);
    m_accumulator->resize(width, height);
    
    if (m_denoiser) {
        m_denoiser->resize(width, height);
    }
    
    m_post_process->resize(width, height);
    
    if (m_adaptive_sampling) {
        m_adaptive->resize(width, height);
    }
    
    if (m_auto_exposure) {
        m_auto_exp->resize(width, height);
    }
    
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
    render_path_traced_frame(scene, camera);
    apply_temporal_accumulation();
    apply_denoising();
    apply_post_processing();
    
    m_accumulated_frames++;
    
    const float frame_end = static_cast<float>(glfwGetTime());
    m_render_time = (frame_end - frame_start) * 1000.0f;
}

void PathTracingPipeline::detect_scene_changes(const Scene& scene, 
                                               const MiniGPU::CameraBase& camera) {
    // Check camera movement
    const auto& view = camera.getViewMatrix();
    const auto& proj = camera.getProjectionMatrix();
    
    bool camera_moved = false;
    for (int i = 0; i < 16; i++) {
        if (std::abs(view.data()[i] - m_previous_frame.view_matrix[i]) > 0.0001f ||
            std::abs(proj.data()[i] - m_previous_frame.proj_matrix[i]) > 0.0001f) {
            camera_moved = true;
            break;
        }
    }
    
    // Check scene changes
    const int current_object_count = static_cast<int>(scene.getObjects().size());
    const bool scene_changed = (current_object_count != m_previous_frame.object_count);
    
    if (camera_moved || scene_changed) {
        reset_accumulation();
    }
    
    // Update previous frame data
    std::memcpy(m_previous_frame.view_matrix, view.data(), 16 * sizeof(float));
    std::memcpy(m_previous_frame.proj_matrix, proj.data(), 16 * sizeof(float));
    m_previous_frame.object_count = current_object_count;
}

void PathTracingPipeline::update_motion_vectors(const MiniGPU::CameraBase& camera) {
    // TODO: Implement motion vector generation shader pass
    // For now, motion vectors texture is ready but not filled
}

void PathTracingPipeline::determine_sampling_strategy() {
    if (m_adaptive_sampling && m_accumulated_frames > 4) {
        m_adaptive->compute_variance(m_accumulated_output, m_raw_output, m_accumulated_frames);
    }
}

void PathTracingPipeline::render_path_traced_frame(const Scene& scene, 
                                                   const MiniGPU::CameraBase& camera) {
    const float pt_start = static_cast<float>(glfwGetTime());
    
    m_path_tracer->render(scene, camera, m_samples_per_frame, m_max_bounces);
    
    // Copy path tracer output to raw_output
    const unsigned int pt_output = m_path_tracer->get_output_texture();
    if (pt_output != 0) {
        glCopyImageSubData(
            pt_output, GL_TEXTURE_2D, 0, 0, 0, 0,
            m_raw_output, GL_TEXTURE_2D, 0, 0, 0, 0,
            m_width, m_height, 1
        );
    }
    
    const float pt_end = static_cast<float>(glfwGetTime());
    m_render_time = (pt_end - pt_start) * 1000.0f;
}

void PathTracingPipeline::apply_temporal_accumulation() {
    // Blend current frame with history
    m_accumulator->accumulate(m_raw_output, m_accumulated_output, m_accumulated_frames);
}

void PathTracingPipeline::apply_denoising() {
    if (!m_denoise_enabled || !m_denoiser) {
        glCopyImageSubData(
            m_accumulated_output, GL_TEXTURE_2D, 0, 0, 0, 0,
            m_denoised_output, GL_TEXTURE_2D, 0, 0, 0, 0,
            m_width, m_height, 1
        );
        return;
    }
    
    const float denoise_start = static_cast<float>(glfwGetTime());
    
    m_denoiser->denoise(m_accumulated_output, m_denoised_output, 1);
    
    const float denoise_end = static_cast<float>(glfwGetTime());
    m_denoise_time = (denoise_end - denoise_start) * 1000.0f;
}

void PathTracingPipeline::apply_post_processing() {
    const unsigned int input = m_denoise_enabled ? m_denoised_output : m_accumulated_output;
    
    if (m_auto_exposure) {
        const float exposure = m_auto_exp->compute_exposure(input);
        m_post_process->set_exposure(exposure);
    }
    
    m_post_process->apply(input, m_final_output);
}

void PathTracingPipeline::reset_accumulation() {
    m_accumulated_frames = 0;
    m_accumulator->reset();
}

bool PathTracingPipeline::has_oidn() const {
#ifdef USE_OIDN
    return m_denoiser && m_denoiser->get_type() == DenoiserType::OIDN;
#else
    return false;
#endif
}

float PathTracingPipeline::get_computed_exposure() const {
    if (m_auto_exp) {
        return m_auto_exp->get_current_exposure();
    }
    return 1.0f;
}

void PathTracingPipeline::set_bloom_enabled(bool enable) {
    m_post_process->set_bloom_enabled(enable);
}

void PathTracingPipeline::set_dof_enabled(bool enable) {
    m_post_process->set_dof_enabled(enable);
}

void PathTracingPipeline::set_chromatic_aberration(bool enable) {
    m_post_process->set_chromatic_aberration_enabled(enable);
}

void PathTracingPipeline::set_vignette_enabled(bool enable) {
    m_post_process->set_vignette_enabled(enable);
}

void PathTracingPipeline::set_exposure(float exposure) {
    m_post_process->set_exposure(exposure);
}

void PathTracingPipeline::set_focus_distance(float distance) {
    m_post_process->set_focus_distance(distance);
}

void PathTracingPipeline::set_aperture(float aperture) {
    m_post_process->set_aperture(aperture);
}

} // namespace PathTracing