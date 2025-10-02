#include "RenderSettingsPanel.h"
#include "renderer/Renderer.h"
#include "scene/CameraBase.h"
#include <imgui.h>

void RenderSettingsPanel::show(Renderer& renderer, MiniGPU::CameraBase& camera) {
    ImGui::Begin("Render Settings");
    
    show_viewport_modes(renderer);
    ImGui::Separator();
    
    show_quality_presets(renderer);
    ImGui::Separator();
    
    show_advanced_settings(renderer);
    ImGui::Separator();
    
    show_post_process_settings(renderer);
    
    // Stats
    ImGui::Separator();
    ImGui::Text("Stats:");
    ImGui::BulletText("Samples: %d", renderer.getAccumulatedSamples());
    ImGui::BulletText("FPS: %.1f", renderer.getFPS());
    
    if (ImGui::Button("Reset Accumulation")) {
        renderer.resetAccumulation();
    }
    
    ImGui::End();
}

void RenderSettingsPanel::show_viewport_modes(Renderer& renderer) {
    ImGui::Text("Viewport Mode");
    
    const char* modes[] = {"Path Tracing (HQ)", "Lit", "Wireframe", "Normals", "Depth"};
    int current_mode = static_cast<int>(renderer.getRenderMode());
    
    if (ImGui::Combo("##ViewportMode", &current_mode, modes, 5)) {
        renderer.setRenderMode(static_cast<RenderMode>(current_mode));
    }
}

void RenderSettingsPanel::show_quality_presets(Renderer& renderer) {
    ImGui::Text("Quality Presets");
    
    if (ImGui::Button("Preview (Fast)", ImVec2(120, 0))) {
        renderer.setSamplesPerPixel(4);
        renderer.setMaxBounces(4);
    }
    ImGui::SameLine();
    
    if (ImGui::Button("Interactive", ImVec2(120, 0))) {
        renderer.setSamplesPerPixel(16);
        renderer.setMaxBounces(8);
    }
    ImGui::SameLine();
    
    if (ImGui::Button("Final (Slow)", ImVec2(120, 0))) {
        renderer.setSamplesPerPixel(128);
        renderer.setMaxBounces(12);
    }
}

void RenderSettingsPanel::show_advanced_settings(Renderer& renderer) {
    if (ImGui::CollapsingHeader("Advanced Settings")) {
        int spp = renderer.getSamplesPerPixel();
        if (ImGui::SliderInt("Target SPP", &spp, 1, 256)) {
            renderer.setSamplesPerPixel(spp);
        }
        
        int bounces = renderer.getMaxBounces();
        if (ImGui::SliderInt("Max Bounces", &bounces, 1, 16)) {
            renderer.setMaxBounces(bounces);
        }
    }
}

void RenderSettingsPanel::show_post_process_settings(Renderer& renderer) {
    if (ImGui::CollapsingHeader("Post-Processing")) {
        float exposure = renderer.getExposure();
        if (ImGui::SliderFloat("Exposure", &exposure, 0.1f, 5.0f)) {
            renderer.setExposure(exposure);
        }
        
        bool aces = renderer.isACESToneMapEnabled();
        if (ImGui::Checkbox("ACES Tonemap", &aces)) {
            renderer.setACESToneMap(aces);
        }
        
        // TODO: Add bloom, DOF, auto-exposure controls
    }
}