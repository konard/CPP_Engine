#pragma once

#include <imgui.h>

class Renderer;

class RenderSettingsPanel {
public:
    RenderSettingsPanel(Renderer& renderer);
    ~RenderSettingsPanel() = default;
    
    void render();
    
private:
    void renderQualitySection();
    void renderPathTracingSection();
    void renderOptimizationSection();
    void renderPostProcessSection();
    void renderPerformanceSection();
    void renderDebugSection();
    
    Renderer& m_renderer;
    
    bool m_showAdvanced = false;
    bool m_showDebugStats = true;
};