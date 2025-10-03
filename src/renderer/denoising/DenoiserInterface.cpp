#include "renderer/denoising/DenoiserInterface.h"
#include "renderer/denoising/OIDNDenoiser.h"
#include "renderer/denoising/SpatialDenoiser.h"
#include "core/Logger.h"
#include <glad/glad.h>

namespace PathTracing {

std::unique_ptr<DenoiserInterface> create_denoiser(DenoiserType type) {
    switch (type) {
        case DenoiserType::OIDN:
#ifdef USE_OIDN
            LOG_INFO("Creating OIDN denoiser");
            return std::make_unique<OIDNDenoiser>();
#else
            LOG_WARN("OIDN not available, falling back to spatial");
            return std::make_unique<SpatialDenoiser>();
#endif
        case DenoiserType::Spatial:
            LOG_INFO("Creating spatial denoiser");
            return std::make_unique<SpatialDenoiser>();
        case DenoiserType::None:
        default:
            return nullptr;
    }
}

#ifdef USE_OIDN

OIDNDenoiser::OIDNDenoiser() {
    m_device = oidn::newDevice();
    m_device.commit();
    
    const char* error_msg;
    if (m_device.getError(error_msg) != oidn::Error::None) {
        LOG_ERROR("OIDN device creation failed: {}", error_msg);
    }
}

OIDNDenoiser::~OIDNDenoiser() {
    cleanup();
}

void OIDNDenoiser::initialize(int width, int height) {
    m_width = width;
    m_height = height;
    
    create_buffers();
    
    m_filter = m_device.newFilter("RT");
    m_filter.setImage("color", m_input_buffer.data(), 
                     oidn::Format::Float3, width, height);
    m_filter.setImage("output", m_output_buffer.data(), 
                     oidn::Format::Float3, width, height);
    m_filter.set("hdr", true);
    m_filter.commit();
    
    LOG_INFO("OIDN denoiser initialized: {}x{}", width, height);
}

void OIDNDenoiser::resize(int width, int height) {
    cleanup();
    m_width = width;
    m_height = height;
    initialize(width, height);
}

void OIDNDenoiser::create_buffers() {
    const size_t pixel_count = m_width * m_height;
    m_input_buffer.resize(pixel_count * 3);
    m_output_buffer.resize(pixel_count * 3);
}

void OIDNDenoiser::denoise(unsigned int input_texture, 
                           unsigned int output_texture, 
                           int iterations) {
    glBindTexture(GL_TEXTURE_2D, input_texture);
    glGetTexImage(GL_TEXTURE_2D, 0, GL_RGB, GL_FLOAT, m_input_buffer.data());
    
    m_filter.execute();
    
    const char* error_msg;
    if (m_device.getError(error_msg) != oidn::Error::None) {
        LOG_ERROR("OIDN denoise failed: {}", error_msg);
        return;
    }
    
    glBindTexture(GL_TEXTURE_2D, output_texture);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, m_width, m_height,
                    GL_RGB, GL_FLOAT, m_output_buffer.data());
    glBindTexture(GL_TEXTURE_2D, 0);
}

void OIDNDenoiser::cleanup() {
    m_input_buffer.clear();
    m_output_buffer.clear();
}

#else

OIDNDenoiser::OIDNDenoiser() {
    LOG_ERROR("OIDN not available in this build");
}

OIDNDenoiser::~OIDNDenoiser() = default;

void OIDNDenoiser::initialize(int width, int height) {
    LOG_ERROR("OIDN not available");
}

void OIDNDenoiser::resize(int width, int height) {}

void OIDNDenoiser::denoise(unsigned int input_texture, 
                           unsigned int output_texture, 
                           int iterations) {
    LOG_ERROR("OIDN not available");
}

void OIDNDenoiser::create_buffers() {}
void OIDNDenoiser::cleanup() {}

#endif

} // namespace PathTracing