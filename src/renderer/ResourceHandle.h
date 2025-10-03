#pragma once

#include <glad/glad.h>
#include <string>
#include <memory>
#include <optional>

namespace Rendering {

// RAII wrapper for OpenGL texture
class TextureHandle {
public:
    TextureHandle() = default;
    
    explicit TextureHandle(const std::string& name, GLenum target = GL_TEXTURE_2D)
        : m_name(name), m_target(target) {
        glGenTextures(1, &m_id);
    }
    
    ~TextureHandle() {
        if (m_id) {
            glDeleteTextures(1, &m_id);
        }
    }
    
    // No copy
    TextureHandle(const TextureHandle&) = delete;
    TextureHandle& operator=(const TextureHandle&) = delete;
    
    // Move only
    TextureHandle(TextureHandle&& other) noexcept
        : m_id(other.m_id), m_name(std::move(other.m_name)), m_target(other.m_target) {
        other.m_id = 0;
    }
    
    TextureHandle& operator=(TextureHandle&& other) noexcept {
        if (this != &other) {
            if (m_id) glDeleteTextures(1, &m_id);
            m_id = other.m_id;
            m_name = std::move(other.m_name);
            m_target = other.m_target;
            other.m_id = 0;
        }
        return *this;
    }
    
    void bind() const {
        glBindTexture(m_target, m_id);
    }
    
    void unbind() const {
        glBindTexture(m_target, 0);
    }
    
    [[nodiscard]] GLuint id() const noexcept { return m_id; }
    [[nodiscard]] const std::string& name() const noexcept { return m_name; }
    [[nodiscard]] GLenum target() const noexcept { return m_target; }
    [[nodiscard]] bool valid() const noexcept { return m_id != 0; }

private:
    GLuint m_id = 0;
    std::string m_name;
    GLenum m_target = GL_TEXTURE_2D;
};

// RAII wrapper for OpenGL framebuffer
class FramebufferHandle {
public:
    FramebufferHandle() = default;
    
    explicit FramebufferHandle(const std::string& name)
        : m_name(name) {
        glGenFramebuffers(1, &m_id);
    }
    
    ~FramebufferHandle() {
        if (m_id) {
            glDeleteFramebuffers(1, &m_id);
        }
    }
    
    FramebufferHandle(const FramebufferHandle&) = delete;
    FramebufferHandle& operator=(const FramebufferHandle&) = delete;
    
    FramebufferHandle(FramebufferHandle&& other) noexcept
        : m_id(other.m_id), m_name(std::move(other.m_name)) {
        other.m_id = 0;
    }
    
    FramebufferHandle& operator=(FramebufferHandle&& other) noexcept {
        if (this != &other) {
            if (m_id) glDeleteFramebuffers(1, &m_id);
            m_id = other.m_id;
            m_name = std::move(other.m_name);
            other.m_id = 0;
        }
        return *this;
    }
    
    void bind() const {
        glBindFramebuffer(GL_FRAMEBUFFER, m_id);
    }
    
    void unbind() const {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }
    
    [[nodiscard]] GLuint id() const noexcept { return m_id; }
    [[nodiscard]] const std::string& name() const noexcept { return m_name; }
    [[nodiscard]] bool valid() const noexcept { return m_id != 0; }

private:
    GLuint m_id = 0;
    std::string m_name;
};

// RAII wrapper for OpenGL buffer
class BufferHandle {
public:
    BufferHandle() = default;
    
    explicit BufferHandle(const std::string& name, GLenum target = GL_ARRAY_BUFFER)
        : m_name(name), m_target(target) {
        glGenBuffers(1, &m_id);
    }
    
    ~BufferHandle() {
        if (m_id) {
            glDeleteBuffers(1, &m_id);
        }
    }
    
    BufferHandle(const BufferHandle&) = delete;
    BufferHandle& operator=(const BufferHandle&) = delete;
    
    BufferHandle(BufferHandle&& other) noexcept
        : m_id(other.m_id), m_name(std::move(other.m_name)), m_target(other.m_target) {
        other.m_id = 0;
    }
    
    BufferHandle& operator=(BufferHandle&& other) noexcept {
        if (this != &other) {
            if (m_id) glDeleteBuffers(1, &m_id);
            m_id = other.m_id;
            m_name = std::move(other.m_name);
            m_target = other.m_target;
            other.m_id = 0;
        }
        return *this;
    }
    
    void bind() const {
        glBindBuffer(m_target, m_id);
    }
    
    void unbind() const {
        glBindBuffer(m_target, 0);
    }
    
    [[nodiscard]] GLuint id() const noexcept { return m_id; }
    [[nodiscard]] const std::string& name() const noexcept { return m_name; }
    [[nodiscard]] GLenum target() const noexcept { return m_target; }
    [[nodiscard]] bool valid() const noexcept { return m_id != 0; }

private:
    GLuint m_id = 0;
    std::string m_name;
    GLenum m_target = GL_ARRAY_BUFFER;
};

// RAII wrapper for VAO
class VertexArrayHandle {
public:
    VertexArrayHandle() = default;
    
    explicit VertexArrayHandle(const std::string& name)
        : m_name(name) {
        glGenVertexArrays(1, &m_id);
    }
    
    ~VertexArrayHandle() {
        if (m_id) {
            glDeleteVertexArrays(1, &m_id);
        }
    }
    
    VertexArrayHandle(const VertexArrayHandle&) = delete;
    VertexArrayHandle& operator=(const VertexArrayHandle&) = delete;
    
    VertexArrayHandle(VertexArrayHandle&& other) noexcept
        : m_id(other.m_id), m_name(std::move(other.m_name)) {
        other.m_id = 0;
    }
    
    VertexArrayHandle& operator=(VertexArrayHandle&& other) noexcept {
        if (this != &other) {
            if (m_id) glDeleteVertexArrays(1, &m_id);
            m_id = other.m_id;
            m_name = std::move(other.m_name);
            other.m_id = 0;
        }
        return *this;
    }
    
    void bind() const {
        glBindVertexArray(m_id);
    }
    
    void unbind() const {
        glBindVertexArray(0);
    }
    
    [[nodiscard]] GLuint id() const noexcept { return m_id; }
    [[nodiscard]] const std::string& name() const noexcept { return m_name; }
    [[nodiscard]] bool valid() const noexcept { return m_id != 0; }

private:
    GLuint m_id = 0;
    std::string m_name;
};

} // namespace Rendering