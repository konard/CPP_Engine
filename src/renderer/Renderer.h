#pragma once

#include <memory>

namespace MiniGPU {
    class CameraBase;
}

class Scene;
class ResourceManager;

namespace PathTracing {
    class PathTracingPipeline;
}

class Renderer {
public:
    Renderer();
    ~Renderer();
    
    void initialize(int width, int height);
    void resize(int width, int height);
    void render(const Scene& scene, const MiniGPU::CameraBase& camera);
    
    unsigned int getOutputTexture() const;
    void resetAccumulation();
    
    // Quality settings
    void setSamplesPerFrame(int samples);
    void setMaxBounces(int bounces);
    void setUseFP16(bool enable);
    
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
    
    // Performance
    int getAccumulatedFrames() const;
    float getRenderTime() const;
    float getDenoiseTime() const;
    int getFrameCount() const { return m_frame_count; }
    
    // Debug
    void reloadShaders();
    
    ResourceManager* getResourceManager() const { return m_resource_manager.get(); }

private:
    std::unique_ptr<PathTracing::PathTracingPipeline> m_pipeline;
    std::unique_ptr<ResourceManager> m_resource_manager;
    
    int m_width = 0;
    int m_height = 0;
    int m_frame_count = 0;
    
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