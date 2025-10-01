#include "renderer/Renderer.h"
#include "renderer/Accumulator.h"
#include "scene/Scene.h"
#include "scene/CameraBase.h"
#include "scene/Object.h"
#include "core/Logger.h"
#include "core/Time.h"
#include "utils/ResourceManager.h"

#include <glad/glad.h>
#include <vector>

Renderer::Renderer() {
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    createQuad();
    createGrid();
    
    // Create accumulator
    m_accumulator = std::make_unique<Accumulator>();
    m_accumulator->initialize(
        static_cast<int>(m_viewportSize.x), 
        static_cast<int>(m_viewportSize.y)
    );
    
    createPathTracerTarget();
    createDisplayTexture();
    
    // Load shaders
    auto& rm = ResourceManager::instance();
    
    m_pathTracerShader = rm.loadShader(
        "pathtracer", "shaders/pathtracer.vert", "shaders/pathtracer.frag");
    
    m_displayShader = rm.loadShader(
        "display", "shaders/display.vert", "shaders/display.frag");
    
    m_wireframeShader = rm.loadShader(
        "wireframe", "shaders/wireframe.vert", "shaders/wireframe.frag");
    
    m_gridShader = rm.loadShader(
        "grid", "shaders/grid.vert", "shaders/grid.frag");
    
    LOG_INFO("Renderer initialized (Progressive PT with CameraBase)");
}

Renderer::~Renderer() {
    if (m_quadVAO) {
        glDeleteVertexArrays(1, &m_quadVAO);
        glDeleteBuffers(1, &m_quadVBO);
    }
    if (m_gridVAO) {
        glDeleteVertexArrays(1, &m_gridVAO);
        glDeleteBuffers(1, &m_gridVBO);
        glDeleteBuffers(1, &m_gridIBO);
    }
    if (m_pathTracerTexture) {
        glDeleteTextures(1, &m_pathTracerTexture);
    }
    if (m_pathTracerFBO) {
        glDeleteFramebuffers(1, &m_pathTracerFBO);
    }
    if (m_displayTexture) {
        glDeleteTextures(1, &m_displayTexture);
    }
    if (m_displayFramebuffer) {
        glDeleteFramebuffers(1, &m_displayFramebuffer);
    }
}

