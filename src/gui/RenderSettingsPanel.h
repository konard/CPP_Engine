#pragma once

class Renderer;

namespace MiniGPU {
    class CameraBase;
}

class RenderSettingsPanel {
public:
    RenderSettingsPanel() = default;
    ~RenderSettingsPanel() = default;
    
    void show(Renderer& renderer, MiniGPU::CameraBase& camera);
    
private:
    void show_quality_presets(Renderer& renderer);
    void show_advanced_settings(Renderer& renderer);
    void show_post_process_settings(Renderer& renderer);
    void show_viewport_modes(Renderer& renderer);
};