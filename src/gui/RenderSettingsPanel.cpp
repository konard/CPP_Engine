#include "gui/RenderSettingsPanel.h"
#include "renderer/Renderer.h"
#include <imgui.h>

RenderSettingsPanel::RenderSettingsPanel(Renderer& renderer)
    : m_renderer(renderer) {
}

void RenderSettingsPanel::render() {
    ImGui::Begin("Render Settings", nullptr);
    
    if (ImGui::CollapsingHeader("Quality Settings", ImGuiTreeNodeFlags_DefaultOpen)) {
        renderQualitySection();
    }
    
    if (ImGui::CollapsingHeader("Optimization", ImGuiTreeNodeFlags_DefaultOpen)) {
        renderOptimizationSection();
    }
    
    if (ImGui::CollapsingHeader("Post Processing")) {
        renderPostProcessSection();
    }
    
    ImGui::Separator();
    ImGui::Checkbox("Show Advanced Settings", &m_showAdvanced);
    
    ImGui::End();
}

void RenderSettingsPanel::renderQualitySection() {
    // Minimal implementation - just show basic controls
    int spp = m_renderer.getSamplesPerPixel();
    if (ImGui::SliderInt("Samples Per Pixel", &spp, 1, 128)) {
        m_renderer.setSamplesPerFrame(spp);
    }
    
    int bounces = m_renderer.getMaxBounces();
    if (ImGui::SliderInt("Max Bounces", &bounces, 1, 16)) {
        m_renderer.setMaxBounces(bounces);
    }
}

void RenderSettingsPanel::renderOptimizationSection() {
    bool adaptive = m_renderer.isAdaptiveSamplingEnabled();
    if (ImGui::Checkbox("Adaptive Sampling", &adaptive)) {
        m_renderer.setAdaptiveSampling(adaptive);
    }
    
    bool fp16 = m_renderer.isFP16BuffersEnabled();
    if (ImGui::Checkbox("FP16 Buffers", &fp16)) {
        m_renderer.setFP16Buffers(fp16);
    }
}

void RenderSettingsPanel::renderPostProcessSection() {
    bool aces = m_renderer.isACESToneMapEnabled();
    if (ImGui::Checkbox("ACES Tonemapping", &aces)) {
        m_renderer.setACESToneMap(aces);
    }
    
    float exposure = m_renderer.getExposure();
    if (ImGui::SliderFloat("Exposure", &exposure, 0.1f, 10.0f)) {
        m_renderer.setExposure(exposure);
    }
    
    bool bloom = m_renderer.isBloomEnabled();
    if (ImGui::Checkbox("Bloom", &bloom)) {
        m_renderer.setBloom(bloom);
    }
    
    bool dof = m_renderer.isDOFEnabled();
    if (ImGui::Checkbox("Depth of Field", &dof)) {
        m_renderer.setDOF(dof);
    }
    
    bool denoise = m_renderer.isDenoiseEnabled();
    if (ImGui::Checkbox("Denoising", &denoise)) {
        m_renderer.setDenoise(denoise);
    }
}