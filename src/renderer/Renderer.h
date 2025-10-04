#pragma once

#include "math/Vec2.h"
#include <memory>

namespace MiniGPU {
    class CameraBase;
}

class Scene;
class Object;
class ResourceManager;

namespace PathTracing {
    class PathTracingPipeline;
}

enum class RenderMode {
    Wireframe,
    Unlit,
    Lit,
    PathTracing,
    Normals
};

class Renderer {
public:
    Renderer();
    ~Renderer();
    
    void initialize(int width, int height);
    void resize(int width, int height);
    void render(const Scene& scene, const MiniGPU::CameraBase& camera);
    void clear();
    
    unsigned int getOutputTexture() const;
    void resetAccumulation();
    
    // Viewport
    void setViewportSize(int width, int height) { resize(width, height); }
    Vec2 getViewportSize() const { return Vec2(static_cast<float>(m_width), static_cast<float>(m_height)); }
    unsigned int getDisplayTexture() const { return getOutputTexture(); }
    
    // Performance metrics
    float getFPS() const { return m_fps; }
    int getFrameCount() const { return m_frame_count; }
    int getDrawCalls() const { return m_draw_calls; }
    float getRenderTime() const;
    float getDenoiseTime() const;
    
    // Render mode
    void setRenderMode(RenderMode mode) { m_render_mode = mode; }
    RenderMode getRenderMode() const { return m_render_mode; }
    
    // Grid
    void setShowGrid(bool show) { m_show_grid = show; }
    bool getShowGrid() const { return m_show_grid; }
    
    // Quality settings
    void setSamplesPerFrame(int samples);

    void setSamplesPerPixel(int samples) { setSamplesPerFrame(samples); }

    // Additional stubs for GUI compatibility
    void setQuality(int quality) { (void)quality; }
    int getQuality() const { return 2; } // Medium

    bool isTileRenderingEnabled() const { return false; }
    void setTileRendering(bool enable) { (void)enable; }

    bool isTemporalAccumulationEnabled() const { return true; }
    void setTemporalAccumulation(bool enable) { (void)enable; }

    bool isFP16BuffersEnabled() const { return true; }
    void setFP16Buffers(bool enable) { setUseFP16(enable); }

    struct RenderStats {
        int active_tiles = 0;
        float avg_variance = 0.0f;
        float convergence = 0.0f;
    };

    RenderStats getRenderStats() const {
        RenderStats stats;
        stats.convergence = static_cast<float>(getAccumulatedFrames()) / 64.0f;
        return stats;
    }

    void setMaxBounces(int bounces);
    void setUseFP16(bool enable);
    
    int getSamplesPerPixel() const { return m_samples_per_pixel; }
    int getMaxBounces() const { return m_max_bounces; }
    
    // Accumulation
    int getAccumulatedFrames() const;
    int getAccumulatedSamples() const { return getAccumulatedFrames(); }
    
    // Denoising
    void setDenoise(bool enable);
    bool isDenoiseEnabled() const;
    bool hasOIDN() const;
    
    // Adaptive sampling
    void setAdaptiveSampling(bool enable);
    bool isAdaptiveSamplingEnabled() const;
    
    // Auto exposure
    void setAutoExposure(bool enable);
    bool isAutoExposureEnabled() const;
    
    // Post-processing
    void setACESToneMap(bool enable) { m_aces_tonemap = enable; }
    bool isACESToneMapEnabled() const { return m_aces_tonemap; }
    
    void setBloom(bool enable);
    bool isBloomEnabled() const { return m_bloom_enabled; }
    void setBloomIntensity(float intensity) { m_bloom_intensity = intensity; }
    float getBloomIntensity() const { return m_bloom_intensity; }
    void setBloomThreshold(float threshold) { m_bloom_threshold = threshold; }
    float getBloomThreshold() const { return m_bloom_threshold; }
    
    void setDOF(bool enable);
    bool isDOFEnabled() const { return m_dof_enabled; }
    void setFocusDistance(float distance);
    float getFocusDistance() const { return m_focus_distance; }
    void setAperture(float aperture);
    float getAperture() const { return m_aperture; }
    
    void setChromaticAberration(bool enable);
    bool isChromaticAberrationEnabled() const { return m_chromatic_aberration; }
    
    void setVignette(bool enable);
    bool isVignetteEnabled() const { return m_vignette_enabled; }
    
    void setExposure(float exposure);
    float getExposure() const { return m_exposure; }
    
    // Selection/Picking (for editor)
    void renderSelectionOutline(const Object& object, const MiniGPU::CameraBase& camera);
    void renderHoverOutline(const Object& object, const MiniGPU::CameraBase& camera);
    
    // Debug
    void reloadShaders();
    
    ResourceManager* getResourceManager() const { return m_resource_manager.get(); }

private:
    void update_fps();

private:
    std::unique_ptr<PathTracing::PathTracingPipeline> m_pipeline;
    std::unique_ptr<ResourceManager> m_resource_manager;
    
    int m_width = 0;
    int m_height = 0;
    int m_frame_count = 0;
    int m_draw_calls = 0;
    
    // Performance
    float m_fps = 60.0f;
    float m_frame_times[60] = {};
    int m_frame_time_index = 0;
    
    // Render settings
    RenderMode m_render_mode = RenderMode::Lit;
    bool m_show_grid = true;
    int m_samples_per_pixel = 32;
    int m_max_bounces = 8;
    
    // Post-processing settings
    bool m_aces_tonemap = true;
    bool m_bloom_enabled = false;
    bool m_dof_enabled = false;
    bool m_chromatic_aberration = false;
    bool m_vignette_enabled = false;
    
    float m_exposure = 1.0f;
    float m_bloom_intensity = 0.5f;
    float m_bloom_threshold = 1.0f;
    float m_focus_distance = 10.0f;
    float m_aperture = 0.1f;
};