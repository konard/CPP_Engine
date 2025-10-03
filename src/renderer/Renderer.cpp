#include "renderer/Renderer.h"
#include "renderer/pathtracing/PathTracingPipeline.h"
#include "scene/Scene.h"
#include "scene/Object.h"
#include "core/Logger.h"
#include "core/Time.h"
#include "debug/MemoryDebugger.h"
#include "utils/ResourceManager.h"
#include <glad/glad.h>
#include <vector>

Renderer::Renderer() {
    MEM_DEBUG_INIT("Renderer");
    
    LOG_INFO("Initializing Renderer...");
    
    MEM_DEBUG_CALL("PathTracingPipeline::create", "Creating path tracing pipeline");
    m_pt_pipeline = std::make_unique<PathTracing::PathTracingPipeline>();
    MEM_DEBUG_PARAM("pipeline_address", std::to_string(reinterpret_cast<uintptr_t>(m_pt_pipeline.get())));
    MEM_DEBUG_RETURN();
    
    MEM_DEBUG_CALL("PathTracingPipeline::initialize", "Initializing pipeline");
    MEM_DEBUG_PARAM("width", std::to_string(static_cast<int>(m_viewportSize.x)));
    MEM_DEBUG_PARAM("height", std::to_string(static_cast<int>(m_viewportSize.y)));
    m_pt_pipeline->initialize(
        static_cast<int>(m_viewportSize.x),
        static_cast<int>(m_viewportSize.y)
    );
    MEM_DEBUG_RETURN();
    
    PathTracing::PipelineConfig config;
    config.quality = PathTracing::Quality::Interactive;
    config.max_bounces = 8;
    config.target_spp = 32;
    config.enable_denoise = true;
    config.enable_bloom = true;
    config.enable_dof = false;
    config.enable_auto_exposure = true;
    
    MEM_DEBUG_CALL("PathTracingPipeline::set_config", "Setting pipeline configuration");
    m_pt_pipeline->set_config(config);
    MEM_DEBUG_RETURN();
    
    MEM_DEBUG_CALL("createGrid", "Creating grid geometry");
    createGrid();
    MEM_DEBUG_RETURN();
    
    MEM_DEBUG_CALL("createDisplayTexture", "Creating display texture");
    createDisplayTexture();
    MEM_DEBUG_RETURN();
    
    MEM_DEBUG_CALL("loadShaders", "Loading shader programs");
    loadShaders();
    MEM_DEBUG_RETURN();
    
    LOG_INFO("Renderer initialized successfully");
    
    MEM_DEBUG_RETURN();
}

Renderer::~Renderer() {
    if (m_displayTexture) glDeleteTextures(1, &m_displayTexture);
    if (m_displayFramebuffer) glDeleteFramebuffers(1, &m_displayFramebuffer);
    if (m_gridVAO) glDeleteVertexArrays(1, &m_gridVAO);
    if (m_gridVBO) glDeleteBuffers(1, &m_gridVBO);
    if (m_gridIBO) glDeleteBuffers(1, &m_gridIBO);
    
    LOG_INFO("Renderer destroyed");
}

