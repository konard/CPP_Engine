#include "renderer/Renderer.h"
#include "renderer/pathtracing/PathTracingPipeline.h"
#include "scene/Scene.h"
#include "scene/Object.h"
#include "scene/CameraBase.h"
#include "core/Logger.h"
#include "core/Time.h"
#include "utils/ResourceManager.h"
#include "debug/MemoryDebugger.h"
#include <glad/glad.h>

#include <cmath>  

#ifndef M_PI
    #define M_PI 3.14159265358979323846
#endif


Renderer::Renderer() {
    MEM_DEBUG_INIT("Renderer");
    
    LOG_INFO("Initializing Renderer V2");
    
    m_pt_pipeline = std::make_unique<PathTracing::PathTracingPipeline>();
    
    PathTracing::PipelineConfig config;
    config.quality = PathTracing::Quality::Interactive;
    config.max_bounces = 8;
    config.target_spp = 32;
    config.enable_temporal_accumulation = true;
    config.enable_denoise = true;
    config.enable_bloom = true;
    config.enable_dof = false;
    config.enable_auto_exposure = true;
    config.use_tile_rendering = true;
    config.use_adaptive_sampling = true;
    config.use_fp16_buffers = true;
    config.variance_threshold = 0.01f;
    
    m_pt_pipeline->set_config(config);
    
    m_pt_pipeline->initialize(
        static_cast<int>(m_viewportSize.x),
        static_cast<int>(m_viewportSize.y)
    );
    
    createGrid();
    createWireframeGeometry();
    createDisplayTexture();
    loadShaders();
    
    LOG_INFO("Renderer V2 initialized");
    
    MEM_DEBUG_RETURN();
}

Renderer::~Renderer() {
    MEM_DEBUG_SHUTDOWN("Renderer");
    
    if (m_displayTexture) glDeleteTextures(1, &m_displayTexture);
    if (m_displayFramebuffer) glDeleteFramebuffers(1, &m_displayFramebuffer);
    if (m_gridVAO) glDeleteVertexArrays(1, &m_gridVAO);
    if (m_gridVBO) glDeleteBuffers(1, &m_gridVBO);
    if (m_gridIBO) glDeleteBuffers(1, &m_gridIBO);

    if (m_sphereWireVAO) glDeleteVertexArrays(1, &m_sphereWireVAO);
    if (m_sphereWireVBO) glDeleteBuffers(1, &m_sphereWireVBO);
    if (m_sphereWireIBO) glDeleteBuffers(1, &m_sphereWireIBO);
    
    if (m_cubeWireVAO) glDeleteVertexArrays(1, &m_cubeWireVAO);
    if (m_cubeWireVBO) glDeleteBuffers(1, &m_cubeWireVBO);
    if (m_cubeWireIBO) glDeleteBuffers(1, &m_cubeWireIBO);
    
    if (m_planeWireVAO) glDeleteVertexArrays(1, &m_planeWireVAO);
    if (m_planeWireVBO) glDeleteBuffers(1, &m_planeWireVBO);
}

