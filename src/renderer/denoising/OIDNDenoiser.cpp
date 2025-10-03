#include "renderer/denoising/OIDNDenoiser.h"
#include "core/Logger.h"
#include <glad/glad.h>

namespace PathTracing {

OIDNDenoiser::OIDNDenoiser() {
#ifdef USE_OIDN
    try {
        m_device = oidn::newDevice();
        m_device.commit();
        LOG_INFO("OIDN device created successfully");
    } catch (const std::exception& e) {
        LOG_ERROR("OIDN device creation failed: {}", e.what());
    }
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
    try {
        if (!m_device) {
            LOG_ERROR("OIDN device not available");
            return;
        }
        
        // Create RT (ray tracing) filter
        m_filter = m_device.newFilter("RT");
        
        if (!m_filter) {
            LOG_ERROR("Failed to create OIDN filter");
            return;
        }
        
        m_filter.setImage("color", m_input_buffer.data(),
                          oidn::Format::Float3, width, height);
        m_filter.setImage("output", m_output_buffer.data(),
                          oidn::Format::Float3, width, height);
        m_filter.set("hdr", true);
        m_filter.set("cleanAux", true);
        
        m_filter.commit();
        
        const char* errorMessage;
        if (m_device.getError(errorMessage) != oidn::Error::None) {
            LOG_ERROR("OIDN initialization error: {}", errorMessage);
            m_filter = nullptr;
            return;
        }
        
        LOG_INFO("OIDNDenoiser initialized: {}x{}", width, height);
    } catch (const std::exception& e) {
        LOG_ERROR("OIDN initialization exception: {}", e.what());
        m_filter = nullptr;
    }
#else
    LOG_INFO("OIDNDenoiser (stub) initialized: {}x{}", width, height);
#endif
}

void OIDNDenoiser::resize(int width, int height) {
    LOG_INFO("OIDNDenoiser resizing from {}x{} to {}x{}", m_width, m_height, width, height);
    
#ifdef USE_OIDN
    m_filter = nullptr;  
#endif
    m_input_buffer.clear();
    m_output_buffer.clear();
    
    initialize(width, height);
}

void OIDNDenoiser::denoise(unsigned int input_texture, 
                           unsigned int output_texture,
                           int quality) {
#ifdef USE_OIDN
    if (!m_device) {
        LOG_ERROR("OIDN device not initialized");
        return;
    }
    
    if (!m_filter) {
        LOG_ERROR("OIDN filter not initialized");
        return;
    }
    
    if (m_input_buffer.empty() || m_output_buffer.empty()) {
        LOG_ERROR("OIDN buffers not allocated");
        return;
    }
    
    try {
        download_texture_to_buffer(input_texture, m_input_buffer.data());
        
        m_filter.setImage("color", m_input_buffer.data(),
                          oidn::Format::Float3, m_width, m_height);
        m_filter.setImage("output", m_output_buffer.data(),
                          oidn::Format::Float3, m_width, m_height);
        
        m_filter.commit();
        
        m_filter.execute();
        
        const char* errorMessage;
        if (m_device.getError(errorMessage) != oidn::Error::None) {
            LOG_ERROR("OIDN error: {}", errorMessage);
            return;
        }
        
        upload_buffer_to_texture(m_output_buffer.data(), output_texture);
        
    } catch (const std::exception& e) {
        LOG_ERROR("OIDN denoise exception: {}", e.what());
    }
#else
    // Fallback: просто копируем
    glCopyImageSubData(input_texture, GL_TEXTURE_2D, 0, 0, 0, 0,
                      output_texture, GL_TEXTURE_2D, 0, 0, 0, 0,
                      m_width, m_height, 1);
#endif
}

void OIDNDenoiser::cleanup() {
#ifdef USE_OIDN
    m_filter = nullptr;
#endif
    m_input_buffer.clear();
    m_output_buffer.clear();
}

void OIDNDenoiser::download_texture_to_buffer(unsigned int texture, float* buffer) {
    GLenum error = glGetError();  
    
    glBindTexture(GL_TEXTURE_2D, texture);
    
    error = glGetError();
    if (error != GL_NO_ERROR) {
        LOG_ERROR("OpenGL error binding texture for OIDN: {}", error);
        glBindTexture(GL_TEXTURE_2D, 0);
        return;
    }
    
    glGetTexImage(GL_TEXTURE_2D, 0, GL_RGB, GL_FLOAT, buffer);
    
    error = glGetError();
    if (error != GL_NO_ERROR) {
        LOG_ERROR("OpenGL error downloading texture for OIDN: {}", error);
    }
    
    glBindTexture(GL_TEXTURE_2D, 0);
}

void OIDNDenoiser::upload_buffer_to_texture(const float* buffer, unsigned int texture) {
    GLenum error = glGetError(); 
    
    glBindTexture(GL_TEXTURE_2D, texture);
    
    error = glGetError();
    if (error != GL_NO_ERROR) {
        LOG_ERROR("OpenGL error binding texture for upload: {}", error);
        glBindTexture(GL_TEXTURE_2D, 0);
        return;
    }
    
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, m_width, m_height, 
                   GL_RGB, GL_FLOAT, buffer);
    
    error = glGetError();
    if (error != GL_NO_ERROR) {
        LOG_ERROR("OpenGL error uploading buffer to texture: {}", error);
    }
    
    glBindTexture(GL_TEXTURE_2D, 0);
}

} // namespace PathTracing