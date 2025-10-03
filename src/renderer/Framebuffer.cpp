#include "Framebuffer.h"
#include "core/Logger.h"
#include "debug/MemoryDebugger.h"
#include <glad/glad.h>

Framebuffer::Framebuffer(int width, int height) : m_width(width), m_height(height) {
    MEM_DEBUG_INIT("Framebuffer");
    MEM_DEBUG_PARAM("width", std::to_string(width));
    MEM_DEBUG_PARAM("height", std::to_string(height));
    
    createFramebuffer();
    
    MEM_DEBUG_RETURN();
}

Framebuffer::~Framebuffer() {
    MEM_DEBUG_CALL("Framebuffer::~Framebuffer", "Destructor");
    
    deleteFramebuffer();
    
    MEM_DEBUG_SHUTDOWN("Framebuffer");
}

void Framebuffer::bind() const {
    glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer);
}

void Framebuffer::unbind() const {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Framebuffer::resize(int width, int height) {
    if (width == m_width && height == m_height) return;
    
    m_width = width;
    m_height = height;
    
    deleteFramebuffer();
    createFramebuffer();
}

void Framebuffer::createFramebuffer() {
    MEM_DEBUG_FUNCTION();
    
    // Generate framebuffer
    glGenFramebuffers(1, &m_framebuffer);
    MemoryDebugger::instance().track_gl_framebuffer(m_framebuffer, 
        "Framebuffer_" + std::to_string(m_framebuffer));
    glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer);
    
    // Create color texture
    glGenTextures(1, &m_colorTexture);
    size_t color_size = m_width * m_height * 3; // RGB
    MemoryDebugger::instance().track_gl_texture(m_colorTexture, 
        "ColorTexture_" + std::to_string(m_colorTexture),
        m_width, m_height, color_size);
    
    glBindTexture(GL_TEXTURE_2D, m_colorTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, m_width, m_height, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_colorTexture, 0);
    
    // Create depth texture
    glGenTextures(1, &m_depthTexture);
    size_t depth_size = m_width * m_height * 4; // DEPTH_COMPONENT24
    MemoryDebugger::instance().track_gl_texture(m_depthTexture,
        "DepthTexture_" + std::to_string(m_depthTexture),
        m_width, m_height, depth_size);
    
    glBindTexture(GL_TEXTURE_2D, m_depthTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, m_width, m_height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, m_depthTexture, 0);
    
    // Check framebuffer completeness
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        LOG_ERROR("Framebuffer is not complete!");
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    LOG_DEBUG("Framebuffer created: {}x{}", m_width, m_height);
    
    MEM_DEBUG_RETURN();
}

void Framebuffer::deleteFramebuffer() {
    MEM_DEBUG_FUNCTION();
    
    if (m_colorTexture) {
        MemoryDebugger::instance().untrack_gl_object(m_colorTexture);
        glDeleteTextures(1, &m_colorTexture);
        m_colorTexture = 0;
    }
    
    if (m_depthTexture) {
        MemoryDebugger::instance().untrack_gl_object(m_depthTexture);
        glDeleteTextures(1, &m_depthTexture);
        m_depthTexture = 0;
    }
    
    if (m_framebuffer) {
        MemoryDebugger::instance().untrack_gl_object(m_framebuffer);
        glDeleteFramebuffers(1, &m_framebuffer);
        m_framebuffer = 0;
    }
    
    MEM_DEBUG_RETURN();
}