#include "utils/ResourceManager.h"
#include "renderer/Shader.h"
#include "core/Logger.h"
#include <glad/glad.h>

namespace Rendering {

std::shared_ptr<Shader> ResourceManager::load_shader(
    const std::string& name,
    const std::string& vert_path,
    const std::string& frag_path
) {
    // Check if already loaded
    auto it = m_shaders.find(name);
    if (it != m_shaders.end()) {
        return it->second;
    }
    
    // Create new shader
    auto shader = std::make_shared<Shader>();
    
    if (!shader->loadFromFiles(vert_path, frag_path)) {
        LOG_ERROR("Failed to load shader '{}' from {} and {}", name, vert_path, frag_path);
        return nullptr;
    }
    
    m_shaders[name] = shader;
    LOG_INFO("Shader '{}' loaded successfully", name);
    
    return shader;
}

std::shared_ptr<Shader> ResourceManager::get_shader(const std::string& name) {
    auto it = m_shaders.find(name);
    if (it != m_shaders.end()) {
        return it->second;
    }
    
    LOG_WARN("Shader '{}' not found", name);
    return nullptr;
}

void ResourceManager::clear_shaders() {
    m_shaders.clear();
}

TextureHandle* ResourceManager::create_texture_2d(
    const std::string& name,
    int width,
    int height,
    GLenum internal_format,
    GLenum format,
    GLenum type
) {
    // Check if already exists
    if (m_textures.find(name) != m_textures.end()) {
        LOG_WARN("Texture '{}' already exists", name);
        return m_textures[name].get();
    }
    
    auto texture = std::make_unique<TextureHandle>(name, GL_TEXTURE_2D);
    texture->bind();
    
    glTexImage2D(GL_TEXTURE_2D, 0, internal_format, width, height, 
                 0, format, type, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    
    texture->unbind();
    
    TextureHandle* ptr = texture.get();
    m_textures[name] = std::move(texture);
    
    return ptr;
}

TextureHandle* ResourceManager::get_texture(const std::string& name) {
    auto it = m_textures.find(name);
    if (it != m_textures.end()) {
        return it->second.get();
    }
    return nullptr;
}

void ResourceManager::destroy_texture(const std::string& name) {
    m_textures.erase(name);
}

FramebufferHandle* ResourceManager::create_framebuffer(const std::string& name) {
    if (m_framebuffers.find(name) != m_framebuffers.end()) {
        LOG_WARN("Framebuffer '{}' already exists", name);
        return m_framebuffers[name].get();
    }
    
    auto fbo = std::make_unique<FramebufferHandle>(name);
    FramebufferHandle* ptr = fbo.get();
    m_framebuffers[name] = std::move(fbo);
    
    return ptr;
}

FramebufferHandle* ResourceManager::get_framebuffer(const std::string& name) {
    auto it = m_framebuffers.find(name);
    if (it != m_framebuffers.end()) {
        return it->second.get();
    }
    return nullptr;
}

void ResourceManager::destroy_framebuffer(const std::string& name) {
    m_framebuffers.erase(name);
}

BufferHandle* ResourceManager::create_buffer(const std::string& name, GLenum target) {
    if (m_buffers.find(name) != m_buffers.end()) {
        LOG_WARN("Buffer '{}' already exists", name);
        return m_buffers[name].get();
    }
    
    auto buffer = std::make_unique<BufferHandle>(name, target);
    BufferHandle* ptr = buffer.get();
    m_buffers[name] = std::move(buffer);
    
    return ptr;
}

BufferHandle* ResourceManager::get_buffer(const std::string& name) {
    auto it = m_buffers.find(name);
    if (it != m_buffers.end()) {
        return it->second.get();
    }
    return nullptr;
}

void ResourceManager::destroy_buffer(const std::string& name) {
    m_buffers.erase(name);
}

VertexArrayHandle* ResourceManager::create_vao(const std::string& name) {
    if (m_vaos.find(name) != m_vaos.end()) {
        LOG_WARN("VAO '{}' already exists", name);
        return m_vaos[name].get();
    }
    
    auto vao = std::make_unique<VertexArrayHandle>(name);
    VertexArrayHandle* ptr = vao.get();
    m_vaos[name] = std::move(vao);
    
    return ptr;
}

VertexArrayHandle* ResourceManager::get_vao(const std::string& name) {
    auto it = m_vaos.find(name);
    if (it != m_vaos.end()) {
        return it->second.get();
    }
    return nullptr;
}

void ResourceManager::destroy_vao(const std::string& name) {
    m_vaos.erase(name);
}

void ResourceManager::clear_all() {
    m_shaders.clear();
    m_textures.clear();
    m_framebuffers.clear();
    m_buffers.clear();
    m_vaos.clear();
    
    LOG_INFO("All resources cleared");
}

} // namespace Rendering