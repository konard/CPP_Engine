#pragma once

#include "Shader.h"
#include "math/Vec2.h"
#include "scene/CameraBase.h"
#include <memory>

// Forward declarations
class Scene;
class Object;
namespace PathTracing { class PathTracingPipeline; }

enum class RenderMode {
    PathTracing,   // Full quality path tracing
    Wireframe,     // Debug wireframe
    Normals,       // Visualize normals
    Depth,         // Depth buffer
    Lit            // Final with post-process
};

class Renderer {
public:
    Renderer();
    ~Renderer();
    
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
    
    // Selection/outline
    void renderSelectionOutline(const Object& object, const MiniGPU::CameraBase& camera);
    void renderHoverOutline(const Object& object, const MiniGPU::CameraBase& camera);
    
    // Output texture for ImGui
    unsigned int getDisplayTexture() const;
    
    void resetAccumulation();
    
private:
    // Path tracing pipeline (new)
    std::unique_ptr<PathTracing::PathTracingPipeline> m_pt_pipeline;
    
    // Legacy shaders for wireframe/debug modes
    std::shared_ptr<Shader> m_wireframeShader;
    std::shared_ptr<Shader> m_gridShader;
    
    // Display texture (LDR output)
    unsigned int m_displayTexture = 0;
    unsigned int m_displayFramebuffer = 0;
    
    // Grid rendering
    unsigned int m_gridVAO = 0, m_gridVBO = 0, m_gridIBO = 0;
    
    // Rendering parameters
    Vec2 m_viewportSize{1920, 1080};
    RenderMode m_renderMode = RenderMode::Lit;
    
    // Stats
    float m_fps = 0.0f;
    int m_drawCalls = 0;
    
    // Initialization helpers
    void createGrid();
    void createDisplayTexture();
    void renderGrid(const MiniGPU::CameraBase& camera);
    void renderWireframeMode(const Scene& scene, const MiniGPU::CameraBase& camera);
    void renderNormalsMode(const Scene& scene, const MiniGPU::CameraBase& camera);
    void updateStats();
};