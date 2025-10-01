#pragma once

class Editor;
class Scene;
class Renderer;

namespace MiniGPU {
    class CameraBase;
}

class ToolBar {
public:
    ToolBar(Editor& editor);
    ~ToolBar() = default;
    
    void show(Scene& scene, MiniGPU::CameraBase& camera, Renderer& renderer);

private:
    void showTransformTools();
    void showRenderSettings(Renderer& renderer);
    void showCameraControls(MiniGPU::CameraBase& camera);
    
    Editor& m_editor;
};