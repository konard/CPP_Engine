#pragma once

#include <vector>
#include <string>

class Renderer;
class Scene;

namespace MiniGPU {
    class CameraBase;
}

struct ProfileEntry {
    std::string name;
    float time_ms;
    int depth;
};

class DeveloperPanel {
public:
    explicit DeveloperPanel(Renderer* renderer);
    
    void show(Scene& scene, MiniGPU::CameraBase& camera);
    
    void begin_profile(const std::string& name);
    void end_profile();
    
private:
    void show_framebuffer_viewer();
    void show_renderer_stats();
    void show_opengl_state();
    void show_performance_profiler();
    void show_memory_usage();
    void show_shader_inspector();
    
    void draw_texture_preview(unsigned int texture_id, 
                             const char* label,
                             int width, int height,
                             bool is_depth = false);
    
    void query_opengl_state();
    
    Renderer* m_renderer;
    Scene* m_scene;
    MiniGPU::CameraBase* m_camera;
    
    float m_previewScale = 0.25f;
    bool m_showColorAttachments = true;
    bool m_showDepthAttachments = true;
    bool m_autoRefresh = true;
    
    std::vector<ProfileEntry> m_profileData;
    int m_currentDepth = 0;
    float m_lastFrameTime = 0.0f;
    
    struct GLState {
        bool depth_test = false;
        bool blend = false;
        bool cull_face = false;
        bool scissor_test = false;
        int viewport[4] = {0, 0, 0, 0};
        int active_texture = 0;
        int bound_vao = 0;
        int bound_fbo = 0;
        int polygon_mode[2] = {0, 0};
    } m_glState;
    
    struct MemoryStats {
        size_t textures_bytes = 0;
        size_t buffers_bytes = 0;
        size_t total_bytes = 0;
        int texture_count = 0;
        int buffer_count = 0;
    } m_memoryStats;
};