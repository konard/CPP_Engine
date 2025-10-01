#pragma once

#include "math/Vec2.h"
#include <memory>

class Editor;
class Scene;
class Renderer;

namespace MiniGPU {
    class CameraBase;
}

class Viewport {
public:
    Viewport(Editor& editor);
    ~Viewport();
    
    void show(Scene& scene, MiniGPU::CameraBase& camera, Renderer& renderer);
    void onResize(int width, int height);
    
    bool isFocused() const { return m_isFocused; }
    bool isHovered() const { return m_isHovered; }
    
    Vec2 getSize() const { return m_viewportSize; }

private:
    void handleInput(Scene& scene, MiniGPU::CameraBase& camera);
    void renderGizmos(Scene& scene, MiniGPU::CameraBase& camera);
    
    Editor& m_editor;
    
    Vec2 m_viewportSize{1280, 720};
    Vec2 m_viewportPos{0, 0};
    
    bool m_isFocused = false;
    bool m_isHovered = false;
};