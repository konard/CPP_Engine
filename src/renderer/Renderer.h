#pragma once

#include "Shader.h"
#include "math/Vec2.h"
#include <memory>
#include <vector>

class Scene;
class Camera;
class Object;
struct IntersectionData;

class Renderer {
public:
    Renderer();
    ~Renderer();
    
    void render(const Scene& scene, const Camera& camera);
    void clear();
    void reloadShaders();
    
    void setViewportSize(int width, int height);
    Vec2 getViewportSize() const { return m_viewportSize; }
    
    void setSamplesPerPixel(int spp) { 
        if (m_samplesPerPixel != spp) {
            m_samplesPerPixel = spp; 
            resetAccumulation(); 
        }
    }
    void setMaxBounces(int bounces) { m_maxBounces = bounces; resetAccumulation(); }
    
    int getSamplesPerPixel() const { return m_samplesPerPixel; }
    int getMaxBounces() const { return m_maxBounces; }
    
    float getFPS() const { return m_fps; }
    int getDrawCalls() const { return m_drawCalls; }
    
    void renderSelectionOutline(const Object& object, const Camera& camera);
    void renderHoverOutline(const Object& object, const Camera& camera);
    
    void resetAccumulation();
    int getAccumulatedSamples() const { return m_accumulatedSamples; }
    
    unsigned int getDisplayTexture() const { return m_displayTexture; }

private:
    void createQuad();
    void createGrid();
    void createAccumulationTextures();
    void createDisplayTexture();
    
    void updateSceneDataForShader(const Scene& scene);
    void renderGrid(const Camera& camera);
    void updateStats();
    
    void renderObjectWireframe(const Object& object);
    void renderSphereWireframe();
    void renderCubeWireframe();
    void renderPlaneWireframe();
    
    std::shared_ptr<Shader> m_pathTracerShader;
    std::shared_ptr<Shader> m_wireframeShader;
    std::shared_ptr<Shader> m_gridShader;
    std::shared_ptr<Shader> m_accumulationShader;
    
    std::vector<IntersectionData> m_sphereData;
    std::vector<IntersectionData> m_planeData;
    std::vector<IntersectionData> m_cubeData;
    
    unsigned int m_quadVAO = 0, m_quadVBO = 0;
    unsigned int m_gridVAO = 0, m_gridVBO = 0, m_gridIBO = 0;
    
    // Progressive accumulation
    unsigned int m_accumTexture = 0;
    unsigned int m_accumFramebuffer = 0;
    
    unsigned int m_displayTexture = 0;
    unsigned int m_displayFramebuffer = 0;
    
    Vec2 m_viewportSize{1920, 1080};
    
    int m_samplesPerPixel = 1;
    int m_maxBounces = 8;
    int m_accumulatedSamples = 0;
    
    float m_fps = 0.0f;
    int m_drawCalls = 0;
    
    bool m_needsReset = true;
};