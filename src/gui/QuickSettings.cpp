#include "QuickSettings.h"
#include "renderer/Renderer.h"
#include <imgui.h>

QuickSettings::QuickSettings(Renderer* renderer)
    : m_renderer(renderer) {
}

void QuickSettings::show() {
    if (!m_isOpen) return;
    
    const float DISTANCE = 10.0f;
    static int corner = 1;  // Top-right
    ImGuiIO& io = ImGui::GetIO();
    
    ImVec2 window_pos = ImVec2(
        (corner & 1) ? io.DisplaySize.x - DISTANCE : DISTANCE,
        (corner & 2) ? io.DisplaySize.y - DISTANCE : DISTANCE
    );
    ImVec2 window_pos_pivot = ImVec2(
        (corner & 1) ? 1.0f : 0.0f,
        (corner & 2) ? 1.0f : 0.0f
    );
    
    ImGui::SetNextWindowPos(window_pos, ImGuiCond_Always, window_pos_pivot);
    ImGui::SetNextWindowBgAlpha(0.85f);
    
    if (ImGui::Begin("Quick Settings", &m_isOpen,
                     ImGuiWindowFlags_NoDecoration |
                     ImGuiWindowFlags_AlwaysAutoResize |
                     ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_NoFocusOnAppearing |
                     ImGuiWindowFlags_NoNav)) {
        
        ImGui::Text("Quick Access");
        ImGui::Separator();
        
        // Render mode
        const char* modes[] = {"Path Trace", "Lit", "Wireframe"};
        int mode = static_cast<int>(m_renderer->getRenderMode());
        if (ImGui::Combo("##mode", &mode, modes, 3)) {
            m_renderer->setRenderMode(static_cast<RenderMode>(mode));
        }
        
        // Grid toggle
        bool grid = m_renderer->getShowGrid();
        if (ImGui::Checkbox("Grid", &grid)) {
            m_renderer->setShowGrid(grid);
        }
        
        // Exposure
        float exposure = m_renderer->getExposure();
        if (ImGui::SliderFloat("Exposure", &exposure, 0.1f, 5.0f, "%.2f")) {
            m_renderer->setExposure(exposure);
        }
        
        ImGui::Separator();
        
        if (ImGui::BeginPopupContextWindow()) {
            if (ImGui::MenuItem("Top-left", nullptr, corner == 0)) corner = 0;
            if (ImGui::MenuItem("Top-right", nullptr, corner == 1)) corner = 1;
            if (ImGui::MenuItem("Bottom-left", nullptr, corner == 2)) corner = 2;
            if (ImGui::MenuItem("Bottom-right", nullptr, corner == 3)) corner = 3;
            ImGui::EndPopup();
        }
        
        ImGui::End();
    }
}