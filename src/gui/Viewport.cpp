#include "Viewport.h"
#include "editor/Editor.h"
#include "editor/SelectionManager.h"
#include "editor/TransformGizmo.h"
#include "scene/Scene.h"
#include "scene/CameraBase.h"
#include "renderer/Renderer.h"
#include "debug/RenderDebugger.h"
#include "core/Input.h"
#include "core/Logger.h"

#include <imgui.h>
#include <ImGuizmo.h>
#include <GLFW/glfw3.h>

Viewport::Viewport(Editor& editor) : m_editor(editor) {
}

Viewport::~Viewport() = default;

void Viewport::show(Scene& scene, MiniGPU::CameraBase& camera, Renderer& renderer) {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    
    if (ImGui::Begin("Viewport")) {
        m_isFocused = ImGui::IsWindowFocused();
        m_isHovered = ImGui::IsWindowHovered();
        
        ImVec2 viewportSize = ImGui::GetContentRegionAvail();
        if (viewportSize.x > 0 && viewportSize.y > 0) {
            constexpr float SIZE_TOLERANCE = 1.0f;
            float dx = std::abs(viewportSize.x - m_viewportSize.x);
            float dy = std::abs(viewportSize.y - m_viewportSize.y);
            
            if (dx > SIZE_TOLERANCE || dy > SIZE_TOLERANCE) {
                m_viewportSize = Vec2{viewportSize.x, viewportSize.y};
                renderer.setViewportSize(
                    static_cast<int>(viewportSize.x), 
                    static_cast<int>(viewportSize.y)
                );
            }
            
            ImVec2 viewportPos = ImGui::GetCursorScreenPos();
            m_viewportPos = Vec2{viewportPos.x, viewportPos.y};
            
            if (m_isFocused || m_isHovered) {
                handleInput(scene, camera);
            }
            
            unsigned int displayTexture = renderer.getDisplayTexture();

            #ifdef _DEBUG
            static int frame_counter = 0;
            if (frame_counter++ % 60 == 0) {  // Каждые 60 кадров
                LOG_DEBUG("[VIEWPORT] Displaying texture ID: {}", displayTexture);
                debug::RenderDebugger::check_texture(displayTexture, "Viewport_Display");
            }
            #endif
            
            ImGui::Image(
                reinterpret_cast<void*>(static_cast<intptr_t>(displayTexture)), 
                ImVec2(m_viewportSize.x, m_viewportSize.y),
                ImVec2(0, 1), ImVec2(1, 0)
            );
            
            if (m_isFocused) {
                renderGizmos(scene, camera);
            }
        }
    }
    ImGui::End();
    ImGui::PopStyleVar();
}

void Viewport::onResize(int width, int height) {
    // Handled in show() method
}

void Viewport::handleInput(Scene& scene, MiniGPU::CameraBase& camera) {
    ImGuiIO& io = ImGui::GetIO();
    
    if (io.WantCaptureMouse) {
        return;
    }
    
    ImVec2 mousePos = ImGui::GetMousePos();
    Vec2 viewportMousePos = Vec2{mousePos.x - m_viewportPos.x, mousePos.y - m_viewportPos.y};
    
    bool mouseInViewport = viewportMousePos.x >= 0 && viewportMousePos.y >= 0 && 
                           viewportMousePos.x < m_viewportSize.x && viewportMousePos.y < m_viewportSize.y;
                           
    if (!mouseInViewport) {
        return;
    }
    
    if (Input::isMouseButtonPressed(GLFW_MOUSE_BUTTON_LEFT) || 
        Input::isMouseButtonDoubleClicked(GLFW_MOUSE_BUTTON_LEFT)) {
        
        if (Input::isMouseButtonDoubleClicked(GLFW_MOUSE_BUTTON_LEFT)) {
            LOG_INFO("Viewport: Double click detected at ({}, {})", viewportMousePos.x, viewportMousePos.y);
        } else {
            LOG_INFO("Viewport: Single click detected at ({}, {})", viewportMousePos.x, viewportMousePos.y);
        }
        
        if (!ImGuizmo::IsOver()) {
            m_editor.getSelection().handleMousePicking(viewportMousePos, camera);
        }
    }
}

void Viewport::renderGizmos(Scene& scene, MiniGPU::CameraBase& camera) {
    ImGuizmo::SetOrthographic(false);
    ImGuizmo::SetDrawlist();
    ImGuizmo::SetRect(m_viewportPos.x, m_viewportPos.y, m_viewportSize.x, m_viewportSize.y);
    
    if (m_editor.getSelection().hasSelection()) {
        Object* selectedObject = m_editor.getSelection().getSelectedObject();
        if (selectedObject) {
            m_editor.getGizmo().update(*selectedObject, camera);
        }
    }
}