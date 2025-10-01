#pragma once

#include "Shader.h"
#include "math/Vec2.h"
#include <memory>
#include <vector>

class Scene;
class Camera;
class Object;
class Accumulator;
struct IntersectionData;

class Renderer {
public:
    Renderer();
    ~Renderer();
    
    void render(const Scene& scene, const Camera& camera);
    void clear();
    void reloadShaders();
    
    // Viewport
    void setViewportSize(int width, int height);
    Vec2 getViewportSize() const { return m_viewportSize; }
    
    // Rendering parameters
    void setSamplesPerPixel(int spp) { 
        if (m_samplesPerPixel != spp) {
            m_samplesPerPixel = spp; 
            resetAccumulation(); 
        }
    }
    void setMaxBounces(int bounces) { 
        if (m_maxBounces != bounces) {
            m_maxBounces = bounces; 
            resetAccumulation(); 
        }
    }
    
    int getSamplesPerPixel() const { return m_samplesPerPixel; }
    int getMaxBounces() const { return m_maxBounces; }
    
    // Post-processing
    void setExposure(float exposure) { m_exposure = exposure; }
    float getExposure() const { return m_exposure; }
    
    void setACESToneMap(bool enable) { m_useACESToneMap = enable; }
    bool isACESToneMapEnabled() const { return m_useACESToneMap; }
    
    // Stats
    float getFPS() const { return m_fps; }
    int getDrawCalls() const { return m_drawCalls; }
    
    // Selection/outline rendering
    void renderSelectionOutline(const Object& object, const Camera& camera);
    void renderHoverOutline(const Object& object, const Camera& camera);
    
    // Accumulation control
    void resetAccumulation();
    int getAccumulatedSamples() const;
    
    // Display texture for ImGui
    unsigned int getDisplayTexture() const { return m_displayTexture; }

private:
    // Initialization
    void createQuad();
    void createGrid();
    void createPathTracerTarget();
    void createDisplayTexture();
    
    // Scene upload
    void updateSceneDataForShader(const Scene& scene);
    
    // Rendering helpers
    void renderGrid(const Camera& camera);
    void updateStats();
    
    // Wireframe rendering
    void renderObjectWireframe(const Object& object);
    void renderSphereWireframe();
    void renderCubeWireframe();
    void renderPlaneWireframe();
    
    std::shared_ptr<Shader> m_pathTracerShader;  // Path tracing
    std::shared_ptr<Shader> m_displayShader;     // Tone mapping & display
    std::shared_ptr<Shader> m_wireframeShader;   // Debug wireframe
    std::shared_ptr<Shader> m_gridShader;        // Floor grid
    
    std::vector<IntersectionData> m_sphereData;
    std::vector<IntersectionData> m_planeData;
    std::vector<IntersectionData> m_cubeData;
    
    unsigned int m_quadVAO = 0, m_quadVBO = 0;
    unsigned int m_gridVAO = 0, m_gridVBO = 0, m_gridIBO = 0;
    
    
    // Path tracer output (HDR, temporary)
    unsigned int m_pathTracerTexture = 0;
    unsigned int m_pathTracerFBO = 0;
    
    // Accumulation manager
    std::unique_ptr<Accumulator> m_accumulator;
    
    // Final display output (LDR, for ImGui)
    unsigned int m_displayTexture = 0;
    unsigned int m_displayFramebuffer = 0;
    
    // === Rendering parameters ===
    Vec2 m_viewportSize{1920, 1080};
    
    int m_samplesPerPixel = 1;
    int m_maxBounces = 8;
    
    // Post-processing
    float m_exposure = 1.0f;
    bool m_useACESToneMap = true; 
        
    // Stats
    float m_fps = 0.0f;
    int m_drawCalls = 0;
};