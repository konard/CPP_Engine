#pragma once

#include "Shader.h"
#include "math/Vec2.h"
#include "math/Vec3.h"
#include "scene/CameraBase.h"
#include <memory>

class Scene;
class Object;
namespace PathTracing { class PathTracingPipeline; }

enum class RenderMode {
    PathTracing,   // Full quality path tracing (progressive)
    Wireframe,     // Debug wireframe
    Normals,       // Visualize normals
    Depth,         // Depth buffer visualization
    Lit            // Final with post-process (default)
};

class Renderer {
public:
    Renderer();
    ~Renderer();
    
    // Main render call
    void render(const Scene& scene, const MiniGPU::CameraBase& camera);
    void clear();
    void reloadShaders();
    
    // Viewport
    void setViewportSize(int width, int height);
    Vec2 getViewportSize() const { return m_viewportSize; }
    
    // Render mode
    void setRenderMode(RenderMode mode);
    RenderMode getRenderMode() const { return m_renderMode; }
    
    // Path tracing settings
    void setSamplesPerPixel(int spp);
    void setMaxBounces(int bounces);
    int getSamplesPerPixel() const;
    int getMaxBounces() const;
    
    // Post-processing
    void setExposure(float exposure);
    float getExposure() const;
    void setACESToneMap(bool enable);
    bool isACESToneMapEnabled() const;
    
    // Stats
    float getFPS() const { return m_fps; }
    int getDrawCalls() const { return m_drawCalls; }
    int getAccumulatedSamples() const;
    
    // Selection/outline rendering
    void renderSelectionOutline(const Object& object, const MiniGPU::CameraBase& camera);
    void renderHoverOutline(const Object& object, const MiniGPU::CameraBase& camera);
    
    // Output texture for ImGui
    unsigned int getDisplayTexture() const;
    
    // Accumulation control
    void resetAccumulation();
    
    // Grid visibility
    void setShowGrid(bool show) { m_showGrid = show; }
    bool getShowGrid() const { return m_showGrid; }
    
private:
    // Path tracing pipeline (main renderer)
    std::unique_ptr<PathTracing::PathTracingPipeline> m_pt_pipeline;
    
    // Legacy shaders for debug modes
    std::shared_ptr<Shader> m_wireframeShader;
    std::shared_ptr<Shader> m_gridShader;
    std::shared_ptr<Shader> m_outlineShader;
    
    // Display texture (LDR output for ImGui)
    unsigned int m_displayTexture = 0;
    unsigned int m_displayFramebuffer = 0;
    
    // Grid rendering
    unsigned int m_gridVAO = 0;
    unsigned int m_gridVBO = 0;
    unsigned int m_gridIBO = 0;
    int m_gridIndexCount = 0;
    
    // Rendering parameters
    Vec2 m_viewportSize{1920, 1080};
    RenderMode m_renderMode = RenderMode::Lit;
    bool m_showGrid = true;
    
    // Stats
    float m_fps = 0.0f;
    int m_drawCalls = 0;
    
    // Initialization helpers
    void createGrid();
    void createDisplayTexture();
    void loadShaders();
    
    // Rendering helpers
    void renderGrid(const MiniGPU::CameraBase& camera);
    void renderWireframeMode(const Scene& scene, const MiniGPU::CameraBase& camera);
    void renderNormalsMode(const Scene& scene, const MiniGPU::CameraBase& camera);
    void renderDepthMode(const Scene& scene, const MiniGPU::CameraBase& camera);
    void renderOutline(const Object& object, const MiniGPU::CameraBase& camera,
                      const Vec3& color, float thickness);
    void renderObjectGeometry(const Object& object, const MiniGPU::CameraBase& camera);
    
    void updateStats();
};