#pragma once

#include "core/modules/Module.h"
#include <memory>

class Editor;
class Window;
class Renderer;
class Scene;

namespace MiniGPU {

class CameraModule;

/**
 * @brief Editor module
 * 
 * Manages editor lifecycle and GUI.
 * Integrates with CameraModule for viewport controls.
 */
class EditorModule : public Module {
public:
    EditorModule(Window& window, Renderer& renderer, Scene& scene, CameraModule& camera_module);
    ~EditorModule() override;

    bool initialize() override;
    void shutdown() override;
    void update(float dt) override;

    void render();
    void on_window_resize(int width, int height);
    
    Editor* editor() const { return m_editor.get(); }

private:
    Window& m_window;
    Renderer& m_renderer;
    Scene& m_scene;
    CameraModule& m_camera_module;
    
    std::unique_ptr<Editor> m_editor;
};

} // namespace MiniGPU