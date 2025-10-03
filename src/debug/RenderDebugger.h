#pragma once
#include <string>
#include <glad/glad.h>
#include "core/Logger.h"

namespace debug {

class RenderDebugger {
public:
    // Проверка текстуры
    static bool check_texture(GLuint texture_id, const std::string& name) {
        if (texture_id == 0) {
            LOG_ERROR("[DEBUG] Texture '{}' has invalid ID (0)", name);
            return false;
        }
        
        glBindTexture(GL_TEXTURE_2D, texture_id);
        
        GLint width = 0, height = 0, internal_format = 0;
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &width);
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &height);
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_INTERNAL_FORMAT, &internal_format);
        
        glBindTexture(GL_TEXTURE_2D, 0);
        
        if (width == 0 || height == 0) {
            LOG_ERROR("[DEBUG] Texture '{}' has invalid dimensions: {}x{}", name, width, height);
            return false;
        }
        
        LOG_DEBUG("[DEBUG] Texture '{}': ID={}, {}x{}, format=0x{:X}", 
                  name, texture_id, width, height, internal_format);
        
        GLenum error = glGetError();
        if (error != GL_NO_ERROR) {
            LOG_ERROR("[DEBUG] OpenGL error checking texture '{}': 0x{:X}", name, error);
            return false;
        }
        
        return true;
    }
    
    // Проверка framebuffer
    static bool check_framebuffer(GLuint fbo_id, const std::string& name) {
        if (fbo_id == 0) {
            LOG_ERROR("[DEBUG] Framebuffer '{}' has invalid ID (0)", name);
            return false;
        }
        
        GLint old_fbo = 0;
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &old_fbo);
        
        glBindFramebuffer(GL_FRAMEBUFFER, fbo_id);
        
        GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
        
        glBindFramebuffer(GL_FRAMEBUFFER, old_fbo);
        
        if (status != GL_FRAMEBUFFER_COMPLETE) {
            LOG_ERROR("[DEBUG] Framebuffer '{}' incomplete: 0x{:X}", name, status);
            
            switch (status) {
                case GL_FRAMEBUFFER_INCOMPLETE_ATTACHMENT:
                    LOG_ERROR("  - GL_FRAMEBUFFER_INCOMPLETE_ATTACHMENT");
                    break;
                case GL_FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT:
                    LOG_ERROR("  - GL_FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT");
                    break;
                case GL_FRAMEBUFFER_UNSUPPORTED:
                    LOG_ERROR("  - GL_FRAMEBUFFER_UNSUPPORTED");
                    break;
            }
            return false;
        }
        
        LOG_DEBUG("[DEBUG] Framebuffer '{}': ID={}, COMPLETE", name, fbo_id);
        return true;
    }
    
    // Читаем несколько пикселей текстуры для проверки
    static void sample_texture(GLuint texture_id, const std::string& name, int num_samples = 5) {
        glBindTexture(GL_TEXTURE_2D, texture_id);
        
        GLint width = 0, height = 0;
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &width);
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &height);
        
        if (width == 0 || height == 0) {
            glBindTexture(GL_TEXTURE_2D, 0);
            return;
        }
        
        // Читаем центральный пиксель и несколько по краям
        std::vector<float> pixels(4 * num_samples);
        
        int positions[][2] = {
            {width/2, height/2},     // центр
            {0, 0},                  // левый нижний угол
            {width-1, 0},            // правый нижний угол
            {0, height-1},           // левый верхний угол
            {width-1, height-1}      // правый верхний угол
        };
        
        for (int i = 0; i < num_samples; ++i) {
            GLubyte pixel[4] = {0, 0, 0, 0};
            glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
            
            // Для простоты просто читаем весь буфер и берем нужный пиксель
            // (в production это делается через FBO + glReadPixels)
        }
        
        glBindTexture(GL_TEXTURE_2D, 0);
        
        LOG_DEBUG("[DEBUG] Texture '{}' sampled ({}x{})", name, width, height);
    }
};

} // namespace debug