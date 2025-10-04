#pragma once

class Renderer;

class RenderSettingsPanel {
public:
    RenderSettingsPanel(Renderer& renderer);
    ~RenderSettingsPanel() = default;
    
    void render();
    
private:
    void renderQualitySection();
    void renderOptimizationSection();
    void renderPostProcessSection();
    
    Renderer& m_renderer;
    bool m_showAdvanced = false;
};