void Renderer::clear() {
    MEM_DEBUG_FUNCTION();
    
    glClearColor(0.05f, 0.05f, 0.05f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    MEM_DEBUG_RETURN();
}

void Renderer::render(const Scene& scene, const MiniGPU::CameraBase& camera) {
    MEM_DEBUG_FUNCTION();
    
    clear();
    
    switch (m_renderMode) {
        case RenderMode::PathTracing:
        case RenderMode::Lit:
            m_pt_pipeline->render(scene, camera);
            break;
        
        case RenderMode::Wireframe:
            renderWireframeMode(scene, camera);
            break;
        
        case RenderMode::Normals:
            renderNormalsMode(scene, camera);
            break;
            
        default:
            break;
    }
    
    if (m_showGrid && m_gridShader && m_gridShader->isValid()) {
        renderGrid(camera);
    }
    
    updateStats();
    
    MEM_DEBUG_RETURN();
}

void Renderer::setViewportSize(int width, int height) {
    MEM_DEBUG_FUNCTION();
    
    if (width <= 0 || height <= 0) {
        MEM_DEBUG_RETURN();
        return;
    }
    
    if (width == static_cast<int>(m_viewportSize.x) && 
        height == static_cast<int>(m_viewportSize.y)) {
        MEM_DEBUG_RETURN();
        return;
    }
    
    m_viewportSize.x = static_cast<float>(width);
    m_viewportSize.y = static_cast<float>(height);
    
    m_pt_pipeline->resize(width, height);
    createDisplayTexture();
    
    LOG_INFO("Viewport resized: {}x{}", width, height);
    
    MEM_DEBUG_RETURN();
}

void Renderer::setRenderMode(RenderMode mode) {
    if (m_renderMode != mode) {
        m_renderMode = mode;
        
        if (mode == RenderMode::PathTracing || mode == RenderMode::Lit) {
            resetAccumulation();
        }
        
        LOG_INFO("Render mode changed");
    }
}

void Renderer::setSamplesPerPixel(int spp) {
    MEM_DEBUG_FUNCTION();
    
    auto& config = m_pt_pipeline->config();
    if (config.target_spp != spp) {
        config.target_spp = spp;
        resetAccumulation();
        LOG_INFO("Target SPP set to: {}", spp);
    }
    
    MEM_DEBUG_RETURN();
}

void Renderer::setMaxBounces(int bounces) {
    MEM_DEBUG_FUNCTION();
    
    auto& config = m_pt_pipeline->config();
    if (config.max_bounces != bounces) {
        config.max_bounces = bounces;
        resetAccumulation();
        LOG_INFO("Max bounces set to: {}", bounces);
    }
    
    MEM_DEBUG_RETURN();
}

int Renderer::getSamplesPerPixel() const {
    return m_pt_pipeline->config().target_spp;
}

int Renderer::getMaxBounces() const {
    return m_pt_pipeline->config().max_bounces;
}

void Renderer::setExposure(float exposure) {
    m_pt_pipeline->set_exposure(exposure);
}

float Renderer::getExposure() const {
    return m_pt_pipeline->get_exposure();
}

void Renderer::setACESToneMap(bool enable) {
    m_pt_pipeline->set_aces_tonemap(enable);
}

bool Renderer::isACESToneMapEnabled() const {
    return m_pt_pipeline->is_aces_tonemap_enabled();
}

int Renderer::getAccumulatedSamples() const {
    return m_pt_pipeline->get_accumulated_samples();
}

unsigned int Renderer::getDisplayTexture() const {
    return m_pt_pipeline->get_output_texture();
}

void Renderer::resetAccumulation() {
    MEM_DEBUG_FUNCTION();
    
    m_pt_pipeline->reset_accumulation();
    LOG_INFO("Accumulation reset");
    
    MEM_DEBUG_RETURN();
}

void Renderer::reloadShaders() {
    MEM_DEBUG_FUNCTION();
    
    LOG_INFO("Reloading shaders");
    
    Rendering::ResourceManager::instance().clear_shaders();
    loadShaders();
    
    if (m_pt_pipeline) {
        resetAccumulation();
    }
    
    MEM_DEBUG_RETURN();
}

void Renderer::loadShaders() {
    m_wireframeShader = Rendering::ResourceManager::instance().load_shader(
        "wireframe",
        "shaders/wireframe.vert",
        "shaders/wireframe.frag"
    );
    
    m_gridShader = Rendering::ResourceManager::instance().load_shader(
        "grid",
        "shaders/grid.vert",
        "shaders/grid.frag"
    );
    
    m_outlineShader = Rendering::ResourceManager::instance().load_shader(
        "outline",
        "shaders/outline.vert",
        "shaders/outline.frag"
    );
}

void Renderer::renderWireframeMode(const Scene& scene, const MiniGPU::CameraBase& camera) {
    if (!m_wireframeShader || !m_wireframeShader->isValid()) {
        return;
    }
    
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    glDisable(GL_CULL_FACE);
    
    m_wireframeShader->use();
    m_wireframeShader->setMat4("u_viewProj", 
        camera.get_projection_matrix() * camera.get_view_matrix());
    
    for (const auto& object : scene.getObjects()) {
        // Simple identity transform for now
        Mat4 model;
        
        m_wireframeShader->setMat4("u_model", model);
        m_wireframeShader->setVec3("u_color", Vec3{1.0f, 1.0f, 1.0f});
    }
    
    m_wireframeShader->unuse();
    
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glEnable(GL_CULL_FACE);
}

void Renderer::createWireframeGeometry() {
    // ===== SPHERE WIREFRAME =====
    {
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
        
        m_sphereWireIndexCount = static_cast<int>(indices.size());
        
        glGenVertexArrays(1, &m_sphereWireVAO);
        glGenBuffers(1, &m_sphereWireVBO);
        glGenBuffers(1, &m_sphereWireIBO);
        
        glBindVertexArray(m_sphereWireVAO);
        
        glBindBuffer(GL_ARRAY_BUFFER, m_sphereWireVBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vec3), 
                     vertices.data(), GL_STATIC_DRAW);
        
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_sphereWireIBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), 
                     indices.data(), GL_STATIC_DRAW);
        
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vec3), nullptr);
        glEnableVertexAttribArray(0);
        
        glBindVertexArray(0);
    }
    
    // ===== CUBE WIREFRAME =====
    {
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
        
        glGenVertexArrays(1, &m_cubeWireVAO);
        glGenBuffers(1, &m_cubeWireVBO);
        glGenBuffers(1, &m_cubeWireIBO);
        
        glBindVertexArray(m_cubeWireVAO);
        
        glBindBuffer(GL_ARRAY_BUFFER, m_cubeWireVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
        
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_cubeWireIBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
        
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vec3), nullptr);
        glEnableVertexAttribArray(0);
        
        glBindVertexArray(0);
    }
    
    // ===== PLANE WIREFRAME =====
    {
        const int gridSize = 5;
        std::vector<Vec3> vertices;
        
        for (int i = -gridSize; i <= gridSize; ++i) {
            float t = float(i) / float(gridSize);
            vertices.push_back(Vec3{-0.5f, 0, t * 0.5f});
            vertices.push_back(Vec3{0.5f, 0, t * 0.5f});
            vertices.push_back(Vec3{t * 0.5f, 0, -0.5f});
            vertices.push_back(Vec3{t * 0.5f, 0, 0.5f});
        }
        
        m_planeWireVertexCount = static_cast<int>(vertices.size());
        
        glGenVertexArrays(1, &m_planeWireVAO);
        glGenBuffers(1, &m_planeWireVBO);
        
        glBindVertexArray(m_planeWireVAO);
        
        glBindBuffer(GL_ARRAY_BUFFER, m_planeWireVBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vec3), 
                     vertices.data(), GL_STATIC_DRAW);
        
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vec3), nullptr);
        glEnableVertexAttribArray(0);
        
        glBindVertexArray(0);
    }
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
    glBindVertexArray(m_sphereWireVAO);
    glDrawElements(GL_LINES, m_sphereWireIndexCount, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}

