#pragma once

namespace MiniGPU {
    class CoreModule;
    class RenderingModule;
    class SceneModule;
    class CameraModule;
    class EditorModule;
}

class FileWatcher;

class Application {
public:
    Application();
    ~Application();
    
    void run();
    
    static Application* getInstance() { return s_instance; }

private:
    void init_modules();
    void main_loop();
    void shutdown();
    
    MiniGPU::CoreModule* m_core = nullptr;
    MiniGPU::RenderingModule* m_rendering = nullptr;
    MiniGPU::SceneModule* m_scene_module = nullptr;
    MiniGPU::CameraModule* m_camera_module = nullptr;  
    MiniGPU::EditorModule* m_editor = nullptr;
    
    FileWatcher* m_file_watcher = nullptr;
    
    bool m_running = true;
    float m_last_frame_time = 0.0f;
    
    static Application* s_instance;
};