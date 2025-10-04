#include "renderer/pathtracing/PathTracerCore.h"
#include "renderer/pathtracing/TileScheduler.h"
#include "renderer/Shader.h"
#include "scene/Scene.h"
#include "scene/Object.h"
#include "scene/CameraBase.h"
#include "utils/ResourceManager.h"
#include "core/Logger.h"
#include <glad/glad.h>
#include <array>

namespace PathTracing {

namespace {
    constexpr std::array<float, 24> FULLSCREEN_QUAD_VERTICES = {
        -1.0f, -1.0f, 0.0f, 0.0f,
         1.0f, -1.0f, 1.0f, 0.0f,
         1.0f,  1.0f, 1.0f, 1.0f,
        -1.0f, -1.0f, 0.0f, 0.0f,
         1.0f,  1.0f, 1.0f, 1.0f,
        -1.0f,  1.0f, 0.0f, 1.0f
    };
    
    constexpr int MAX_PRIMITIVES = 64;
}

PathTracerCore::PathTracerCore() {
    create_fullscreen_quad();
    LOG_INFO("PathTracerCore V2 created with tile support");
}

PathTracerCore::~PathTracerCore() {
    cleanup_resources();
    
    if (m_quad_vao) {
        glDeleteVertexArrays(1, &m_quad_vao);
        glDeleteBuffers(1, &m_quad_vbo);
    }
}

void PathTracerCore::initialize(int width, int height) {
    m_width = width;
    m_height = height;
    
    load_shader();
    create_resources();
    
    LOG_INFO("PathTracerCore V2 initialized: {}x{}", width, height);
}

void PathTracerCore::resize(int width, int height) {
    cleanup_resources();
    m_width = width;
    m_height = height;
    create_resources();
}

void PathTracerCore::load_shader() {
    m_shader = Rendering::ResourceManager::instance().load_shader(
        "pathtracer_v2",
        "shaders/pathtracer_advanced.vert",
        "shaders/pathtracer_advanced.frag"
    );
    
    if (!m_shader || !m_shader->isValid()) {
        LOG_ERROR("Failed to load pathtracer shader");
    }
}

void PathTracerCore::create_resources() {
    while (glGetError() != GL_NO_ERROR);
    
    glGenTextures(1, &m_radiance_texture);
    glBindTexture(GL_TEXTURE_2D, m_radiance_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, m_width, m_height, 
                 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    
    std::vector<float> clear_data(m_width * m_height * 4, 0.0f);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, m_width, m_height,
                    GL_RGBA, GL_FLOAT, clear_data.data());
    
    glBindTexture(GL_TEXTURE_2D, 0);
    
    glGenFramebuffers(1, &m_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, 
                           GL_TEXTURE_2D, m_radiance_texture, 0);
    
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        LOG_ERROR("PathTracer framebuffer incomplete");
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void PathTracerCore::trace(const Scene& scene, const MiniGPU::CameraBase& camera,
                           int spp, int max_bounces, int frame_index) {
    if (!m_shader || !m_shader->isValid()) {
        return;
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glViewport(0, 0, m_width, m_height);
    
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);
    glBlendEquation(GL_FUNC_ADD);
    
    m_shader->use();
    
    bind_uniforms(camera, spp, max_bounces, frame_index);
    
    render_fullscreen();
    
    m_shader->unuse();
    
    glDisable(GL_BLEND);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void PathTracerCore::trace_tile(const Scene& scene, const MiniGPU::CameraBase& camera,
                                const Tile& tile, int spp, int max_bounces, 
                                int frame_index) {
    if (!m_shader || !m_shader->isValid()) {
        return;
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glViewport(tile.x, tile.y, tile.width, tile.height);
    glScissor(tile.x, tile.y, tile.width, tile.height);
    glEnable(GL_SCISSOR_TEST);
    
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);
    glBlendEquation(GL_FUNC_ADD);
    
    m_shader->use();
    
    bind_uniforms(camera, spp, max_bounces, frame_index);
    
    render_tile_region(tile);
    
    m_shader->unuse();
    
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void PathTracerCore::bind_uniforms(const MiniGPU::CameraBase& camera, 
                                   int spp, int max_bounces, int frame_index) {
    m_shader->setVec3("u_cameraPos", camera.get_position());
    m_shader->setMat4("u_cameraToWorld", camera.getCameraToWorld());
    m_shader->setMat4("u_invProjection", camera.getInverseProjection());
    
    m_shader->setInt("u_samplesPerPixel", spp);
    m_shader->setInt("u_maxBounces", max_bounces);
    m_shader->setInt("u_frameIndex", frame_index);
    m_shader->setVec2("u_resolution", Vec2(
        static_cast<float>(m_width),
        static_cast<float>(m_height)
    ));
    
    static int random_seed = 0;
    random_seed = (random_seed + 1) % 10000;
    m_shader->setInt("u_randomSeed", random_seed);
}

void PathTracerCore::render_fullscreen() {
    glBindVertexArray(m_quad_vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
}

void PathTracerCore::render_tile_region(const Tile& tile) {
    const float x_min = (2.0f * tile.x / m_width) - 1.0f;
    const float y_min = (2.0f * tile.y / m_height) - 1.0f;
    const float x_max = (2.0f * (tile.x + tile.width) / m_width) - 1.0f;
    const float y_max = (2.0f * (tile.y + tile.height) / m_height) - 1.0f;
    
    const std::array<float, 24> tile_vertices = {
        x_min, y_min, 0.0f, 0.0f,
        x_max, y_min, 1.0f, 0.0f,
        x_max, y_max, 1.0f, 1.0f,
        x_min, y_min, 0.0f, 0.0f,
        x_max, y_max, 1.0f, 1.0f,
        x_min, y_max, 0.0f, 1.0f
    };
    
    glBindBuffer(GL_ARRAY_BUFFER, m_quad_vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(tile_vertices), tile_vertices.data());
    
    glBindVertexArray(m_quad_vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    
    glBindBuffer(GL_ARRAY_BUFFER, m_quad_vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(FULLSCREEN_QUAD_VERTICES), 
                    FULLSCREEN_QUAD_VERTICES.data());
}

void PathTracerCore::update_scene(const Scene& scene) {
    m_sphere_data.clear();
    m_plane_data.clear();
    m_cube_data.clear();
    
    for (const auto& object : scene.getObjects()) {
        const auto& transform = object->getTransform();
        const Material& mat = object->getMaterial();
        
        PrimitiveData data;
        data.position = transform.position;
        data.scale = transform.scale;
        data.color = mat.color;
        data.metalness = mat.metalness;
        data.roughness = mat.roughness;
        data.ior = mat.ior;
        data.emission = mat.emission;
        data.materialType = static_cast<int>(mat.type);
        
        switch (object->getType()) {
            case ObjectType::Sphere:
                m_sphere_data.push_back(data);
                break;
            case ObjectType::Plane:
                m_plane_data.push_back(data);
                break;
            case ObjectType::Cube:
                m_cube_data.push_back(data);
                break;
        }
    }
    
    if (!m_shader || !m_shader->isValid()) return;
    
    m_shader->use();
    
    m_shader->setInt("u_numSpheres", static_cast<int>(m_sphere_data.size()));
    for (size_t i = 0; i < m_sphere_data.size() && i < MAX_PRIMITIVES; ++i) {
        const auto& s = m_sphere_data[i];
        std::string base = "u_spheres[" + std::to_string(i) + "]";
        
        m_shader->setVec3(base + ".center", s.position);
        m_shader->setFloat(base + ".radius", s.scale.x);
        m_shader->setVec3(base + ".mat.albedo", s.color);
        m_shader->setFloat(base + ".mat.metallic", s.metalness);
        m_shader->setFloat(base + ".mat.roughness", s.roughness);
        m_shader->setFloat(base + ".mat.ior", s.ior);
        m_shader->setVec3(base + ".mat.emission", s.emission);
        m_shader->setInt(base + ".mat.type", s.materialType);
    }
    
    m_shader->setInt("u_numPlanes", static_cast<int>(m_plane_data.size()));
    for (size_t i = 0; i < m_plane_data.size() && i < MAX_PRIMITIVES; ++i) {
        const auto& p = m_plane_data[i];
        std::string base = "u_planes[" + std::to_string(i) + "]";
        
        m_shader->setVec3(base + ".point", p.position);
        m_shader->setVec3(base + ".normal", Vec3{0, 1, 0});
        m_shader->setVec3(base + ".mat.albedo", p.color);
        m_shader->setFloat(base + ".mat.metallic", p.metalness);
        m_shader->setFloat(base + ".mat.roughness", p.roughness);
        m_shader->setFloat(base + ".mat.ior", p.ior);
        m_shader->setVec3(base + ".mat.emission", p.emission);
        m_shader->setInt(base + ".mat.type", p.materialType);
    }
    
    m_shader->setInt("u_numCubes", static_cast<int>(m_cube_data.size()));
    for (size_t i = 0; i < m_cube_data.size() && i < MAX_PRIMITIVES; ++i) {
        const auto& c = m_cube_data[i];
        std::string base = "u_cubes[" + std::to_string(i) + "]";
        
        m_shader->setVec3(base + ".center", c.position);
        m_shader->setVec3(base + ".size", c.scale);
        m_shader->setVec3(base + ".mat.albedo", c.color);
        m_shader->setFloat(base + ".mat.metallic", c.metalness);
        m_shader->setFloat(base + ".mat.roughness", c.roughness);
        m_shader->setFloat(base + ".mat.ior", c.ior);
        m_shader->setVec3(base + ".mat.emission", c.emission);
        m_shader->setInt(base + ".mat.type", c.materialType);
    }
    
    m_shader->unuse();
}

void PathTracerCore::reload_shaders() {
    Rendering::ResourceManager::instance().clear_shaders();
    load_shader();
}

unsigned int PathTracerCore::get_radiance_texture() const {
    return m_radiance_texture;
}

Shader* PathTracerCore::get_shader() {
    return m_shader.get();
}

void PathTracerCore::create_fullscreen_quad() {
    glGenVertexArrays(1, &m_quad_vao);
    glGenBuffers(1, &m_quad_vbo);
    
    glBindVertexArray(m_quad_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_quad_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(FULLSCREEN_QUAD_VERTICES), 
                 FULLSCREEN_QUAD_VERTICES.data(), GL_STATIC_DRAW);
    
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);
    
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), 
                         reinterpret_cast<void*>(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    
    glBindVertexArray(0);
}

void PathTracerCore::cleanup_resources() {
    if (m_radiance_texture) {
        glDeleteTextures(1, &m_radiance_texture);
        m_radiance_texture = 0;
    }
    
    if (m_fbo) {
        glDeleteFramebuffers(1, &m_fbo);
        m_fbo = 0;
    }
}

} // namespace PathTracing