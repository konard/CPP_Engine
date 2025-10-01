#include "editor/Editor.h"
#include "editor/SelectionManager.h"
#include "editor/TransformGizmo.h"
#include "modules/CameraModule.h"  
#include "scene/CameraBase.h"      
#include "core/Window.h"
#include "core/Logger.h"
#include "core/Input.h"
#include "renderer/Renderer.h"
#include "scene/Scene.h"
#include "gui/GUI.h"
#include "utils/Random.h"

#include <GLFW/glfw3.h>

Editor::Editor(Window& window, Renderer& renderer, Scene& scene, MiniGPU::CameraModule& camera_module)
    : m_window(window), m_renderer(renderer), m_scene(scene), m_cameraModule(camera_module) {
    initializeEditor();
}

Editor::~Editor() = default;

void Editor::initializeEditor() {
    m_selectionManager = std::make_unique<SelectionManager>(m_scene);
    m_transformGizmo = std::make_unique<TransformGizmo>();
    
    // Set focus callback for selection manager
    m_selectionManager->setObjectFocusCallback(
        [this](const Vec3& position, float radius) {
            m_cameraModule.focus_on_point(position, radius);
        }
    );
    
    // Set gizmo activation callback
    m_selectionManager->setGizmoActivateCallback(
        [this]() {
            m_gizmoActive = true;
            LOG_INFO("Transform gizmo activated");
        }
    );
    
    m_gui = std::make_unique<GUI>(m_window, *this);
    
    LOG_INFO("Editor initialized with CameraModule");
}

void Editor::update(float dt) {
    m_isViewportFocused = m_gui->isViewportFocused();
    m_isViewportHovered = m_gui->isViewportHovered();
    
    // Set viewport focus for camera module
    m_cameraModule.set_viewport_focused(m_isViewportFocused);
    
    updateEditor(dt);
    processShortcuts();
}

void Editor::render() {
    renderEditor();
}

void Editor::updateEditor(float dt) {
    m_selectionManager->update();
    
    if (m_selectionManager->hasSelection()) {
        Object* selectedObject = m_selectionManager->getSelectedObject();
        if (selectedObject) {
            auto* camera = m_cameraModule.get_active_camera();
            if (camera) {
                m_transformGizmo->update(*selectedObject, *camera);
            }
        }
    }
    
    auto* camera = m_cameraModule.get_active_camera();
    if (camera) {
        m_gui->update(m_scene, *camera, m_renderer);
    }
}

void Editor::renderEditor() {
    auto* camera = m_cameraModule.get_active_camera();
    if (!camera) return;
    
    m_renderer.render(m_scene, *camera);
    
    if (m_selectionManager->hasSelection() && (m_gizmoActive || m_mode == EditorMode::Edit)) {
        Object* selectedObject = m_selectionManager->getSelectedObject();
        if (selectedObject) {
            m_transformGizmo->render(m_renderer, *camera);
        }
    }
    
    m_selectionManager->renderSelection(m_renderer, *camera);
    
    m_gui->render();
}

void Editor::onWindowResize(int width, int height) {
    m_gui->onWindowResize(width, height);
}

void Editor::processShortcuts() {
    if (!m_isViewportFocused) {
        return;
    }
    
    bool ctrlPressed = Input::isKeyHeld(GLFW_KEY_LEFT_CONTROL) || Input::isKeyHeld(GLFW_KEY_RIGHT_CONTROL);
    bool shiftPressed = Input::isKeyHeld(GLFW_KEY_LEFT_SHIFT) || Input::isKeyHeld(GLFW_KEY_RIGHT_SHIFT);
    
    // Transform tool shortcuts
    if (Input::isKeyPressed(GLFW_KEY_W)) {
        m_transformGizmo->setMode(GizmoMode::Translate);
    }
    else if (Input::isKeyPressed(GLFW_KEY_E)) {
        m_transformGizmo->setMode(GizmoMode::Rotate);
    }
    else if (Input::isKeyPressed(GLFW_KEY_R)) {
        m_transformGizmo->setMode(GizmoMode::Scale);
    }
    
    // Coordinate space toggle
    if (Input::isKeyPressed(GLFW_KEY_T)) {
        GizmoSpace space = m_transformGizmo->getSpace();
        m_transformGizmo->setSpace(space == GizmoSpace::World ? GizmoSpace::Local : GizmoSpace::World);
    }
    
    // Delete selected object
    if (Input::isKeyPressed(GLFW_KEY_DELETE)) {
        deleteSelectedObject();
    }
    
    // Duplicate selected object
    if (ctrlPressed && Input::isKeyPressed(GLFW_KEY_D)) {
        duplicateSelectedObject();
    }
    
    // Focus on selected object (F key)
    if (Input::isKeyPressed(GLFW_KEY_F) && !ctrlPressed) {
        focusOnSelectedObject();
    }
    
    // Editor mode shortcuts
    if (Input::isKeyPressed(GLFW_KEY_1)) {
        setMode(EditorMode::Object);
    }
    else if (Input::isKeyPressed(GLFW_KEY_2)) {
        setMode(EditorMode::Edit);
    }
    else if (Input::isKeyPressed(GLFW_KEY_3)) {
        setMode(EditorMode::Play);
    }
}

