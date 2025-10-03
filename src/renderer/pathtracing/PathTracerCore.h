
#pragma once

#include "math/Vec3.h"
#include <memory>
#include <vector>

class Shader;
class Scene;
namespace MiniGPU { class CameraBase; }

namespace PathTracing {

struct Tile;

struct PrimitiveData {
    Vec3 position;
    Vec3 scale;
    Vec3 color;
    float metalness;
    float roughness;
    float ior;
    Vec3 emission;
    int materialType;
};

class PathTracerCore {
public:
    PathTracerCore();
    ~PathTracerCore();
    
    void initialize(int width, int height);
    void resize(int width, int height);
    
    void trace(const Scene& scene, const MiniGPU::CameraBase& camera,
               int spp, int max_bounces, int frame_index);
    
    void trace_tile(const Scene& scene, const MiniGPU::CameraBase& camera,
                    const Tile& tile, int spp, int max_bounces, int frame_index);
    
    void update_scene(const Scene& scene);
    
    unsigned int get_radiance_texture() const;
    Shader* get_shader();
    
    void reload_shaders();
    
private:
    void load_shader();
    void create_resources();
    void create_fullscreen_quad();
    void cleanup_resources();
    
    void bind_uniforms(const MiniGPU::CameraBase& camera, 
                      int spp, int max_bounces, int frame_index);
    
    void render_fullscreen();
    void render_tile_region(const Tile& tile);
    
    std::shared_ptr<Shader> m_shader;
    
    unsigned int m_radiance_texture = 0;
    unsigned int m_fbo = 0;
    
    unsigned int m_quad_vao = 0;
    unsigned int m_quad_vbo = 0;
    
    std::vector<PrimitiveData> m_sphere_data;
    std::vector<PrimitiveData> m_plane_data;
    std::vector<PrimitiveData> m_cube_data;
    
    int m_width = 0;
    int m_height = 0;
};

} // namespace PathTracing