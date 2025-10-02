#pragma once

#include "math/Vec3.h"
#include <memory>
#include <vector>

class Shader;
class Scene;
namespace MiniGPU { class CameraBase; }

namespace PathTracing {

class PathTracerCore {
public:
    PathTracerCore();
    ~PathTracerCore();
    
    void initialize(int width, int height);
    void resize(int width, int height);
    
    // Update scene geometry (convert Scene to GPU-friendly format)
    void update_scene(const Scene& scene);
    
    // Main ray tracing pass
    void trace(const Scene& scene, 
              const MiniGPU::CameraBase& camera,
              int spp, 
              int max_bounces,
              int frame_index);
    
    // Reload shaders (for live editing)
    void reload_shaders();
    
    // Output
    unsigned int get_radiance_texture() const;
    
    // Shader access (for material/lighting upload)
    Shader* get_shader();
    
private:
    // GPU-friendly primitive data structures
    struct SphereData {
        Vec3 center;
        float radius;
        Vec3 color;
        float metalness;
        float roughness;
        float ior;
        Vec3 emission;
        int materialType;
    };
    
    struct PlaneData {
        Vec3 position;
        Vec3 normal;
        Vec3 color;
        float metalness;
        float roughness;
        Vec3 emission;
        int materialType;
    };
    
    struct CubeData {
        Vec3 position;
        Vec3 scale;
        Vec3 color;
        float metalness;
        float roughness;
        float ior;
        Vec3 emission;
        int materialType;
    };
    
    void load_shader();
    void create_resources();
    void cleanup_resources();
    void create_fullscreen_quad();
    
    void upload_camera_uniforms(const MiniGPU::CameraBase& camera);
    void upload_scene_uniforms();
    
    std::shared_ptr<Shader> m_shader;
    
    // Textures and framebuffers
    unsigned int m_radiance_texture = 0;
    unsigned int m_fbo = 0;
    
    // Fullscreen quad
    unsigned int m_quad_vao = 0;
    unsigned int m_quad_vbo = 0;
    
    // Scene data (CPU-side for upload to GPU)
    std::vector<SphereData> m_sphere_data;
    std::vector<PlaneData> m_plane_data;
    std::vector<CubeData> m_cube_data;
    
    int m_width = 0;
    int m_height = 0;
};

} // namespace PathTracing