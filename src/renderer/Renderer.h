#pragma once

#include "Shader.h"
#include "math/Vec2.h"
#include "math/Vec3.h"
#include "scene/CameraBase.h"
#include "renderer/pathtracing/PathTracingPipeline.h"
#include <memory>

class Scene;
class Object;

enum class RenderMode {
    PathTracing,
    Wireframe,
    Normals,
    Depth,
    Lit
};

class Renderer {
public:
    Renderer();
    ~Renderer();
    
    void render(const Scene& scene, const MiniGPU::CameraBase& camera);
    void clear();
    void reloadShaders();
    
    void setViewportSize(int width, int height);
    Vec2 getViewportSize() const { return m_viewportSize; }
    
    void setRenderMode(RenderMode mode);
    RenderMode getRenderMode() const { return m_renderMode; }
    
    void setSamplesPerPixel(int spp);
    void setMaxBounces(int bounces);
    int getSamplesPerPixel() const;
    int getMaxBounces() const;
    
    void setExposure(float exposure);
    float getExposure() const;
    void setACESToneMap(bool enable);
    bool isACESToneMapEnabled() const;
    
    float getFPS() const { return m_fps; }
    int getDrawCalls() const { return m_drawCalls; }
    int getAccumulatedSamples() const;
    
    void renderSelectionOutline(const Object& object, const MiniGPU::CameraBase& camera);
    void renderHoverOutline(const Object& object, const MiniGPU::CameraBase& camera);
    
    unsigned int getDisplayTexture() const;
    
    void resetAccumulation();
    
    void setShowGrid(bool show) { m_showGrid = show; }
    bool getShowGrid() const { return m_showGrid; }
    
    // V2 additions
    const PathTracing::RenderStats& getRenderStats() const;
    
    void setQuality(PathTracing::Quality quality);
    PathTracing::Quality getQuality() const;
    
    void setTileRendering(bool enable);
    bool isTileRenderingEnabled() const;
    
    void setAdaptiveSampling(bool enable);
    bool isAdaptiveSamplingEnabled() const;
    
    void setTemporalAccumulation(bool enable);
    bool isTemporalAccumulationEnabled() const;
    
    void setFP16Buffers(bool enable);
    bool isFP16BuffersEnabled() const;
    
    void setBloom(bool enable);
    bool isBloomEnabled() const;
    float getBloomIntensity() const;
    void setBloomIntensity(float intensity);
    float getBloomThreshold() const;
    void setBloomThreshold(float threshold);
    
    void setDOF(bool enable);
    bool isDOFEnabled() const;
    float getFocusDistance() const;
    void setFocusDistance(float distance);
    float getAperture() const;
    void setAperture(float aperture);
    
    void setAutoExposure(bool enable);
    bool isAutoExposureEnabled() const;
    
    void setVignette(bool enable);
    bool isVignetteEnabled() const;
    
    void setChromaticAberration(bool enable);
    bool isChromaticAberrationEnabled() const;

    void setDenoise(bool enable);
    bool isDenoiseEnabled() const;
    bool hasOIDN() const;
    
    // struct MemoryStats {
    //     float texture_memory_mb = 0.0f;
    //     float buffer_memory_mb = 0.0f;
    //     float total_memory_mb = 0.0f;
    // };

private:
    void loadShaders();
    void createGrid();
    void createDisplayTexture();
    void renderWireframeMode(const Scene& scene, const MiniGPU::CameraBase& camera);
    void renderNormalsMode(const Scene& scene, const MiniGPU::CameraBase& camera);
    void renderGrid(const MiniGPU::CameraBase& camera);
    void renderSelectionOutlineInternal(const Object& object, const MiniGPU::CameraBase& camera, const Vec3& color);
    void updateStats();
    void renderObjectWireframe(const Object& object);
    void renderSphereWireframe();
    void renderCubeWireframe();
    void renderPlaneWireframe();
    
    std::shared_ptr<Shader> m_wireframeShader;
    std::shared_ptr<Shader> m_gridShader;
    std::shared_ptr<Shader> m_outlineShader;
    
    std::unique_ptr<PathTracing::PathTracingPipeline> m_pt_pipeline;
    
    RenderMode m_renderMode = RenderMode::PathTracing;
    Vec2 m_viewportSize{1280, 720};
    
    unsigned int m_gridVAO = 0;
    unsigned int m_gridVBO = 0;
    unsigned int m_gridIBO = 0;
    int m_gridIndexCount = 0;
    
    unsigned int m_displayTexture = 0;
    unsigned int m_displayFramebuffer = 0;
    
    bool m_showGrid = true;
    
    float m_fps = 0.0f;
    int m_drawCalls = 0;

    unsigned int m_sphereWireVAO = 0;
    unsigned int m_sphereWireVBO = 0;
    unsigned int m_sphereWireIBO = 0;
    int m_sphereWireIndexCount = 0;
    
    unsigned int m_cubeWireVAO = 0;
    unsigned int m_cubeWireVBO = 0;
    unsigned int m_cubeWireIBO = 0;
    
    unsigned int m_planeWireVAO = 0;
    unsigned int m_planeWireVBO = 0;
    int m_planeWireVertexCount = 0;
    
    void createWireframeGeometry();
};