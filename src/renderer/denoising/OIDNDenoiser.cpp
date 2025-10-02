#include "OIDNDenoiser.h"
#include "core/Logger.h"
#include <glad/glad.h>

namespace PathTracing {

OIDNDenoiser::OIDNDenoiser() {
    m_device = oidn::newDevice();
    m_device.commit();
    LOG_INFO("OIDN Denoiser initialized");
}

OIDNDenoiser::~OIDNDenoiser() = default;

void OIDNDenoiser::initialize(int width, int height) {
    m_width = width;
    m_height = height;
    
    size_t pixel_count = width * height;
    m_input_buffer.resize(pixel_count * 3);
    m_output_buffer.resize(pixel_count * 3);
    m_albedo_buffer.resize(pixel_count * 3);
    m_normal_buffer.resize(pixel_count * 3);
    
    // Create OIDN filter
    m_filter = m_device.newFilter("RT");  // Ray tracing filter
    m_filter.setImage("color", m_input_buffer.data(), 
                      oidn::Format::Float3, width, height);
    m_filter.setImage("output", m_output_buffer.data(), 
                      oidn::Format::Float3, width, height);
    
    m_filter.set("hdr", true);  // HDR input
    m_filter.commit();
    
    LOG_INFO("OIDN filter created: {}x{}", width, height);
}

void OIDNDenoiser::resize(int width, int height) {
    initialize(width, height);
}

void OIDNDenoiser::denoise(unsigned int input_texture, 
                           unsigned int output_texture,
                           int sample_count) {
    // Download GPU texture → CPU buffer
    download_texture_to_buffer(input_texture, m_input_buffer.data());
    
    // Update filter images
    m_filter.setImage("color", m_input_buffer.data(), 
                      oidn::Format::Float3, m_width, m_height);
    m_filter.setImage("output", m_output_buffer.data(), 
                      oidn::Format::Float3, m_width, m_height);
    
    if (m_has_aux_buffers) {
        m_filter.setImage("albedo", m_albedo_buffer.data(), 
                          oidn::Format::Float3, m_width, m_height);
        m_filter.setImage("normal", m_normal_buffer.data(), 
                          oidn::Format::Float3, m_width, m_height);
    }
    
    m_filter.commit();
    
    // Execute denoising
    m_filter.execute();
    
    // Check for errors
    const char* errorMessage;
    if (m_device.getError(errorMessage) != oidn::Error::None) {
        LOG_ERROR("OIDN error: {}", errorMessage);
    }
    
    // Upload result back to GPU
    upload_buffer_to_texture(m_output_buffer.data(), output_texture);
}

void OIDNDenoiser::set_aux_buffers(unsigned int albedo, 
                                   unsigned int normals,
                                   unsigned int depth) {
    if (albedo && normals) {
        download_texture_to_buffer(albedo, m_albedo_buffer.data());
        download_texture_to_buffer(normals, m_normal_buffer.data());
        m_has_aux_buffers = true;
    }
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