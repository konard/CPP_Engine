#pragma once

#include "math/Vec2.h"
#include "math/Vec3.h"
#include "math/Mat4.h"
#include <memory>
#include <vector>

class Shader;
class Scene;
namespace MiniGPU { class CameraBase; }
struct IntersectionData;

namespace PathTracing {

class PathTracerCore {
public:
    PathTracerCore();
    ~PathTracerCore();
    
    void initialize(int width, int height);
    void resize(int width, int height);
    
    // Main trace call
    void trace(const Scene& scene, const MiniGPU::CameraBase& camera,
               int spp, int max_bounces, int frame_index);
    
    // Output: HDR radiance buffer
    unsigned int get_radiance_texture() const { return m_radiance_texture; }
    
    // Shader reload
    void reload_shaders();
    
private:
    void create_resources();
    void cleanup_resources();
    
    void upload_scene_data(const Scene& scene);
    void upload_camera_data(const MiniGPU::CameraBase& camera);
    
    std::shared_ptr<Shader> m_shader;
    
    // Output buffer (HDR RGBA32F)
    unsigned int m_radiance_texture = 0;
    unsigned int m_radiance_fbo = 0;
    
    // Scene buffers (uploaded to shader as uniforms/UBOs)
    std::vector<IntersectionData> m_sphere_data;
    std::vector<IntersectionData> m_plane_data;
    std::vector<IntersectionData> m_cube_data;
    
    // Full-screen quad for fragment shader dispatch
    unsigned int m_quad_vao = 0;
    unsigned int m_quad_vbo = 0;
    
    int m_width = 0;
    int m_height = 0;
};

} // namespace PathTracing