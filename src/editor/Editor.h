#pragma once

#include <memory>
#include "math/Vec3.h"

class Window;
class Renderer;
class Scene;
class SelectionManager;
class TransformGizmo;
class GUI;

namespace MiniGPU {
    class CameraModule;
}

enum class ObjectType;

enum class EditorMode {
    Object,  // Default mode for object selection
    Edit,    // Edit mode with transform gizmo
    Play     // Game simulation mode
};

/**
 * @brief Main editor class
 * 
 * Integrates with CameraModule instead of owning a camera.
 */
class Editor {
public:
    Editor(Window& window, Renderer& renderer, Scene& scene, MiniGPU::CameraModule& camera_module);
    ~Editor();
    
    void update(float dt);
    void render();
    
    void onWindowResize(int width, int height);
    
    // Mode management
    EditorMode getMode() const { return m_mode; }
    void setMode(EditorMode mode);
    
    // Component access
    SelectionManager& getSelection() { return *m_selectionManager; }
    TransformGizmo& getGizmo() { return *m_transformGizmo; }
    Renderer& getRenderer();
    MiniGPU::CameraModule& getCameraModule() { return m_cameraModule; }
    
    // Gizmo control
    void activateGizmo();
    void deactivateGizmo();
    bool isGizmoActive() const { return m_gizmoActive; }
    
    // Object creation and manipulation
    void createPrimitive(ObjectType type);
    void deleteSelectedObject();
    void duplicateSelectedObject();
    void focusOnSelectedObject();

private:
    void initializeEditor();
    void updateEditor(float dt);
    void renderEditor();
    void processShortcuts();
    
    Vec3 generateRandomColor();
    
    Window& m_window;
    Renderer& m_renderer;
    Scene& m_scene;
    MiniGPU::CameraModule& m_cameraModule;  // Use camera module instead of owning camera
    
    std::unique_ptr<SelectionManager> m_selectionManager;
    std::unique_ptr<TransformGizmo> m_transformGizmo;
    std::unique_ptr<GUI> m_gui;
    
    EditorMode m_mode = EditorMode::Object;
    bool m_isViewportFocused = false;
    bool m_isViewportHovered = false;
    bool m_gizmoActive = false;
};