void Renderer::renderCubeWireframe() {
    glBindVertexArray(m_cubeWireVAO);
    glDrawElements(GL_LINES, 24, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}

void Renderer::renderPlaneWireframe() {
    glBindVertexArray(m_planeWireVAO);
    glDrawArrays(GL_LINES, 0, m_planeWireVertexCount);
    glBindVertexArray(0);
}

void Renderer::renderNormalsMode(const Scene&, const MiniGPU::CameraBase&) {
    // TODO: Implement normals visualization
}

void Renderer::renderGrid(const MiniGPU::CameraBase& camera) {
    if (!m_gridShader || !m_gridShader->isValid() || m_gridVAO == 0) {
        return;
    }
    
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST);
    
    m_gridShader->use();
    m_gridShader->setMat4("u_viewProj", 
        camera.get_projection_matrix() * camera.get_view_matrix());
    m_gridShader->setVec3("u_cameraPos", camera.get_position());
    
    glBindVertexArray(m_gridVAO);
    glDrawElements(GL_LINES, m_gridIndexCount, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
    
    m_gridShader->unuse();
    
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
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

void Renderer::createGrid() {
    constexpr int grid_size = 20;
    constexpr float grid_spacing = 1.0f;
    
    std::vector<Vec3> vertices;
    std::vector<unsigned int> indices;
    
    for (int i = -grid_size; i <= grid_size; ++i) {
        float pos = i * grid_spacing;
        
        vertices.push_back(Vec3{pos, 0, -grid_size * grid_spacing});
        vertices.push_back(Vec3{pos, 0,  grid_size * grid_spacing});
        
        vertices.push_back(Vec3{-grid_size * grid_spacing, 0, pos});
        vertices.push_back(Vec3{ grid_size * grid_spacing, 0, pos});
    }
    
    for (unsigned int i = 0; i < vertices.size(); ++i) {
        indices.push_back(i);
    }
    
    glGenVertexArrays(1, &m_gridVAO);
    glGenBuffers(1, &m_gridVBO);
    glGenBuffers(1, &m_gridIBO);
    
    glBindVertexArray(m_gridVAO);
    
    glBindBuffer(GL_ARRAY_BUFFER, m_gridVBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vec3), 
                 vertices.data(), GL_STATIC_DRAW);
    
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_gridIBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), 
                 indices.data(), GL_STATIC_DRAW);
    
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vec3), nullptr);
    glEnableVertexAttribArray(0);
    
    glBindVertexArray(0);
    
    m_gridIndexCount = static_cast<int>(indices.size());
}

