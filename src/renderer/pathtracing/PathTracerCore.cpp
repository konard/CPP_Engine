#include "renderer/pathtracing/PathTracerCore.h"
#include "renderer/Shader.h"
#include "scene/Scene.h"
#include "scene/Object.h"
#include "scene/CameraBase.h"
#include "utils/ResourceManager.h"
#include "core/Logger.h"
#include "core/Time.h"
#include <glad/glad.h>
#include <array>

namespace PathTracing {

PathTracerCore::PathTracerCore() {
    create_fullscreen_quad();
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
    
    load_shader();
    create_resources();
    
    LOG_INFO("PathTracerCore initialized: {}x{}", width, height);
}

void PathTracerCore::resize(int width, int height) {
    cleanup_resources();
    m_width = width;
    m_height = height;
    create_resources();
}

void PathTracerCore::load_shader() {
    m_shader = ResourceManager::instance().loadShader(
        "pathtracer_advanced",
        "shaders/pathtracer_advanced.vert",
        "shaders/pathtracer_advanced.frag"
    );
}

void PathTracerCore::create_resources() {
    // HDR radiance output (RGBA32F for high dynamic range)
    glGenTextures(1, &m_radiance_texture);
    glBindTexture(GL_TEXTURE_2D, m_radiance_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, m_width, m_height, 
                 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);
    
    // Framebuffer for rendering
    glGenFramebuffers(1, &m_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, 
                           GL_TEXTURE_2D, m_radiance_texture, 0);
    
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        LOG_ERROR("PathTracer framebuffer incomplete");
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    
    LOG_DEBUG("Created radiance texture: {}x{}", m_width, m_height);
}

void PathTracerCore::update_scene(const Scene& scene) {
    m_sphere_data.clear();
    m_plane_data.clear();
    m_cube_data.clear();
    
    // Extract geometry from scene objects
    for (const auto& object : scene.getObjects()) {
        const auto& transform = object->getTransform();
        Vec3 position = transform.position;  
        Vec3 scale = transform.scale;       
        
        // Determine primitive type
        ObjectType type = object->getType(); 
        const Material& mat = object->getMaterial();
        
        if (type == ObjectType::Sphere) {
            SphereData sphere;
            sphere.center = position;
            sphere.radius = scale.x;
            sphere.color = mat.color;            
            sphere.metalness = mat.metalness;    
            sphere.roughness = mat.roughness;    
            sphere.ior = mat.ior;                 
            sphere.emission = mat.emission;       
            sphere.materialType = static_cast<int>(mat.type);
            m_sphere_data.push_back(sphere);
        }
        else if (type == ObjectType::Plane) {
            PlaneData plane;
            plane.position = position;
            plane.normal = Vec3{0.0f, 1.0f, 0.0f};
            plane.color = mat.color;            
            plane.metalness = mat.metalness;   
            plane.roughness = mat.roughness;    
            plane.emission = mat.emission;      
            plane.materialType = static_cast<int>(mat.type);
            m_plane_data.push_back(plane);
        }
        else if (type == ObjectType::Cube) {
            CubeData cube;
            cube.position = position;
            cube.scale = scale;
            cube.color = mat.color;             
            cube.metalness = mat.metalness;    
            cube.roughness = mat.roughness;     
            cube.ior = mat.ior;               
            cube.emission = mat.emission;     
            cube.materialType = static_cast<int>(mat.type);
            m_cube_data.push_back(cube);
        }
    }
    
    LOG_DEBUG("Scene updated: {} spheres, {} planes, {} cubes", 
              m_sphere_data.size(), m_plane_data.size(), m_cube_data.size());
}


void PathTracerCore::trace(const Scene& scene, 
                           const MiniGPU::CameraBase& camera,
                           int spp, 
                           int max_bounces,
                           int frame_index) {
    if (!m_shader || !m_shader->isValid()) {
        LOG_ERROR("PathTracer shader invalid");
        return;
    }
    
    if (m_width <= 0 || m_height <= 0) {
        LOG_ERROR("PathTracer invalid dimensions: {}x{}", m_width, m_height);
        return;
    }
    
    if (m_quad_vao == 0) {
        LOG_ERROR("PathTracer quad VAO not initialized");
        return;
    }
    
    if (m_fbo == 0) {
        LOG_ERROR("PathTracer FBO not initialized");
        return;
    }
    
    if (m_radiance_texture == 0) {
        LOG_ERROR("PathTracer radiance texture not initialized");
        return;
    }
    
    GLenum fbo_status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (fbo_status != GL_FRAMEBUFFER_COMPLETE) {
        LOG_ERROR("PathTracer FBO incomplete: {}", fbo_status);
        return;
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glViewport(0, 0, m_width, m_height);
    
    m_shader->use();
    
    upload_camera_uniforms(camera);
    upload_scene_uniforms();
    
    m_shader->setInt("u_samplesPerPixel", spp);
    m_shader->setInt("u_maxBounces", max_bounces);
    m_shader->setInt("u_frameIndex", frame_index);
    m_shader->setVec2("u_resolution", Vec2{
        static_cast<float>(m_width), 
        static_cast<float>(m_height)
    });
    
    float time = Time::time();
    m_shader->setFloat("u_time", time);
    m_shader->setInt("u_randomSeed", frame_index);
    
    GLint current_vao = 0;
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &current_vao);
    
    glBindVertexArray(m_quad_vao);
    
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &current_vao);
    if (current_vao != static_cast<GLint>(m_quad_vao)) {
        LOG_ERROR("Failed to bind quad VAO");
        glBindVertexArray(0);
        m_shader->unuse();
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        return;
    }
    
