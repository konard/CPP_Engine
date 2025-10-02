#include "renderer/postprocessing/PostProcessStack.h"
#include "renderer/postprocessing/TonemapPass.h"
#include "renderer/postprocessing/BloomPass.h"
#include "renderer/postprocessing/DOFPass.h"
#include "renderer/postprocessing/AutoExposurePass.h"
#include "core/Logger.h"
#include <glad/glad.h>

namespace PathTracing {

PostProcessStack::PostProcessStack() {
    m_tonemap_pass = std::make_unique<TonemapPass>();
    m_bloom_pass = std::make_unique<BloomPass>();
    m_dof_pass = std::make_unique<DOFPass>();
    m_auto_exposure_pass = std::make_unique<AutoExposurePass>();
    
    LOG_INFO("PostProcessStack created");
}

PostProcessStack::~PostProcessStack() {
    cleanup_resources();
}

void PostProcessStack::initialize(int width, int height) {
    m_width = width;
    m_height = height;
    
    create_intermediate_textures();
    
    m_tonemap_pass->initialize(width, height);
    m_bloom_pass->initialize(width, height);
    m_dof_pass->initialize(width, height);
    m_auto_exposure_pass->initialize(width, height);
    
    LOG_INFO("PostProcessStack initialized: {}x{}", width, height);
}

void PostProcessStack::resize(int width, int height) {
    cleanup_resources();
    
    m_width = width;
    m_height = height;
    
    create_intermediate_textures();
    
    m_tonemap_pass->resize(width, height);
    m_bloom_pass->resize(width, height);
    m_dof_pass->resize(width, height);
    m_auto_exposure_pass->resize(width, height);
}

void PostProcessStack::create_intermediate_textures() {
    // Intermediate HDR buffer (after bloom, before tonemap)
    glGenTextures(1, &m_intermediate_hdr);
    glBindTexture(GL_TEXTURE_2D, m_intermediate_hdr);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, m_width, m_height, 
                 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    
    // Intermediate LDR buffer (after tonemap, before final passes)
    glGenTextures(1, &m_intermediate_ldr);
    glBindTexture(GL_TEXTURE_2D, m_intermediate_ldr);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, m_width, m_height, 
                 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    
    glBindTexture(GL_TEXTURE_2D, 0);
}

void PostProcessStack::apply(unsigned int input_hdr, unsigned int output_ldr) {
    unsigned int current_input = input_hdr;
    
    // Step 1: Auto-exposure (compute average luminance)
    if (m_auto_exposure_enabled) {
        float avg_luminance = m_auto_exposure_pass->compute_luminance(current_input);
        m_current_exposure = m_auto_exposure_pass->compute_exposure(avg_luminance);
    }
    
    // Step 2: Bloom (extract bright areas, blur, composite)
    if (m_bloom_enabled) {
        m_bloom_pass->apply(current_input, m_intermediate_hdr);
        current_input = m_intermediate_hdr;
    }
    
    // Step 3: DOF (depth-based blur)
    if (m_dof_enabled) {
        m_dof_pass->apply(current_input, m_intermediate_hdr);
        current_input = m_intermediate_hdr;
    }
    
    // Step 4: Tonemap (HDR -> LDR with ACES or other tonemapper)
    m_tonemap_pass->set_exposure(m_current_exposure);
    m_tonemap_pass->set_aces_enabled(m_aces_tonemap);
    m_tonemap_pass->apply(current_input, output_ldr);
}

void PostProcessStack::set_bloom_enabled(bool enable) {
    m_bloom_enabled = enable;
}

void PostProcessStack::set_dof_enabled(bool enable) {
    m_dof_enabled = enable;
}

void PostProcessStack::set_auto_exposure_enabled(bool enable) {
    m_auto_exposure_enabled = enable;
}

void PostProcessStack::set_exposure(float exposure) {
    m_current_exposure = exposure;
}

float PostProcessStack::get_exposure() const {
    return m_current_exposure;
}

void PostProcessStack::set_aces_tonemap(bool enable) {
    m_aces_tonemap = enable;
}

bool PostProcessStack::is_aces_tonemap_enabled() const {
    return m_aces_tonemap;
}

void PostProcessStack::cleanup_resources() {
    if (m_intermediate_hdr) glDeleteTextures(1, &m_intermediate_hdr);
    if (m_intermediate_ldr) glDeleteTextures(1, &m_intermediate_ldr);
    
    m_intermediate_hdr = 0;
    m_intermediate_ldr = 0;
}

} // namespace PathTracing