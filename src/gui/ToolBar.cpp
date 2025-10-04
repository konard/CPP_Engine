#include "ToolBar.h"
#include "editor/Editor.h"
#include "editor/TransformGizmo.h"
#include "scene/Scene.h"
#include "scene/CameraBase.h"
#include "renderer/Renderer.h"

#include <imgui.h>

ToolBar::ToolBar(Editor& editor) : m_editor(editor) {
}

void ToolBar::show(Scene& scene, MiniGPU::CameraBase& camera, Renderer& renderer) {
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse;
    
    if (ImGui::Begin("ToolBar", nullptr, flags)) {
        showTransformTools();
        ImGui::SameLine();
        ImGui::TextDisabled(" | "); 
        ImGui::SameLine();
        
        showRenderSettings(renderer);
        ImGui::SameLine();
        ImGui::TextDisabled(" | "); 
        ImGui::SameLine();
        
        showCameraControls(camera);
    }
    ImGui::End();
}

void ToolBar::showTransformTools() {
    TransformGizmo& gizmo = m_editor.getGizmo();
    
    bool isTranslate = (gizmo.getMode() == GizmoMode::Translate);
    bool isRotate = (gizmo.getMode() == GizmoMode::Rotate);
    bool isScale = (gizmo.getMode() == GizmoMode::Scale);
    
    if (ImGui::Button("Move", ImVec2(50, 0)) || (ImGui::IsKeyPressed(ImGuiKey_W) && !ImGui::GetIO().WantTextInput)) {
        gizmo.setMode(GizmoMode::Translate);
    }
    if (isTranslate) {
        ImGui::GetWindowDrawList()->AddRect(
            ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
            IM_COL32(255, 165, 0, 255), 0.0f, 0, 2.0f);
    }
    
    ImGui::SameLine();
    if (ImGui::Button("Rotate", ImVec2(50, 0)) || (ImGui::IsKeyPressed(ImGuiKey_E) && !ImGui::GetIO().WantTextInput)) {
        gizmo.setMode(GizmoMode::Rotate);
    }
    if (isRotate) {
        ImGui::GetWindowDrawList()->AddRect(
            ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
            IM_COL32(255, 165, 0, 255), 0.0f, 0, 2.0f);
    }
    
    ImGui::SameLine();
    if (ImGui::Button("Scale", ImVec2(50, 0)) || (ImGui::IsKeyPressed(ImGuiKey_R) && !ImGui::GetIO().WantTextInput)) {
        gizmo.setMode(GizmoMode::Scale);
    }
    if (isScale) {
        ImGui::GetWindowDrawList()->AddRect(
            ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
            IM_COL32(255, 165, 0, 255), 0.0f, 0, 2.0f);
    }
    
    ImGui::SameLine();
    bool isWorld = (gizmo.getSpace() == GizmoSpace::World);
    const char* spaceText = isWorld ? "World" : "Local";
    if (ImGui::Button(spaceText, ImVec2(50, 0))) {
        gizmo.setSpace(isWorld ? GizmoSpace::Local : GizmoSpace::World);
    }
    
    ImGui::SameLine();
    bool snapEnabled = gizmo.isSnapEnabled();
    if (ImGui::Checkbox("Snap", &snapEnabled)) {
        gizmo.setSnap(snapEnabled);
    }
    
    if (snapEnabled) {
        ImGui::SameLine();
        float snapValue = gizmo.getSnapValue();
        ImGui::SetNextItemWidth(60);
        if (ImGui::DragFloat("##SnapValue", &snapValue, 0.1f, 0.1f, 10.0f, "%.1f")) {
            gizmo.setSnapValue(snapValue);
        }
    }
}

void ToolBar::showRenderSettings(Renderer& renderer) {
    int spp = renderer.getSamplesPerPixel();
    ImGui::SetNextItemWidth(80);
    if (ImGui::DragInt("SPP", &spp, 1, 1, 64)) {
        renderer.setSamplesPerFrame(spp);
    }
    
    ImGui::SameLine();
    
    int bounces = renderer.getMaxBounces();
    ImGui::SetNextItemWidth(80);
    if (ImGui::DragInt("Bounces", &bounces, 1, 1, 16)) {
        renderer.setMaxBounces(bounces);
    }
    
    ImGui::SameLine();
    if (ImGui::Button("Fast")) {
        renderer.setSamplesPerPixel(4);
        renderer.setMaxBounces(4);
    }
    ImGui::SameLine();
    if (ImGui::Button("Quality")) {
        renderer.setSamplesPerPixel(32);
        renderer.setMaxBounces(12);
    }

    float exposure = renderer.getExposure();
    if (ImGui::SliderFloat("Exposure", &exposure, 0.1f, 5.0f)) {
        renderer.setExposure(exposure);
    }
    
    bool useACES = renderer.isACESToneMapEnabled();
    if (ImGui::Checkbox("ACES Tone Map", &useACES)) {
        renderer.setACESToneMap(useACES);
    }
}

void ToolBar::showCameraControls(MiniGPU::CameraBase& camera) {
    if (ImGui::Button("Reset Camera")) {
        camera.reset();
    }
    
    ImGui::SameLine();
    
    float fov = camera.settings().fov;
    ImGui::SetNextItemWidth(80);
    if (ImGui::DragFloat("FOV", &fov, 1.0f, 10.0f, 120.0f, "%.0f°")) {
        camera.settings().fov = fov;
    }
}