void Renderer::createPathTracerTarget() {
    int w = static_cast<int>(m_viewportSize.x);
    int h = static_cast<int>(m_viewportSize.y);
    
    // Create HDR texture for path tracer output
    glGenTextures(1, &m_pathTracerTexture);
    glBindTexture(GL_TEXTURE_2D, m_pathTracerTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, w, h, 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);
    
    glGenFramebuffers(1, &m_pathTracerFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, m_pathTracerFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_pathTracerTexture, 0);
    
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        LOG_ERROR("PathTracer framebuffer not complete!");
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Renderer::createDisplayTexture() {
    int w = static_cast<int>(m_viewportSize.x);
    int h = static_cast<int>(m_viewportSize.y);
    
    // Display texture (LDR, for ImGui)
    glGenTextures(1, &m_displayTexture);
    glBindTexture(GL_TEXTURE_2D, m_displayTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);
    
    glGenFramebuffers(1, &m_displayFramebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, m_displayFramebuffer);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_displayTexture, 0);
    
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        LOG_ERROR("Display framebuffer not complete!");
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Renderer::setViewportSize(int width, int height) {
    if (width == static_cast<int>(m_viewportSize.x) && 
        height == static_cast<int>(m_viewportSize.y)) return;
    
    m_viewportSize = Vec2{static_cast<float>(width), static_cast<float>(height)};
    
    // Recreate all render targets
    if (m_pathTracerTexture) {
        glDeleteTextures(1, &m_pathTracerTexture);
    }
    if (m_pathTracerFBO) {
        glDeleteFramebuffers(1, &m_pathTracerFBO);
    }
    if (m_displayTexture) {
        glDeleteTextures(1, &m_displayTexture);
    }
    if (m_displayFramebuffer) {
        glDeleteFramebuffers(1, &m_displayFramebuffer);
    }
    
    createPathTracerTarget();
    createDisplayTexture();
    
    // Resize accumulator
    m_accumulator->resize(width, height);
    
    resetAccumulation();
    
    LOG_INFO("Viewport resized to {}x{}", width, height);
}

void Renderer::resetAccumulation() {
    m_accumulator->reset();
    LOG_DEBUG("Accumulation reset");
}

void Renderer::clear() {
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    m_drawCalls = 0;
}

void Renderer::render(const Scene& scene, const MiniGPU::CameraBase& camera) {
    if (!m_pathTracerShader || !m_pathTracerShader->isValid()) {
        LOG_ERROR("PathTracer shader invalid!");
        return;
    }
    
    float aspect = m_viewportSize.x / m_viewportSize.y;
    const_cast<MiniGPU::CameraBase&>(camera).settings().aspect_ratio = aspect;
    
    if (camera.has_changed() || scene.hasChanged()) {
        resetAccumulation();
        const_cast<MiniGPU::CameraBase&>(camera).clear_changed();
        const_cast<Scene&>(scene).clearChanged();
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, m_pathTracerFBO);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    
    m_pathTracerShader->use();
    
    const_cast<MiniGPU::CameraBase&>(camera).settings().aspect_ratio = 
        m_viewportSize.x / m_viewportSize.y;
    
    // Camera uniforms
    m_pathTracerShader->setVec3("u_cameraPos", camera.get_position());
    m_pathTracerShader->setVec3("u_cameraDir", camera.get_forward());
    m_pathTracerShader->setVec3("u_cameraUp", camera.get_up());
    m_pathTracerShader->setVec3("u_cameraRight", camera.get_right());
    m_pathTracerShader->setFloat("u_fov", camera.settings().fov);
    m_pathTracerShader->setVec2("u_resolution", m_viewportSize);
    
    // Rendering uniforms
    m_pathTracerShader->setFloat("u_time", Time::getTime());
    m_pathTracerShader->setInt("u_maxBounces", m_maxBounces);
    m_pathTracerShader->setInt("u_samplesPerPixel", m_samplesPerPixel);
    m_pathTracerShader->setInt("u_frameIndex", m_accumulator->get_sample_count());
    
    // Scene data
    updateSceneDataForShader(scene);
    
    // Render fullscreen quad
    glBindVertexArray(m_quadVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    
    m_pathTracerShader->unuse();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    
    m_accumulator->accumulate(m_pathTracerTexture);
    m_accumulator->increment_samples(m_samplesPerPixel);
    
    glBindFramebuffer(GL_FRAMEBUFFER, m_displayFramebuffer);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    
    if (m_displayShader && m_displayShader->isValid()) {
        m_displayShader->use();
        m_displayShader->setInt("u_accumTexture", 0);
        m_displayShader->setInt("u_sampleCount", m_accumulator->get_sample_count());
        m_displayShader->setFloat("u_exposure", m_exposure);
        m_displayShader->setInt("u_enableACES", m_useACESToneMap ? 1 : 0);
        
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, m_accumulator->get_result_texture());
        
        glBindVertexArray(m_quadVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);
        
        m_displayShader->unuse();
    }
    
    if (m_gridShader && m_gridShader->isValid()) {
        renderGrid(camera);
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    
    m_drawCalls++;
    updateStats();
}

void Renderer::updateSceneDataForShader(const Scene& scene) {
    m_sphereData.clear();
    m_planeData.clear();
    m_cubeData.clear();
    
    size_t sphereCount = 0, planeCount = 0, cubeCount = 0;
    
    const auto& objects = scene.getObjects();
    for (const auto& obj : objects) {
        if (!obj->isVisible()) continue;
        switch (obj->getType()) {
            case ObjectType::Sphere: sphereCount++; break;
            case ObjectType::Plane: planeCount++; break;
            case ObjectType::Cube: cubeCount++; break;
            default: break;
        }
    }
    
    m_sphereData.resize(sphereCount);
    m_planeData.resize(planeCount);
    m_cubeData.resize(cubeCount);
    
    size_t sphereIdx = 0, planeIdx = 0, cubeIdx = 0;
    
    for (const auto& obj : objects) {
        if (!obj->isVisible()) continue;
        
        IntersectionData data;
        obj->getIntersectionData(data);
        
        switch (obj->getType()) {
            case ObjectType::Sphere:
                if (sphereIdx < m_sphereData.size()) m_sphereData[sphereIdx++] = data;
                break;
            case ObjectType::Plane:
                if (planeIdx < m_planeData.size()) m_planeData[planeIdx++] = data;
                break;
            case ObjectType::Cube:
                if (cubeIdx < m_cubeData.size()) m_cubeData[cubeIdx++] = data;
                break;
            default: break;
        }
    }
    
    // Upload to shader
    for (size_t i = 0; i < m_sphereData.size(); i++) {
        const auto& s = m_sphereData[i];
        std::string base = "u_spheres[" + std::to_string(i) + "]";
        m_pathTracerShader->setVec3(base + ".center", s.position);
        m_pathTracerShader->setFloat(base + ".radius", s.scale.x);
        m_pathTracerShader->setVec3(base + ".color", s.color);
        m_pathTracerShader->setInt(base + ".materialType", s.materialType);
        m_pathTracerShader->setFloat(base + ".roughness", s.roughness);
        m_pathTracerShader->setFloat(base + ".ior", s.ior);
        m_pathTracerShader->setFloat(base + ".metalness", s.metalness);
        m_pathTracerShader->setVec3(base + ".emission", s.emission);
    }
    
    for (size_t i = 0; i < m_planeData.size(); i++) {
        const auto& p = m_planeData[i];
        std::string base = "u_planes[" + std::to_string(i) + "]";
        m_pathTracerShader->setVec3(base + ".point", p.position);
        m_pathTracerShader->setVec3(base + ".normal", p.normal);
        m_pathTracerShader->setVec3(base + ".color", p.color);
        m_pathTracerShader->setInt(base + ".materialType", p.materialType);
        m_pathTracerShader->setFloat(base + ".roughness", p.roughness);
        m_pathTracerShader->setFloat(base + ".metalness", p.metalness);
        m_pathTracerShader->setVec3(base + ".emission", p.emission);
    }
    
    for (size_t i = 0; i < m_cubeData.size(); i++) {
        const auto& c = m_cubeData[i];
        std::string base = "u_cubes[" + std::to_string(i) + "]";
        m_pathTracerShader->setVec3(base + ".center", c.position);
        m_pathTracerShader->setVec3(base + ".size", c.scale);
        m_pathTracerShader->setVec3(base + ".color", c.color);
        m_pathTracerShader->setInt(base + ".materialType", c.materialType);
        m_pathTracerShader->setFloat(base + ".roughness", c.roughness);
        m_pathTracerShader->setFloat(base + ".ior", c.ior);
        m_pathTracerShader->setFloat(base + ".metalness", c.metalness);
        m_pathTracerShader->setVec3(base + ".emission", c.emission);
    }
    
    m_pathTracerShader->setInt("u_numSpheres", static_cast<int>(m_sphereData.size()));
    m_pathTracerShader->setInt("u_numPlanes", static_cast<int>(m_planeData.size()));
    m_pathTracerShader->setInt("u_numCubes", static_cast<int>(m_cubeData.size()));
}

void Renderer::renderGrid(const MiniGPU::CameraBase& camera) {
    if (!m_gridShader->isValid() || !m_gridVAO) return;
    
    glEnable(GL_BLEND);
    glDepthMask(GL_FALSE);
    
    m_gridShader->use();
    
    Mat4 view = camera.get_view_matrix();
    Mat4 proj = camera.get_projection_matrix();
    Mat4 mvp = proj * view;
    
    m_gridShader->setMat4("u_mvp", mvp);
    m_gridShader->setVec3("u_cameraPos", camera.get_position());
    m_gridShader->setVec3("u_gridColor", Vec3{0.3f, 0.3f, 0.3f});
    m_gridShader->setFloat("u_fadeDistance", 50.0f);
    
    glBindVertexArray(m_gridVAO);
    glDrawElements(GL_LINES, (100 * 2 + 1) * 4, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
    
    m_gridShader->unuse();
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    
    m_drawCalls++;
}

void Renderer::createQuad() {
    float vertices[] = {
        -1.0f, -1.0f, 0.0f, 0.0f,
         1.0f, -1.0f, 1.0f, 0.0f,
         1.0f,  1.0f, 1.0f, 1.0f,
        -1.0f, -1.0f, 0.0f, 0.0f,
         1.0f,  1.0f, 1.0f, 1.0f,
        -1.0f,  1.0f, 0.0f, 1.0f
    };
    
    glGenVertexArrays(1, &m_quadVAO);
    glGenBuffers(1, &m_quadVBO);
    glBindVertexArray(m_quadVAO);
    glBindBuffer(GL_ARRAY_BUFFER, m_quadVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    
    glBindVertexArray(0);
}

void Renderer::createGrid() {
    const int gridSize = 100;
    const float gridSpacing = 1.0f;
    
    std::vector<float> gridVertices;
    std::vector<unsigned int> gridIndices;
    
    for (int i = -gridSize; i <= gridSize; ++i) {
        float pos = i * gridSpacing;
        gridVertices.insert(gridVertices.end(), {pos, 0.0f, -gridSize * gridSpacing});
        gridVertices.insert(gridVertices.end(), {pos, 0.0f, gridSize * gridSpacing});
        gridVertices.insert(gridVertices.end(), {-gridSize * gridSpacing, 0.0f, pos});
        gridVertices.insert(gridVertices.end(), {gridSize * gridSpacing, 0.0f, pos});
    }
    
    for (unsigned int i = 0; i < gridVertices.size() / 3; ++i) {
        gridIndices.push_back(i);
    }
    
    glGenVertexArrays(1, &m_gridVAO);
    glGenBuffers(1, &m_gridVBO);
    glGenBuffers(1, &m_gridIBO);
    
    glBindVertexArray(m_gridVAO);
    glBindBuffer(GL_ARRAY_BUFFER, m_gridVBO);
    glBufferData(GL_ARRAY_BUFFER, gridVertices.size() * sizeof(float), gridVertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_gridIBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, gridIndices.size() * sizeof(unsigned int), gridIndices.data(), GL_STATIC_DRAW);
    
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
}

void Renderer::reloadShaders() {
    LOG_INFO("Reloading shaders...");
    auto& rm = ResourceManager::instance();
    rm.clearShaders();
    
    m_pathTracerShader = rm.loadShader("pathtracer", "shaders/pathtracer.vert", "shaders/pathtracer.frag");
    m_displayShader = rm.loadShader("display", "shaders/display.vert", "shaders/display.frag");
    m_wireframeShader = rm.loadShader("wireframe", "shaders/wireframe.vert", "shaders/wireframe.frag");
    m_gridShader = rm.loadShader("grid", "shaders/grid.vert", "shaders/grid.frag");
    
    resetAccumulation();
}

int Renderer::getAccumulatedSamples() const {
    return m_accumulator ? m_accumulator->get_sample_count() : 0;
}

void Renderer::updateStats() {
    m_fps = Time::getFPS();
}

void Renderer::renderSelectionOutline(const Object& object, const MiniGPU::CameraBase& camera) {
    if (!m_wireframeShader->isValid()) return;
    
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    glLineWidth(2.0f);
    
    m_wireframeShader->use();
    
    Mat4 model = object.getTransform().getMatrix();
    Mat4 view = camera.get_view_matrix();
    Mat4 proj = camera.get_projection_matrix();
    Mat4 mvp = proj * view * model;
    
    m_wireframeShader->setMat4("u_mvp", mvp);
    m_wireframeShader->setVec3("u_color", Vec3{1.0f, 0.5f, 0.0f});
    
    renderObjectWireframe(object);
    
    m_wireframeShader->unuse();
    
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glLineWidth(1.0f);
}

void Renderer::renderHoverOutline(const Object& object, const MiniGPU::CameraBase& camera) {
    if (!m_wireframeShader->isValid()) return;
    
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    glLineWidth(1.5f);
    
    m_wireframeShader->use();
    
    Mat4 model = object.getTransform().getMatrix();
    Mat4 view = camera.get_view_matrix();
    Mat4 proj = camera.get_projection_matrix();
    Mat4 mvp = proj * view * model;
    
    m_wireframeShader->setMat4("u_mvp", mvp);
    m_wireframeShader->setVec3("u_color", Vec3{0.8f, 0.8f, 0.8f});
    
    renderObjectWireframe(object);
    
    m_wireframeShader->unuse();
    
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glLineWidth(1.0f);
}

void Renderer::renderObjectWireframe(const Object& object) {
    switch (object.getType()) {
        case ObjectType::Sphere:
            renderSphereWireframe();
            break;
        case ObjectType::Cube:
            renderCubeWireframe();
            break;
        case ObjectType::Plane:
            renderPlaneWireframe();
            break;
        default:
            break;
    }
}

void Renderer::renderSphereWireframe() {
    const int segments = 16;
    const int rings = 12;
    
    std::vector<Vec3> vertices;
    std::vector<unsigned int> indices;
    
    for (int i = 0; i <= rings; ++i) {
        float phi = M_PI * float(i) / float(rings);
        for (int j = 0; j <= segments; ++j) {
            float theta = 2.0f * M_PI * float(j) / float(segments);
            
            float x = std::sin(phi) * std::cos(theta);
            float y = std::cos(phi);
            float z = std::sin(phi) * std::sin(theta);
            
            vertices.push_back(Vec3{x, y, z});
        }
    }
    
    for (int i = 0; i < rings; ++i) {
        for (int j = 0; j < segments; ++j) {
            int curr = i * (segments + 1) + j;
            int next = curr + segments + 1;
            
            indices.push_back(curr);
            indices.push_back(curr + 1);
            
            indices.push_back(curr);
            indices.push_back(next);
        }
    }
    
    unsigned int vao, vbo, ibo;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ibo);
    
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vec3), vertices.data(), GL_DYNAMIC_DRAW);
    
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_DYNAMIC_DRAW);
    
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vec3), (void*)0);
    glEnableVertexAttribArray(0);
    
    glDrawElements(GL_LINES, indices.size(), GL_UNSIGNED_INT, 0);
    
    glBindVertexArray(0);
    glDeleteBuffers(1, &ibo);
    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
}

