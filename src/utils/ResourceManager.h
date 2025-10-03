#pragma once

#include "renderer/Shader.h"
#include "renderer/ResourceHandle.h"
#include <string>
#include <unordered_map>
#include <memory>
#include <optional>
#include <concepts>

namespace Rendering {

template<typename T>
concept Resource = requires(T t) {
    { t.valid() } -> std::convertible_to<bool>;
    { t.name() } -> std::convertible_to<std::string>;
};

class ResourceManager {
public:
    static ResourceManager& instance() {
        static ResourceManager inst;
        return inst;
    }

    // Shader management
    std::shared_ptr<Shader> load_shader(
        const std::string& name,
        const std::string& vert_path,
        const std::string& frag_path
    );
    
    std::shared_ptr<Shader> get_shader(const std::string& name);
    void clear_shaders();

    // Texture management
    TextureHandle* create_texture_2d(
        const std::string& name,
        int width,
        int height,
        GLenum internal_format,
        GLenum format,
        GLenum type
    );
    
    TextureHandle* get_texture(const std::string& name);
    void destroy_texture(const std::string& name);

    // Framebuffer management
    FramebufferHandle* create_framebuffer(const std::string& name);
    FramebufferHandle* get_framebuffer(const std::string& name);
    void destroy_framebuffer(const std::string& name);

    // Buffer management
    BufferHandle* create_buffer(
        const std::string& name,
        GLenum target = GL_ARRAY_BUFFER
    );
    
    BufferHandle* get_buffer(const std::string& name);
    void destroy_buffer(const std::string& name);

    // VAO management
    VertexArrayHandle* create_vao(const std::string& name);
    VertexArrayHandle* get_vao(const std::string& name);
    void destroy_vao(const std::string& name);

    // Clear all resources
    void clear_all();

    // Statistics
    [[nodiscard]] size_t shader_count() const { return m_shaders.size(); }
    [[nodiscard]] size_t texture_count() const { return m_textures.size(); }
    [[nodiscard]] size_t framebuffer_count() const { return m_framebuffers.size(); }

private:
    ResourceManager() = default;
    ~ResourceManager() = default;
    
    ResourceManager(const ResourceManager&) = delete;
    ResourceManager& operator=(const ResourceManager&) = delete;

    std::unordered_map<std::string, std::shared_ptr<Shader>> m_shaders;
    std::unordered_map<std::string, std::unique_ptr<TextureHandle>> m_textures;
    std::unordered_map<std::string, std::unique_ptr<FramebufferHandle>> m_framebuffers;
    std::unordered_map<std::string, std::unique_ptr<BufferHandle>> m_buffers;
    std::unordered_map<std::string, std::unique_ptr<VertexArrayHandle>> m_vaos;
};

} // namespace Rendering