void Renderer::clear() {
    glClearColor(0.05f, 0.05f, 0.05f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void Renderer::reloadShaders() {
    LOG_INFO("Reloading all shaders...");
    
    ResourceManager::instance().clearShaders();
    loadShaders();
    
    if (m_pt_pipeline) {
        resetAccumulation();
    }
    
    LOG_INFO("Shaders reloaded successfully");
}

void Renderer::loadShaders() {
    m_wireframeShader = ResourceManager::instance().loadShader(
        "wireframe",
        "shaders/wireframe.vert",
        "shaders/wireframe.frag"
    );
    
    m_gridShader = ResourceManager::instance().loadShader(
        "grid",
        "shaders/grid.vert",
        "shaders/grid.frag"
    );
    
    m_outlineShader = ResourceManager::instance().loadShader(
        "outline",
        "shaders/outline.vert",
        "shaders/outline.frag"
    );
}

void Renderer::render(const Scene& scene, const MiniGPU::CameraBase& camera) {
    MEM_DEBUG_CALL("Renderer::render", "Main render loop");
    
    static int frame_number = 0;
    MemoryDebugger::instance().begin_frame(frame_number++);
    
    clear();
    
    switch (m_renderMode) {
        case RenderMode::PathTracing:
        case RenderMode::Lit: {
            MEM_DEBUG_CALL("PathTracingPipeline::render", "Path tracing pass");
            m_pt_pipeline->render(scene, camera);
            MEM_DEBUG_RETURN();
            break;
        }
        
        case RenderMode::Wireframe: {
            MEM_DEBUG_CALL("renderWireframeMode", "Wireframe debug mode");
            renderWireframeMode(scene, camera);
            MEM_DEBUG_RETURN();
            break;
        }
        
        default:
            break;
    }
    
    if (m_showGrid && m_gridShader && m_gridShader->isValid()) {
        MEM_DEBUG_CALL("renderGrid", "Grid overlay");
        renderGrid(camera);
        MEM_DEBUG_RETURN();
    }
    
    updateStats();
    
    MemoryDebugger::instance().end_frame();
    MEM_DEBUG_RETURN();
}

void Renderer::setViewportSize(int width, int height) {
    if (width <= 0 || height <= 0) return;
    if (width == static_cast<int>(m_viewportSize.x) && 
        height == static_cast<int>(m_viewportSize.y)) return;
    
    m_viewportSize.x = static_cast<float>(width);
    m_viewportSize.y = static_cast<float>(height);
    
    m_pt_pipeline->resize(width, height);
    createDisplayTexture();
    
    LOG_INFO("Viewport resized: {}x{}", width, height);
}

void Renderer::setRenderMode(RenderMode mode) {
    if (m_renderMode != mode) {
        m_renderMode = mode;
        if (mode == RenderMode::PathTracing || mode == RenderMode::Lit) {
            resetAccumulation();
        }
        LOG_INFO("Render mode changed to {}", static_cast<int>(mode));
    }
}

void Renderer::setSamplesPerPixel(int spp) {
    auto& config = m_pt_pipeline->config();
    if (config.target_spp != spp) {
        config.target_spp = spp;
        resetAccumulation();
    }
}

void Renderer::setMaxBounces(int bounces) {
    auto& config = m_pt_pipeline->config();
    if (config.max_bounces != bounces) {
        config.max_bounces = bounces;
        resetAccumulation();
    }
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
    m_pt_pipeline->reset_accumulation();
}

void Renderer::renderSelectionOutline(const Object& object, const MiniGPU::CameraBase& camera) {
    if (!m_outlineShader || !m_outlineShader->isValid()) return;
    
    renderOutline(object, camera, Vec3{1.0f, 0.6f, 0.0f}, 3.0f);
}

void Renderer::renderHoverOutline(const Object& object, const MiniGPU::CameraBase& camera) {
    if (!m_outlineShader || !m_outlineShader->isValid()) return;
    
    renderOutline(object, camera, Vec3{0.3f, 0.7f, 1.0f}, 2.0f);
}

void Renderer::renderOutline(const Object& object, const MiniGPU::CameraBase& camera,
                             const Vec3& color, float thickness) {
    glEnable(GL_STENCIL_TEST);
    glClear(GL_STENCIL_BUFFER_BIT);
    
    // First pass: render object to stencil
    glStencilFunc(GL_ALWAYS, 1, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    glStencilMask(0xFF);
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    
    renderObjectGeometry(object, camera);
    
    // Second pass: render outline
    glStencilFunc(GL_NOTEQUAL, 1, 0xFF);
    glStencilMask(0x00);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    
    m_outlineShader->use();
    m_outlineShader->setMat4("u_view", camera.get_view_matrix());         
    m_outlineShader->setMat4("u_projection", camera.get_projection_matrix()); 
    m_outlineShader->setVec3("u_outlineColor", color);
    m_outlineShader->setFloat("u_thickness", thickness);
    
    renderObjectGeometry(object, camera);
    
    m_outlineShader->unuse();
    glDisable(GL_STENCIL_TEST);
}

void Renderer::renderObjectGeometry(const Object& object, const MiniGPU::CameraBase& camera) {
    // Render object mesh (simplified for now)
    // TODO: integrate with proper mesh system
}

void Renderer::createGrid() {
    MEM_DEBUG_FUNCTION();
    
    constexpr int grid_size = 20;
    constexpr float cell_size = 1.0f;
    
    std::vector<float> vertices;
    std::vector<unsigned int> indices;

    
    for (int i = -grid_size; i <= grid_size; ++i) {
        float pos = i * cell_size;
        
        vertices.push_back(pos);
        vertices.push_back(0.0f);
        vertices.push_back(-grid_size * cell_size);
        
        vertices.push_back(pos);
        vertices.push_back(0.0f);
        vertices.push_back(grid_size * cell_size);
        
        vertices.push_back(-grid_size * cell_size);
        vertices.push_back(0.0f);
        vertices.push_back(pos);
        
        vertices.push_back(grid_size * cell_size);
        vertices.push_back(0.0f);
        vertices.push_back(pos);
    }
    
    for (unsigned int i = 0; i < vertices.size() / 3; ++i) {
        indices.push_back(i);
    }
    
    glGenVertexArrays(1, &m_gridVAO);
    MemoryDebugger::instance().track_gl_vao(m_gridVAO, "GridVAO");
    
    glGenBuffers(1, &m_gridVBO);
    size_t vbo_size = vertices.size() * sizeof(float);
    MemoryDebugger::instance().track_gl_buffer(m_gridVBO, "GridVBO", vbo_size);
    
    glGenBuffers(1, &m_gridIBO);
    size_t ibo_size = indices.size() * sizeof(unsigned int);
    MemoryDebugger::instance().track_gl_buffer(m_gridIBO, "GridIBO", ibo_size);
    
    glBindVertexArray(m_gridVAO);
    glBindBuffer(GL_ARRAY_BUFFER, m_gridVBO);
    glBufferData(GL_ARRAY_BUFFER, vbo_size, vertices.data(), GL_STATIC_DRAW);
    
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_gridIBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, ibo_size, indices.data(), GL_STATIC_DRAW);
    
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);
    
    glBindVertexArray(0);
    
    m_gridIndexCount = static_cast<int>(indices.size());
    
    LOG_INFO("Grid created with {} vertices", vertices.size() / 3);
    
    MEM_DEBUG_RETURN();
}

void Renderer::createDisplayTexture() {
    MEM_DEBUG_FUNCTION();
    
    if (m_displayTexture) {
        MemoryDebugger::instance().untrack_gl_object(m_displayTexture);
        glDeleteTextures(1, &m_displayTexture);
        
        MemoryDebugger::instance().untrack_gl_object(m_displayFramebuffer);
        glDeleteFramebuffers(1, &m_displayFramebuffer);
    }
    
    int width = static_cast<int>(m_viewportSize.x);
    int height = static_cast<int>(m_viewportSize.y);
    
    glGenTextures(1, &m_displayTexture);
    size_t tex_size = width * height * 4; // RGBA8
    MemoryDebugger::instance().track_gl_texture(m_displayTexture, 
        "DisplayTexture", width, height, tex_size);
    
    glBindTexture(GL_TEXTURE_2D, m_displayTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height,
                 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindTexture(GL_TEXTURE_2D, 0);
    
    glGenFramebuffers(1, &m_displayFramebuffer);
    MemoryDebugger::instance().track_gl_framebuffer(m_displayFramebuffer, "DisplayFramebuffer");
    
    glBindFramebuffer(GL_FRAMEBUFFER, m_displayFramebuffer);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, 
                           GL_TEXTURE_2D, m_displayTexture, 0);
    
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        LOG_ERROR("Display framebuffer incomplete");
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    
    MEM_DEBUG_RETURN();
}

void Renderer::renderGrid(const MiniGPU::CameraBase& camera) {
    if (!m_gridVAO || m_gridIndexCount == 0) return;
    
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    m_gridShader->use();
    m_gridShader->setMat4("u_view", camera.get_view_matrix());         
    m_gridShader->setMat4("u_projection", camera.get_projection_matrix());
    m_gridShader->setVec3("u_cameraPos", camera.get_position());      
    m_gridShader->setFloat("u_fadeDistance", 50.0f);
    
    glBindVertexArray(m_gridVAO);
    glDrawElements(GL_LINES, m_gridIndexCount, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
    
    m_gridShader->unuse();
    glDisable(GL_BLEND);
    
    m_drawCalls++;
}

void Renderer::renderWireframeMode(const Scene& scene, const MiniGPU::CameraBase& camera) {
    if (!m_wireframeShader || !m_wireframeShader->isValid()) return;
    
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    
    m_wireframeShader->use();
    m_wireframeShader->setMat4("u_view", camera.get_view_matrix());         
    m_wireframeShader->setMat4("u_projection", camera.get_projection_matrix()); 
    m_wireframeShader->setVec3("u_wireframeColor", Vec3{0.2f, 0.8f, 0.4f});
    
    for (const auto& object : scene.getObjects()) {
        Mat4 model = object->getTransform().getMatrix();
        m_wireframeShader->setMat4("u_model", model);
        renderObjectGeometry(*object, camera);
        m_drawCalls++;
    }
    
    m_wireframeShader->unuse();
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
}

void Renderer::renderNormalsMode(const Scene& scene, const MiniGPU::CameraBase& camera) {
    // TODO: implement normals visualization shader
}

void Renderer::renderDepthMode(const Scene& scene, const MiniGPU::CameraBase& camera) {
    // TODO: implement depth visualization shader
}

void Renderer::updateStats() {
    static float last_time = 0.0f;
    float current_time = Time::time();
    float delta = current_time - last_time;
    
    if (delta > 0.0f) {
        m_fps = 1.0f / delta;
    }
    
    last_time = current_time;
    m_drawCalls = 0;
}