void Renderer::renderCubeWireframe() {
    Vec3 vertices[] = {
        {-0.5f, -0.5f, -0.5f}, {0.5f, -0.5f, -0.5f},
        {0.5f,  0.5f, -0.5f}, {-0.5f,  0.5f, -0.5f},
        {-0.5f, -0.5f,  0.5f}, {0.5f, -0.5f,  0.5f},
        {0.5f,  0.5f,  0.5f}, {-0.5f,  0.5f,  0.5f}
    };
    
    unsigned int indices[] = {
        0,1, 1,2, 2,3, 3,0,
        4,5, 5,6, 6,7, 7,4,
        0,4, 1,5, 2,6, 3,7
    };
    
    unsigned int vao, vbo, ibo;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ibo);
    
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_DYNAMIC_DRAW);
    
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_DYNAMIC_DRAW);
    
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vec3), (void*)0);
    glEnableVertexAttribArray(0);
    
    glDrawElements(GL_LINES, 24, GL_UNSIGNED_INT, 0);
    
    glBindVertexArray(0);
    glDeleteBuffers(1, &ibo);
    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
}

void Renderer::renderPlaneWireframe() {
    const int gridSize = 5;
    std::vector<Vec3> vertices;
    
    for (int i = -gridSize; i <= gridSize; ++i) {
        float t = float(i) / float(gridSize);
        vertices.push_back(Vec3{-0.5f, 0, t * 0.5f});
        vertices.push_back(Vec3{0.5f, 0, t * 0.5f});
        vertices.push_back(Vec3{t * 0.5f, 0, -0.5f});
        vertices.push_back(Vec3{t * 0.5f, 0, 0.5f});
    }
    
    unsigned int vao, vbo;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vec3), vertices.data(), GL_DYNAMIC_DRAW);
    
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vec3), (void*)0);
    glEnableVertexAttribArray(0);
    
    glDrawArrays(GL_LINES, 0, vertices.size());
    
    glBindVertexArray(0);
    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
}