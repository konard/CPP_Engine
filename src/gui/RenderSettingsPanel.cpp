#include "gui/RenderSettingsPanel.h"
#include "renderer/Renderer.h"
#include <imgui.h>

RenderSettingsPanel::RenderSettingsPanel(Renderer* renderer)
    : m_renderer(renderer) {
}

void RenderSettingsPanel::show() {
    ImGui::Begin("Render Settings");
    
    if (ImGui::CollapsingHeader("Render Mode", ImGuiTreeNodeFlags_DefaultOpen)) {
        showRenderModeSection();
    }
    
    if (ImGui::CollapsingHeader("Path Tracing", ImGuiTreeNodeFlags_DefaultOpen)) {
        showPathTracingSection();
    }
    
    if (ImGui::CollapsingHeader("Post Processing", ImGuiTreeNodeFlags_DefaultOpen)) {
        showPostProcessSection();
    }
    
    if (ImGui::CollapsingHeader("Performance", ImGuiTreeNodeFlags_DefaultOpen)) {
        showPerformanceSection();
    }
    
    ImGui::End();
}

void RenderSettingsPanel::showRenderModeSection() {
    const char* modes[] = {"Path Tracing (HQ)", "Lit (Default)", "Wireframe", "Normals", "Depth"};
    int currentMode = static_cast<int>(m_renderer->getRenderMode());
    
    if (ImGui::Combo("Mode", &currentMode, modes, IM_ARRAYSIZE(modes))) {
        m_renderer->setRenderMode(static_cast<RenderMode>(currentMode));
    }
    
    ImGui::Spacing();
    
    bool showGrid = m_renderer->getShowGrid();
    if (ImGui::Checkbox("Show Grid", &showGrid)) {
        m_renderer->setShowGrid(showGrid);
    }
}

void RenderSettingsPanel::showPathTracingSection() {
    // Quality presets
    ImGui::Text("Quality Preset");
    
    const char* presets[] = {"Preview (Fast)", "Interactive", "Final (Slow)"};
    static int selectedPreset = 1;
    
    if (ImGui::Combo("##preset", &selectedPreset, presets, IM_ARRAYSIZE(presets))) {
        switch (selectedPreset) {
            case 0: // Preview
                m_renderer->setSamplesPerPixel(8);
                m_renderer->setMaxBounces(4);
                break;
            case 1: // Interactive
                m_renderer->setSamplesPerPixel(32);
                m_renderer->setMaxBounces(8);
                break;
            case 2: // Final
                m_renderer->setSamplesPerPixel(128);
                m_renderer->setMaxBounces(16);
                break;
        }
    }
    
    ImGui::Separator();
    
    // Samples per pixel
    int spp = m_renderer->getSamplesPerPixel();
    if (ImGui::SliderInt("Target SPP", &spp, 1, 256)) {
        m_renderer->setSamplesPerPixel(spp);
    }
    
    // Max bounces
    int bounces = m_renderer->getMaxBounces();
    if (ImGui::SliderInt("Max Bounces", &bounces, 1, 32)) {
        m_renderer->setMaxBounces(bounces);
    }
    
    ImGui::Spacing();
    
    // Accumulation info
    int accumulated = m_renderer->getAccumulatedSamples();
    ImGui::Text("Accumulated: %d / %d samples", accumulated, spp);
    
    if (ImGui::Button("Reset Accumulation", ImVec2(-1, 0))) {
        m_renderer->resetAccumulation();
    }
    
    ImGui::Spacing();
    ImGui::TextColored(ImVec4(0.5f, 0.7f, 1.0f, 1.0f), 
                      "Tip: Higher values = cleaner image but slower");
}

void RenderSettingsPanel::showPostProcessSection() {
    // Tonemapping
    ImGui::Text("Tonemapping");
    
    bool acesTonemap = m_renderer->isACESToneMapEnabled();
    if (ImGui::Checkbox("ACES Filmic", &acesTonemap)) {
        m_renderer->setACESToneMap(acesTonemap);
    }
    
    ImGui::SameLine();
    ImGui::TextDisabled("(?)");
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Film-like tonemapping curve\nSimilar to Unreal Engine");
    }
    
    // Exposure
    float exposure = m_renderer->getExposure();
    if (ImGui::SliderFloat("Exposure", &exposure, 0.1f, 10.0f, "%.2f")) {
        m_renderer->setExposure(exposure);
    }
    
    ImGui::Separator();
    
    // Bloom
    ImGui::Text("Bloom");
    if (ImGui::Checkbox("Enable Bloom", &m_bloomEnabled)) {
        // TODO: pass to renderer
    }
    
    if (m_bloomEnabled) {
        ImGui::Indent();
        ImGui::SliderFloat("Intensity##bloom", &m_bloomIntensity, 0.0f, 1.0f);
        ImGui::SliderFloat("Threshold##bloom", &m_bloomThreshold, 0.0f, 5.0f);
        ImGui::Unindent();
    }
    
    ImGui::Separator();
    
    // DOF
    ImGui::Text("Depth of Field");
    if (ImGui::Checkbox("Enable DOF", &m_dofEnabled)) {
        // TODO: pass to renderer
    }
    
    if (m_dofEnabled) {
        ImGui::Indent();
        ImGui::SliderFloat("Focus Distance", &m_focusDistance, 0.1f, 100.0f);
        ImGui::SliderFloat("Aperture", &m_aperture, 0.01f, 5.0f);
        ImGui::Unindent();
    }
    
    ImGui::Separator();
    
    // Auto-exposure
    ImGui::Checkbox("Auto Exposure", &m_autoExposureEnabled);
}

void RenderSettingsPanel::showPerformanceSection() {
    // Stats
    ImGui::Text("FPS: %.1f (%.2f ms)", m_renderer->getFPS(), 1000.0f / m_renderer->getFPS());
    ImGui::Text("Draw Calls: %d", m_renderer->getDrawCalls());
    
    ImGui::Separator();
    
    // Denoising
    ImGui::Text("Denoising");
    if (ImGui::Checkbox("Enable Denoise", &m_denoiseEnabled)) {
        // TODO: pass to renderer
    }
    
    ImGui::SameLine();
    ImGui::TextDisabled("(?)");
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Spatial denoising for low sample counts\nDisabled automatically after 64 samples");
    }
    
    const char* denoisers[] = {"None", "Spatial (Fast)", "Intel OIDN (HQ)"};
    ImGui::Combo("Denoiser", &m_denoiserType, denoisers, IM_ARRAYSIZE(denoisers));
    
    ImGui::Spacing();
    
    // Viewport resolution scale
    ImGui::Text("Resolution Scale");
    if (ImGui::SliderFloat("##resScale", &m_resolutionScale, 0.25f, 2.0f, "%.2fx")) {
        // TODO: notify renderer to resize
    }
    
    if (m_resolutionScale < 1.0f) {
        ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.2f, 1.0f), 
                          "Lower resolution = faster rendering");
    }
}