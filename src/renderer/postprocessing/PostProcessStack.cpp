#include "renderer/postprocessing/BloomPass.h"
#include "renderer/postprocessing/TonemapPass.h"
#include "renderer/postprocessing/DOFPass.h"
#include "renderer/postprocessing/VignettePass.h"
#include "renderer/postprocessing/ChromaticAberrationPass.h"
#include "renderer/postprocessing/AutoExposurePass.h"
#include "core/Logger.h"
#include <glad/glad.h>

namespace PathTracing {

PostProcessStack::PostProcessStack() {
    m_bloom = std::make_unique<BloomPass>();
    m_tonemap = std::make_unique<TonemapPass>();
    m_dof = std::make_unique<DOFPass>();
    m_vignette = std::make_unique<VignettePass>();
    m_chromatic_aberration = std::make_unique<ChromaticAberrationPass>();
    m_auto_exposure = std::make_unique<AutoExposurePass>();
}

PostProcessStack::~PostProcessStack() {
    cleanup();
}

void PostProcessStack::initialize(int width, int height) {
    m_width = width;
    m_height = height;
    
    m_bloom->initialize(width, height);
    m_tonemap->initialize(width, height);
    m_dof->initialize(width, height);
    m_vignette->initialize(width, height);
    m_chromatic_aberration->initialize(width, height);
    m_auto_exposure->initialize(width, height);
    
    create_intermediate_textures();
    
    LOG_INFO("PostProcessStack V2 initialized: {}x{}", width, height);
}

void PostProcessStack::resize(int width, int height) {
    cleanup();
    
    m_width = width;
    m_height = height;
    
    m_bloom->resize(width, height);
    m_tonemap->resize(width, height);
    m_dof->resize(width, height);
    m_vignette->resize(width, height);
    m_chromatic_aberration->resize(width, height);
    m_auto_exposure->resize(width, height);
    
    create_intermediate_textures();
}

void PostProcessStack::create_intermediate_textures() {
    for (int i = 0; i < 2; ++i) {
        glGenTextures(1, &m_temp_texture[i]);
        glBindTexture(GL_TEXTURE_2D, m_temp_texture[i]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, m_width, m_height, 
                     0, GL_RGBA, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
    
    glBindTexture(GL_TEXTURE_2D, 0);
}

void PostProcessStack::apply(unsigned int input_hdr, unsigned int output_ldr) {
    unsigned int current = input_hdr;
    unsigned int temp_idx = 0;
    
    // 1. Auto-exposure (compute average luminance)
    if (m_config.enable_auto_exposure) {
        m_auto_exposure->compute_exposure(current);
        m_config.exposure = m_auto_exposure->get_exposure();
    }
    
    // 2. Depth of Field (before bloom)
    if (m_config.enable_dof) {
        m_dof->set_focus_distance(m_config.dof_focus_distance);
        m_dof->set_aperture(m_config.dof_aperture);
        m_dof->set_focal_length(m_config.dof_focal_length);
        
        m_dof->apply(current, m_temp_texture[temp_idx]);
        current = m_temp_texture[temp_idx];
        temp_idx = 1 - temp_idx;
    }
    
    // 3. Bloom
    if (m_config.enable_bloom) {
        m_bloom->set_intensity(m_config.bloom_intensity);
        m_bloom->set_threshold(m_config.bloom_threshold);
        
        m_bloom->apply(current, m_temp_texture[temp_idx]);
        current = m_temp_texture[temp_idx];
        temp_idx = 1 - temp_idx;
    }
    
    // 4. Chromatic Aberration (before tonemapping)
    if (m_config.enable_chromatic_aberration) {
        m_chromatic_aberration->set_strength(m_config.chromatic_aberration_strength);
        
        m_chromatic_aberration->apply(current, m_temp_texture[temp_idx]);
        current = m_temp_texture[temp_idx];
        temp_idx = 1 - temp_idx;
    }
    
    // 5. Tonemapping (HDR -> LDR)
    m_tonemap->set_exposure(m_config.exposure);
    m_tonemap->set_aces_enabled(m_config.enable_aces_tonemap);
    
    unsigned int tonemap_output = m_config.enable_vignette ? 
                                  m_temp_texture[temp_idx] : output_ldr;
    
    m_tonemap->apply(current, tonemap_output);
    
    // 6. Vignette (after tonemapping, in LDR space)
    if (m_config.enable_vignette) {
        m_vignette->set_intensity(m_config.vignette_intensity);
        m_vignette->set_smoothness(m_config.vignette_smoothness);
        
        m_vignette->apply(tonemap_output, output_ldr);
    }
}

void PostProcessStack::cleanup() {
    for (int i = 0; i < 2; ++i) {
        if (m_temp_texture[i]) {
            glDeleteTextures(1, &m_temp_texture[i]);
            m_temp_texture[i] = 0;
        }
    }
}

} // namespace PathTracing