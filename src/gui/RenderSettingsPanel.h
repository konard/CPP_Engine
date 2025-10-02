#pragma once

class Renderer;

class RenderSettingsPanel {
public:
    explicit RenderSettingsPanel(Renderer* renderer);
    
    void show();
    
private:
    void showRenderModeSection();
    void showPathTracingSection();
    void showPostProcessSection();
    void showPerformanceSection();
    
    Renderer* m_renderer;
    
    // Post-process settings
    bool m_bloomEnabled = true;
    float m_bloomIntensity = 0.04f;
    float m_bloomThreshold = 1.0f;
    
    bool m_dofEnabled = false;
    float m_focusDistance = 10.0f;
    float m_aperture = 0.1f;
    
    bool m_autoExposureEnabled = true;
    
    // Performance settings
    bool m_denoiseEnabled = true;
    int m_denoiserType = 1;  // 0=None, 1=Spatial, 2=OIDN
    float m_resolutionScale = 1.0f;
};