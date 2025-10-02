#include "PathTracerCore.h"
#include "renderer/Shader.h"
#include "scene/Scene.h"
#include "scene/Object.h"
#include "scene/CameraBase.h"
#include "utils/ResourceManager.h"
#include "core/Logger.h"
#include "core/Time.h"
#include <glad/glad.h>

namespace PathTracing {

PathTracerCore::PathTracerCore() {
    // Create fullscreen quad
    float quad_vertices[] = {
        -1.0f, -1.0f, 0.0f, 0.0f,
         1.0f, -1.0f, 1.0f, 0.0f,
         1.0f,  1.0f, 1.0f, 1.0f,
        -1.0f, -1.0f, 0.0f, 0.0f,
         1.0f,  1.0f, 1.0f, 1.0f,
        -1.0f,  1.0f, 0.0f, 1.0f
    };
    
    glGenVertexArrays(1, &m_quad_vao);
    glGenBuffers(1, &m_quad_vbo);
    glBindVertexArray(m_quad_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_quad_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad_vertices), quad_vertices, GL_STATIC_DRAW);
    
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    
    glBindVertexArray(0);
    
    LOG_INFO("PathTracerCore created");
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
    
    m_shader = ResourceManager::instance().loadShader(
        "pathtracer_advanced",
        "shaders/pathtracer_advanced.vert",
        "shaders/pathtracer_advanced.frag"
    );
    
    create_resources();
    
    LOG_INFO("PathTracerCore initialized: {}x{}", width, height);
}

void PathTracerCore::resize(int width, int height) {
    cleanup_resources();
    m_width = width;
    m_height = height;
    create_resources();
}

void PathTracerCore::create_resources() {
    // HDR radiance output (RGBA32F)
    glGenTextures(1, &m_radiance_texture);
    glBindTexture(GL_TEXTURE_2D, m_radiance_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, m_width, m_height, 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    
    glGenFramebuffers(1, &m_radiance_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_radiance_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_radiance_texture, 0);
    
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        LOG_ERROR("PathTracerCore FBO incomplete");
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void PathTracerCore::cleanup_resources() {
    if (m_radiance_texture) {
        glDeleteTextures(1, &m_radiance_texture);
        m_radiance_texture = 0;
    }
    if (m_radiance_fbo) {
        glDeleteFramebuffers(1, &m_radiance_fbo);
        m_radiance_fbo = 0;
    }
}

void PathTracerCore::trace(const Scene& scene, const MiniGPU::CameraBase& camera,
                          int spp, int max_bounces, int frame_index) {
    if (!m_shader || !m_shader->isValid()) {
        LOG_ERROR("PathTracer shader invalid");
        return;
    }
    
    // Bind output FBO
    glBindFramebuffer(GL_FRAMEBUFFER, m_radiance_fbo);
    glClearColor(0, 0, 0, 0);
    glClear(GL_COLOR_BUFFER_BIT);
    
    m_shader->use();
    
    // Upload camera data
    upload_camera_data(camera);
    
    // Upload rendering parameters
    m_shader->setInt("u_maxBounces", max_bounces);
    m_shader->setInt("u_samplesPerPixel", spp);
    m_shader->setInt("u_frameIndex", frame_index);
    
    // Upload scene data
    upload_scene_data(scene);
    
    // Render fullscreen quad
    glBindVertexArray(m_quad_vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    
    m_shader->unuse();
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void PathTracerCore::upload_camera_data(const MiniGPU::CameraBase& camera) {
    m_shader->setVec3("u_cameraPos", camera.get_position());
    m_shader->setVec3("u_cameraDir", camera.get_forward());
    m_shader->setVec3("u_cameraUp", camera.get_up());
    m_shader->setVec3("u_cameraRight", camera.get_right());
    m_shader->setFloat("u_fov", camera.settings().fov);
    m_shader->setVec2("u_resolution", Vec2{static_cast<float>(m_width), static_cast<float>(m_height)});
}

void PathTracerCore::upload_scene_data(const Scene& scene) {
    // Collect scene primitives
    m_sphere_data.clear();
    m_plane_data.clear();
    m_cube_data.clear();
    
    const auto& objects = scene.getObjects();
    
    for (const auto& obj : objects) {
        if (!obj->isVisible()) continue;
        
        IntersectionData data;
        obj->getIntersectionData(data);
        
        switch (obj->getType()) {
            case ObjectType::Sphere:
                m_sphere_data.push_back(data);
                break;
            case ObjectType::Plane:
                m_plane_data.push_back(data);
                break;
            case ObjectType::Cube:
                m_cube_data.push_back(data);
                break;
            default:
                break;
        }
    }
    
    // Upload to shader (using uniform arrays)
    for (size_t i = 0; i < m_sphere_data.size() && i < 64; i++) {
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
    
    for (size_t i = 0; i < m_plane_data.size() && i < 64; i++) {
        const auto& p = m_plane_data[i];
        std::string base = "u_planes[" + std::to_string(i) + "]";
        
        m_shader->setVec3(base + ".point", p.position);
        m_shader->setVec3(base + ".normal", p.normal);
        m_shader->setVec3(base + ".mat.albedo", p.color);
        m_shader->setFloat(base + ".mat.metallic", p.metalness);
        m_shader->setFloat(base + ".mat.roughness", p.roughness);
        m_shader->setVec3(base + ".mat.emission", p.emission);
        m_shader->setInt(base + ".mat.type", p.materialType);
    }
    
    for (size_t i = 0; i < m_cube_data.size() && i < 64; i++) {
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
    
    m_shader->setInt("u_numSpheres", static_cast<int>(m_sphere_data.size()));
    m_shader->setInt("u_numPlanes", static_cast<int>(m_plane_data.size()));
    m_shader->setInt("u_numCubes", static_cast<int>(m_cube_data.size()));
}

void PathTracerCore::reload_shaders() {
    ResourceManager::instance().clearShaders();
    m_shader = ResourceManager::instance().loadShader(
        "pathtracer_advanced",
        "shaders/pathtracer_advanced.vert",
        "shaders/pathtracer_advanced.frag"
    );
    LOG_INFO("PathTracer shaders reloaded");
}

} // namespace PathTracing