void Renderer::createDisplayTexture() {
    if (m_displayTexture) {
        glDeleteTextures(1, &m_displayTexture);
    }
    if (m_displayFramebuffer) {
        glDeleteFramebuffers(1, &m_displayFramebuffer);
    }
    
    const int width = static_cast<int>(m_viewportSize.x);
    const int height = static_cast<int>(m_viewportSize.y);
    
    glGenTextures(1, &m_displayTexture);
    glBindTexture(GL_TEXTURE_2D, m_displayTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 
                 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    
    glGenFramebuffers(1, &m_displayFramebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, m_displayFramebuffer);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, 
                           GL_TEXTURE_2D, m_displayTexture, 0);
    
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Renderer::updateStats() {
    static float last_time = Time::getTime();
    static int frame_count = 0;
    
    ++frame_count;
    ++m_drawCalls;
    
    const float current_time = Time::getTime();
    const float delta = current_time - last_time;
    
    if (delta >= 1.0f) {
        m_fps = frame_count / delta;
        frame_count = 0;
        last_time = current_time;
    }
}

// V2 additions
const PathTracing::RenderStats& Renderer::getRenderStats() const {
    return m_pt_pipeline->get_stats();
}

void Renderer::setQuality(PathTracing::Quality quality) {
    auto& config = m_pt_pipeline->config();
    config.quality = quality;
    m_pt_pipeline->set_config(config);
    resetAccumulation();
}

PathTracing::Quality Renderer::getQuality() const {
    return m_pt_pipeline->config().quality;
}

void Renderer::setTileRendering(bool enable) {
    auto& config = m_pt_pipeline->config();
    config.use_tile_rendering = enable;
    m_pt_pipeline->set_config(config);
    resetAccumulation();
}

bool Renderer::isTileRenderingEnabled() const {
    return m_pt_pipeline->config().use_tile_rendering;
}

void Renderer::setAdaptiveSampling(bool enable) {
    auto& config = m_pt_pipeline->config();
    config.use_adaptive_sampling = enable;
    m_pt_pipeline->set_config(config);
}

bool Renderer::isAdaptiveSamplingEnabled() const {
    return m_pt_pipeline->config().use_adaptive_sampling;
}

void Renderer::setTemporalAccumulation(bool enable) {
    auto& config = m_pt_pipeline->config();
    config.enable_temporal_accumulation = enable;
    m_pt_pipeline->set_config(config);
}

bool Renderer::isTemporalAccumulationEnabled() const {
    return m_pt_pipeline->config().enable_temporal_accumulation;
}

void Renderer::setFP16Buffers(bool enable) {
    auto& config = m_pt_pipeline->config();
    config.use_fp16_buffers = enable;
    m_pt_pipeline->set_config(config);
}

bool Renderer::isFP16BuffersEnabled() const {
    return m_pt_pipeline->config().use_fp16_buffers;
}

void Renderer::setBloom(bool enable) {
    auto& config = m_pt_pipeline->config();
    config.enable_bloom = enable;
    m_pt_pipeline->set_config(config);
}

bool Renderer::isBloomEnabled() const {
    return m_pt_pipeline->config().enable_bloom;
}

float Renderer::getBloomIntensity() const {
    return 0.15f; // TODO: Get from post-process stack
}

void Renderer::setBloomIntensity(float) {
    // TODO: Set in post-process stack
}

float Renderer::getBloomThreshold() const {
    return 1.0f; // TODO: Get from post-process stack
}

void Renderer::setBloomThreshold(float) {
    // TODO: Set in post-process stack
}

void Renderer::setDOF(bool enable) {
    auto& config = m_pt_pipeline->config();
    config.enable_dof = enable;
    m_pt_pipeline->set_config(config);
}

bool Renderer::isDOFEnabled() const {
    return m_pt_pipeline->config().enable_dof;
}

float Renderer::getFocusDistance() const {
    return 10.0f; // TODO: Get from DOF pass
}

void Renderer::setFocusDistance(float) {
    // TODO: Set in DOF pass
}

float Renderer::getAperture() const {
    return 0.5f; // TODO: Get from DOF pass
}

void Renderer::setAperture(float) {
    // TODO: Set in DOF pass
}

void Renderer::setAutoExposure(bool enable) {
    auto& config = m_pt_pipeline->config();
    config.enable_auto_exposure = enable;
    m_pt_pipeline->set_config(config);
}

bool Renderer::isAutoExposureEnabled() const {
    return m_pt_pipeline->config().enable_auto_exposure;
}

void Renderer::setVignette(bool enable) {
    auto& config = m_pt_pipeline->config();
    config.enable_vignette = enable;
    m_pt_pipeline->set_config(config);
}

bool Renderer::isVignetteEnabled() const {
    return m_pt_pipeline->config().enable_vignette;
}

void Renderer::setChromaticAberration(bool enable) {
    auto& config = m_pt_pipeline->config();
    config.enable_chromatic_aberration = enable;
    m_pt_pipeline->set_config(config);
}

bool Renderer::isChromaticAberrationEnabled() const {
    return m_pt_pipeline->config().enable_chromatic_aberration;
}

void Renderer::setDenoise(bool enable) {
    auto& config = m_pt_pipeline->config();
    config.enable_denoise = enable;
    m_pt_pipeline->set_config(config);
}

bool Renderer::isDenoiseEnabled() const {
    return m_pt_pipeline->config().enable_denoise;
}

bool Renderer::hasOIDN() const {
#ifdef USE_OIDN
    return true;
#else
    return false;
#endif
}

// Renderer::MemoryStats Renderer::getMemoryStats() const {
//     MemoryStats stats;
//     stats.texture_memory_mb = 28.0f; // Approximate
//     stats.buffer_memory_mb = 2.0f;
//     stats.total_memory_mb = 30.0f;
//     return stats;
// }