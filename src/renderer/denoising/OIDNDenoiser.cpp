#include "renderer/denoising/OIDNDenoiser.h"
#include "core/Logger.h"
#include <glad/glad.h>

namespace PathTracing {

OIDNDenoiser::OIDNDenoiser() {
#ifdef USE_OIDN
    m_device = oidn::newDevice();
    m_device.commit();
    LOG_INFO("OIDN device created successfully");
#else
    LOG_WARN("OIDN not available - using pass-through implementation");
#endif
}

OIDNDenoiser::~OIDNDenoiser() {
    cleanup();
}

void OIDNDenoiser::initialize(int width, int height) {
    m_width = width;
    m_height = height;
    
    int pixel_count = width * height;
    m_input_buffer.resize(pixel_count * 3);
    m_output_buffer.resize(pixel_count * 3);
    
#ifdef USE_OIDN
    // Create RT (ray tracing) filter
    m_filter = m_device.newFilter("RT");
    m_filter.setImage("color", m_input_buffer.data(),
                      oidn::Format::Float3, width, height);
    m_filter.setImage("output", m_output_buffer.data(),
                      oidn::Format::Float3, width, height);
    m_filter.set("hdr", true);
    m_filter.set("cleanAux", true);
    m_filter.commit();
    
    LOG_INFO("OIDNDenoiser initialized: {}x{}", width, height);
#else
    LOG_INFO("OIDNDenoiser (stub) initialized: {}x{}", width, height);
#endif
}

void OIDNDenoiser::resize(int width, int height) {
    cleanup();
    initialize(width, height);
}

void OIDNDenoiser::denoise(unsigned int input_texture, 
                           unsigned int output_texture,
                           int quality) {
#ifdef USE_OIDN
    if (!m_filter) {
        LOG_ERROR("OIDN filter not initialized");
        return;
    }
    
    download_texture_to_buffer(input_texture, m_input_buffer.data());
    
    m_filter.setImage("color", m_input_buffer.data(),
                      oidn::Format::Float3, m_width, m_height);
    m_filter.setImage("output", m_output_buffer.data(),
                      oidn::Format::Float3, m_width, m_height);
    
    // Optional:  albedo and normal buffers 
    // m_filter.setImage("albedo", albedo_buffer, oidn::Format::Float3, width, height);
    // m_filter.setImage("normal", normal_buffer, oidn::Format::Float3, width, height);
    
    m_filter.execute();
    
    const char* errorMessage;
    if (m_device.getError(errorMessage) != oidn::Error::None) {
        LOG_ERROR("OIDN error: {}", errorMessage);
        return;
    }
    
    upload_buffer_to_texture(m_output_buffer.data(), output_texture);
    
#else
    glCopyImageSubData(input_texture, GL_TEXTURE_2D, 0, 0, 0, 0,
                      output_texture, GL_TEXTURE_2D, 0, 0, 0, 0,
                      m_width, m_height, 1);
#endif
}

void OIDNDenoiser::cleanup() {
#ifdef USE_OIDN
    m_filter = nullptr;
    m_device = nullptr;
#endif
    m_input_buffer.clear();
    m_output_buffer.clear();
}

void OIDNDenoiser::download_texture_to_buffer(unsigned int texture, float* buffer) {
    glBindTexture(GL_TEXTURE_2D, texture);
    glGetTexImage(GL_TEXTURE_2D, 0, GL_RGB, GL_FLOAT, buffer);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void OIDNDenoiser::upload_buffer_to_texture(const float* buffer, unsigned int texture) {
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, m_width, m_height, 
                   GL_RGB, GL_FLOAT, buffer);
    glBindTexture(GL_TEXTURE_2D, 0);
}

} // namespace PathTracing