    glDrawArrays(GL_TRIANGLES, 0, 6);
    
    GLenum error = glGetError();
    if (error != GL_NO_ERROR) {
        LOG_ERROR("OpenGL error in PathTracer::trace: {}", error);
    }
    
    glBindVertexArray(0);
    m_shader->unuse();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void PathTracerCore::upload_camera_uniforms(const MiniGPU::CameraBase& camera) {
    m_shader->setVec3("u_cameraPos", camera.get_position()); 
    m_shader->setMat4("u_cameraToWorld", camera.getCameraToWorld());
    m_shader->setMat4("u_invProjection", camera.getInverseProjection());
    
    // Camera parameters
    m_shader->setFloat("u_fov", camera.getFOV());
    m_shader->setFloat("u_near", camera.getNear());
    m_shader->setFloat("u_far", camera.getFar());
}

void PathTracerCore::upload_scene_uniforms() {
    // Upload spheres
    m_shader->setInt("u_numSpheres", static_cast<int>(m_sphere_data.size()));
    
    for (size_t i = 0; i < m_sphere_data.size() && i < 64; ++i) {
        const auto& s = m_sphere_data[i];
        std::string base = "u_spheres[" + std::to_string(i) + "]";
        
        m_shader->setVec3(base + ".center", s.center);
        m_shader->setFloat(base + ".radius", s.radius);
        m_shader->setVec3(base + ".mat.albedo", s.color);
        m_shader->setFloat(base + ".mat.metallic", s.metalness);
        m_shader->setFloat(base + ".mat.roughness", s.roughness);
        m_shader->setFloat(base + ".mat.ior", s.ior);
        m_shader->setVec3(base + ".mat.emission", s.emission);
        m_shader->setInt(base + ".mat.type", s.materialType);
    }
    
    // Upload planes
    m_shader->setInt("u_numPlanes", static_cast<int>(m_plane_data.size()));
    
    for (size_t i = 0; i < m_plane_data.size() && i < 64; ++i) {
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
    
    // Upload cubes
    m_shader->setInt("u_numCubes", static_cast<int>(m_cube_data.size()));
    
    for (size_t i = 0; i < m_cube_data.size() && i < 64; ++i) {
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
}

void PathTracerCore::reload_shaders() {
    ResourceManager::instance().clearShaders();
    load_shader();
    LOG_INFO("PathTracer shaders reloaded");
}

unsigned int PathTracerCore::get_radiance_texture() const {
    return m_radiance_texture;
}

Shader* PathTracerCore::get_shader() {
    return m_shader.get();
}

void PathTracerCore::create_fullscreen_quad() {
    constexpr std::array<float, 24> quad_vertices = {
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
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad_vertices), 
                 quad_vertices.data(), GL_STATIC_DRAW);
    
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);
    
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), 
                         (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    
    glBindVertexArray(0);
}

void PathTracerCore::cleanup_resources() {
    if (m_radiance_texture) glDeleteTextures(1, &m_radiance_texture);
    if (m_fbo) glDeleteFramebuffers(1, &m_fbo);
    
    m_radiance_texture = 0;
    m_fbo = 0;
}

} // namespace PathTracing