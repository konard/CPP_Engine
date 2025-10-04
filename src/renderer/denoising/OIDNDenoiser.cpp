#include "renderer/denoising/OIDNDenoiser.h"
#include "core/Logger.h"
#include <glad/glad.h>
#include <cstring>

namespace PathTracing {

OIDNDenoiser::OIDNDenoiser() {
#ifdef USE_OIDN
    try {
        m_device = oidn::newDevice();
        m_device.commit();
        
        const char* error_msg;
        if (m_device.getError(error_msg) != oidn::Error::None) {
            LOG_ERROR("OIDN device error: {}", error_msg);
            m_device = nullptr;
        } else {
            LOG_INFO("OIDN device created successfully");
        }
    } catch (const std::exception& e) {
        LOG_ERROR("OIDN exception: {}", e.what());
        m_device = nullptr;
    }
#else
    LOG_WARN("OIDN not available - using stub");
#endif
}

OIDNDenoiser::~OIDNDenoiser() {
    cleanup();
}

void OIDNDenoiser::initialize(int width, int height) {
    m_width = width;
    m_height = height;
    
    const size_t pixel_count = width * height;
    m_input_buffer.resize(pixel_count * 3);
    m_output_buffer.resize(pixel_count * 3);
    
    create_pbos();
    
#ifdef USE_OIDN
    if (!m_device) {
        LOG_ERROR("OIDN device not available");
        return;
    }
    
    try {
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
        
        const char* error_msg;
        if (m_device.getError(error_msg) != oidn::Error::None) {
            LOG_ERROR("OIDN filter error: {}", error_msg);
            m_filter = nullptr;
            return;
        }
        
        LOG_INFO("OIDN initialized: {}x{}", width, height);
    } catch (const std::exception& e) {
        LOG_ERROR("OIDN init exception: {}", e.what());
        m_filter = nullptr;
    }
#endif
}

void OIDNDenoiser::resize(int width, int height) {
    if (width == m_width && height == m_height) {
        return;
    }
    
    LOG_INFO("OIDN resizing: {}x{} -> {}x{}", m_width, m_height, width, height);
    
    cleanup();
    initialize(width, height);
}

void OIDNDenoiser::create_pbos() {
    destroy_pbos();
    
    const size_t buffer_size = m_width * m_height * 3 * sizeof(float);
    
    glGenBuffers(1, &m_pbo_download);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, m_pbo_download);
    glBufferData(GL_PIXEL_PACK_BUFFER, buffer_size, nullptr, GL_STREAM_READ);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    
    glGenBuffers(1, &m_pbo_upload);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, m_pbo_upload);
    glBufferData(GL_PIXEL_UNPACK_BUFFER, buffer_size, nullptr, GL_STREAM_DRAW);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
    
    GLenum error = glGetError();
    if (error != GL_NO_ERROR) {
        LOG_ERROR("OpenGL error creating PBOs: 0x{:X}", error);
    }
}

void OIDNDenoiser::destroy_pbos() {
    if (m_pbo_download) {
        glDeleteBuffers(1, &m_pbo_download);
        m_pbo_download = 0;
    }
    if (m_pbo_upload) {
        glDeleteBuffers(1, &m_pbo_upload);
        m_pbo_upload = 0;
    }
}

void OIDNDenoiser::download_texture_async(unsigned int texture) {
    glBindBuffer(GL_PIXEL_PACK_BUFFER, m_pbo_download);
    glBindTexture(GL_TEXTURE_2D, texture);
    
    glGetTexImage(GL_TEXTURE_2D, 0, GL_RGB, GL_FLOAT, nullptr);
    
    void* ptr = glMapBuffer(GL_PIXEL_PACK_BUFFER, GL_READ_ONLY);
    if (ptr) {
        std::memcpy(m_input_buffer.data(), ptr, m_input_buffer.size() * sizeof(float));
        glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
    } else {
        LOG_ERROR("Failed to map PBO for download");
    }
    
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
}

void OIDNDenoiser::upload_texture_async(unsigned int texture) {
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, m_pbo_upload);
    
    void* ptr = glMapBuffer(GL_PIXEL_UNPACK_BUFFER, GL_WRITE_ONLY);
    if (ptr) {
        std::memcpy(ptr, m_output_buffer.data(), m_output_buffer.size() * sizeof(float));
        glUnmapBuffer(GL_PIXEL_UNPACK_BUFFER);
    } else {
        LOG_ERROR("Failed to map PBO for upload");
    }
    
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, m_width, m_height,
                    GL_RGB, GL_FLOAT, nullptr);
    
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
}

void OIDNDenoiser::denoise(unsigned int input_texture, 
                           unsigned int output_texture,
                           int quality) {
#ifdef USE_OIDN
    if (!m_device || !m_filter) {
        LOG_ERROR("OIDN not initialized");
        return;
    }
    
    if (m_input_buffer.empty() || m_output_buffer.empty()) {
        LOG_ERROR("OIDN buffers not allocated");
        return;
    }
    
    try {
        download_texture_async(input_texture);
        
        m_filter.execute();
        
        const char* error_msg;
        if (m_device.getError(error_msg) != oidn::Error::None) {
            LOG_ERROR("OIDN execution error: {}", error_msg);
            return;
        }
        
        upload_texture_async(output_texture);
        
    } catch (const std::exception& e) {
        LOG_ERROR("OIDN denoise exception: {}", e.what());
    }
#else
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
    
    destroy_pbos();
}

void OIDNDenoiser::download_texture_to_buffer(unsigned int texture, float* buffer) {
    glBindTexture(GL_TEXTURE_2D, texture);
    glGetTexImage(GL_TEXTURE_2D, 0, GL_RGB, GL_FLOAT, buffer);
    glBindTexture(GL_TEXTURE_2D, 0);
    
    GLenum error = glGetError();
    if (error != GL_NO_ERROR) {
        LOG_ERROR("OpenGL error downloading texture: 0x{:X}", error);
    }
}

void OIDNDenoiser::upload_buffer_to_texture(const float* buffer, unsigned int texture) {
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, m_width, m_height,
                    GL_RGB, GL_FLOAT, buffer);
    glBindTexture(GL_TEXTURE_2D, 0);
    
    GLenum error = glGetError();
    if (error != GL_NO_ERROR) {
        LOG_ERROR("OpenGL error uploading texture: 0x{:X}", error);
    }
}

} // namespace PathTracing