void Editor::setMode(EditorMode mode) {
    if (m_mode == mode) return;
    
    m_mode = mode;
    
    if (mode == EditorMode::Edit) {
        m_gizmoActive = true;
    }
    
    LOG_INFO("Editor mode set to {}", 
             mode == EditorMode::Object ? "Object" : 
             (mode == EditorMode::Edit ? "Edit" : "Play"));
}

void Editor::activateGizmo() {
    m_gizmoActive = true;
}

void Editor::deactivateGizmo() {
    m_gizmoActive = false;
}

void Editor::createPrimitive(ObjectType type) {
    std::string name;
    std::unique_ptr<Object> object;
    
    int objectCount = m_scene.getObjectCount();
    
    switch (type) {
        case ObjectType::Sphere:
            name = "Sphere_" + std::to_string(objectCount);
            object = std::make_unique<Object>(name, type);
            object->getTransform().position = {0, 1, 0};
            object->getTransform().scale = {1, 1, 1};
            object->getMaterial().color = generateRandomColor();
            object->getMaterial().type = MaterialType::Diffuse;
            break;
            
        case ObjectType::Cube:
            name = "Cube_" + std::to_string(objectCount);
            object = std::make_unique<Object>(name, type);
            object->getTransform().position = {0, 0.5f, 0};
            object->getTransform().scale = {1, 1, 1};
            object->getMaterial().color = generateRandomColor();
            object->getMaterial().type = MaterialType::Diffuse;
            break;
            
        case ObjectType::Plane:
            name = "Plane_" + std::to_string(objectCount);
            object = std::make_unique<Object>(name, type);
            object->getTransform().position = {0, 0, 0};
            object->getTransform().scale = {10, 1, 10};
            object->getMaterial().color = Vec3{0.8f, 0.8f, 0.8f};
            object->getMaterial().type = MaterialType::Diffuse;
            break;
            
        default:
            LOG_ERROR("Unknown primitive type");
            return;
    }
    
    // Place in front of camera
    auto* camera = m_cameraModule.get_active_camera();
    if (camera) {
        Vec3 cameraPos = camera->get_position();
        Vec3 cameraDir = camera->get_forward();
        Vec3 placementPos = cameraPos + cameraDir * 5.0f;
        
        if (type != ObjectType::Plane) {
            object->getTransform().position = placementPos;
        }
    }
    
    Object* rawPtr = object.get();
    m_scene.addObject(std::move(object));
    m_selectionManager->selectObject(rawPtr);
    m_gizmoActive = true;
    
    LOG_INFO("Created {} primitive '{}'", 
             type == ObjectType::Sphere ? "Sphere" : 
             (type == ObjectType::Cube ? "Cube" : "Plane"), 
             name);
}

void Editor::deleteSelectedObject() {
    if (!m_selectionManager->hasSelection()) {
        return;
    }
    
    Object* selectedObject = m_selectionManager->getSelectedObject();
    if (!selectedObject) {
        return;
    }
    
    std::string objectName = selectedObject->getName();
    int index = m_scene.getObjectIndex(selectedObject);
    
    if (index >= 0) {
        m_selectionManager->deselectAll();
        m_scene.removeObject(index);
        LOG_INFO("Deleted object '{}'", objectName);
    }
}

void Editor::duplicateSelectedObject() {
    if (!m_selectionManager->hasSelection()) {
        return;
    }
    
    Object* selectedObject = m_selectionManager->getSelectedObject();
    if (!selectedObject) {
        return;
    }
    
    std::string newName = selectedObject->getName() + "_Copy";
    std::unique_ptr<Object> newObject = std::make_unique<Object>(newName, selectedObject->getType());
    
    newObject->getTransform() = selectedObject->getTransform();
    newObject->getTransform().position.x += 2.0f;
    newObject->getMaterial() = selectedObject->getMaterial();
    
    Object* rawPtr = newObject.get();
    m_scene.addObject(std::move(newObject));
    m_selectionManager->selectObject(rawPtr);
    
    LOG_INFO("Duplicated object '{}' to '{}'", selectedObject->getName(), newName);
}

void Editor::focusOnSelectedObject() {
    if (!m_selectionManager->hasSelection()) {
        return;
    }
    
    Object* selectedObject = m_selectionManager->getSelectedObject();
    if (!selectedObject) {
        return;
    }
    
    const Vec3& position = selectedObject->getTransform().position;
    float radius = selectedObject->getTransform().scale.x;
    
    m_cameraModule.focus_on_point(position, radius * 2.5f);
    LOG_INFO("Focused camera on object '{}'", selectedObject->getName());
}

Vec3 Editor::generateRandomColor() {
    float h = Random::uniform(0.0f, 360.0f);
    float s = Random::uniform(0.5f, 0.9f);
    float v = Random::uniform(0.7f, 1.0f);
    
    float c = v * s;
    float x = c * (1 - std::abs(std::fmod(h / 60.0f, 2) - 1));
    float m = v - c;
    
    float r, g, b;
    if (h < 60) {
        r = c; g = x; b = 0;
    } else if (h < 120) {
        r = x; g = c; b = 0;
    } else if (h < 180) {
        r = 0; g = c; b = x;
    } else if (h < 240) {
        r = 0; g = x; b = c;
    } else if (h < 300) {
        r = x; g = 0; b = c;
    } else {
        r = c; g = 0; b = x;
    }
    
    return Vec3{r + m, g + m, b + m};
}

Renderer& Editor::getRenderer() {
    return m_renderer;
}