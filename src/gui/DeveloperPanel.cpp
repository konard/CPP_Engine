#include "gui/DeveloperPanel.h"
#include "debug/MemoryDebugger.h"
#include "renderer/Renderer.h"
#include "scene/Scene.h"
#include "scene/Object.h"
#include "scene/CameraBase.h"
#include "core/Logger.h"

#include <imgui.h>
#include <glad/glad.h>

DeveloperPanel::DeveloperPanel(Renderer* renderer)
    : m_renderer(renderer), m_scene(nullptr), m_camera(nullptr) {
}

void DeveloperPanel::show(Scene& scene, MiniGPU::CameraBase& camera) {
    m_scene = &scene;
    m_camera = &camera;
    
    ImGui::Begin("Developer Tools", nullptr, ImGuiWindowFlags_MenuBar);
    
    if (ImGui::BeginMenuBar()) {
        if (ImGui::MenuItem("Refresh")) {
            query_opengl_state();
        }
        ImGui::Checkbox("Auto-refresh", &m_autoRefresh);
        
        if (ImGui::MenuItem("Copy All Stats")) {
            copy_all_stats_to_clipboard();
        }
        
        ImGui::EndMenuBar();
    }
    
    if (ImGui::BeginTabBar("DevToolsTabs")) {
        if (ImGui::BeginTabItem("Framebuffers")) {
            show_framebuffer_viewer();
            ImGui::EndTabItem();
        }
        
        if (ImGui::BeginTabItem("Renderer Stats")) {
            show_renderer_stats();
            ImGui::EndTabItem();
        }
        
        if (ImGui::BeginTabItem("Pipeline Deep Dive")) {
            show_pipeline_deep_dive();
            ImGui::EndTabItem();
        }
        
        if (ImGui::BeginTabItem("OpenGL State")) {
            show_opengl_state();
            ImGui::EndTabItem();
        }
        
        if (ImGui::BeginTabItem("Performance")) {
            show_performance_profiler();
            ImGui::EndTabItem();
        }
        
        if (ImGui::BeginTabItem("Memory Debugger")) {
            show_memory_debugger();  
            ImGui::EndTabItem();
        }
        
        if (ImGui::BeginTabItem("Memory Usage")) {
            show_memory_usage();
            ImGui::EndTabItem();
        }
        
        if (ImGui::BeginTabItem("Shaders")) {
            show_shader_inspector();
            ImGui::EndTabItem();
        }
        
        if (ImGui::BeginTabItem("Scene Graph")) {
            show_scene_graph();
            ImGui::EndTabItem();
        }
        
        ImGui::EndTabBar();
    }
    
    ImGui::End();
    
    if (m_autoRefresh) {
        query_opengl_state();
    }
}

void DeveloperPanel::show_framebuffer_viewer() {
    ImGui::Text("Framebuffer Previews");
    ImGui::Separator();
    
    ImGui::SliderFloat("Preview Scale", &m_previewScale, 0.1f, 1.0f, "%.2f");
    ImGui::Checkbox("Show Color", &m_showColorAttachments);
    ImGui::SameLine();
    ImGui::Checkbox("Show Depth", &m_showDepthAttachments);
    
    ImGui::Separator();
    
    // Main viewport framebuffer
    if (m_showColorAttachments) {
        unsigned int viewportTex = m_renderer->getDisplayTexture();
        if (viewportTex != 0) {
            int w = static_cast<int>(m_renderer->getViewportSize().x);
            int h = static_cast<int>(m_renderer->getViewportSize().y);
            draw_texture_preview(viewportTex, "Viewport Color (LDR Output)", w, h);
        }
    }
    
    ImGui::Spacing();
    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "PathTracer Pipeline Buffers:");
    
    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), 
                      "To expose internal textures:");
    ImGui::BulletText("Add getters in PathTracingPipeline for radiance_texture");
    ImGui::BulletText("Add getters for accumulated_texture (HDR)");
    ImGui::BulletText("Add getters for denoised_texture");
    ImGui::BulletText("Then uncomment preview code below");
    
    // Example for future implementation:
    // unsigned int radianceTex = m_renderer->getPathTracerRadianceTexture();
    // if (radianceTex != 0) {
    //     draw_texture_preview(radianceTex, "Radiance (HDR)", width, height);
    // }
}

void DeveloperPanel::draw_texture_preview(unsigned int texture_id,
                                          const char* label,
                                          int width, int height,
                                          bool is_depth) {
    ImGui::PushID(texture_id);
    
    ImGui::Text("%s (%dx%d)", label, width, height);
    
    // Add copy button
    ImGui::SameLine();
    if (ImGui::SmallButton("Copy Info")) {
        char buffer[256];
        snprintf(buffer, sizeof(buffer), "Texture: %s\nID: %u\nResolution: %dx%d\nType: %s",
                label, texture_id, width, height, is_depth ? "Depth" : "Color");
        ImGui::SetClipboardText(buffer);
    }
    
    float preview_w = width * m_previewScale;
    float preview_h = height * m_previewScale;
    
    ImTextureID tex = reinterpret_cast<ImTextureID>(static_cast<uintptr_t>(texture_id));
    ImGui::Image(tex, ImVec2(preview_w, preview_h), 
                 ImVec2(0, 1), ImVec2(1, 0));  // Flip Y for OpenGL
    
    if (ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        ImGui::Text("Texture ID: %u", texture_id);
        ImGui::Text("Resolution: %dx%d", width, height);
        ImGui::Text("Type: %s", is_depth ? "Depth" : "Color");
        ImGui::Text("Click 'Copy Info' to copy details");
        ImGui::EndTooltip();
    }
    
    ImGui::Spacing();
    ImGui::PopID();
}

void DeveloperPanel::show_renderer_stats() {
    ImGui::Text("Render Statistics");
    ImGui::SameLine();
    if (ImGui::SmallButton("Copy Stats")) {
        copy_renderer_stats();
    }
    ImGui::Separator();
    
    // FPS and frame time
    float fps = m_renderer->getFPS();
    float frame_time = (fps > 0.0f) ? (1000.0f / fps) : 0.0f;
    
    ImGui::Text("FPS: %.1f", fps);
    ImGui::SameLine();
    ImGui::TextColored(
        frame_time < 16.6f ? ImVec4(0.0f, 1.0f, 0.0f, 1.0f) : ImVec4(1.0f, 0.5f, 0.0f, 1.0f),
        "(%.2f ms)", frame_time
    );
    
    // Frame time budget visualization
    float budget_60fps = 16.6f;
    float budget_usage = frame_time / budget_60fps;
    ImGui::ProgressBar(budget_usage, ImVec2(-1, 0), "");
    ImGui::SameLine(0, 5);
    ImGui::Text("60 FPS Budget");
    
    ImGui::Separator();
    
    // Draw calls
    ImGui::Text("Draw Calls: %d", m_renderer->getDrawCalls());
    
    ImGui::Separator();
    
    // Render mode
    const char* mode_names[] = {"Path Tracing", "Wireframe", "Normals", "Depth", "Lit"};
    int mode = static_cast<int>(m_renderer->getRenderMode());
    ImGui::Text("Render Mode: %s", mode_names[mode]);
    
    // Viewport resolution
    Vec2 vp = m_renderer->getViewportSize();
    ImGui::Text("Viewport: %.0fx%.0f (%.1f MP)", vp.x, vp.y, (vp.x * vp.y) / 1000000.0f);
    
    ImGui::Separator();
    
    // Path tracing specific stats
    if (m_renderer->getRenderMode() == RenderMode::PathTracing || 
        m_renderer->getRenderMode() == RenderMode::Lit) {
        ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "Path Tracing:");
        ImGui::Indent();
        
        int spp = m_renderer->getSamplesPerPixel();
        int accumulated = m_renderer->getAccumulatedSamples();
        int bounces = m_renderer->getMaxBounces();
        
        ImGui::Text("Target SPP: %d", spp);
        ImGui::Text("Accumulated: %d / %d", accumulated, spp);
        
        float progress = (accumulated > 0 && spp > 0) ? (float)accumulated / (float)spp : 0.0f;
        ImGui::ProgressBar(progress, ImVec2(-1, 0));
        
        ImGui::Text("Max Bounces: %d", bounces);
        
        // Quality indicator
        if (accumulated >= spp) {
            ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "Status: Converged");
        } else if (accumulated > spp / 2) {
            ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "Status: Refining...");
        } else {
            ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.0f, 1.0f), "Status: Accumulating...");
        }
        
        ImGui::Unindent();
    }
    
    ImGui::Separator();
    
    // Scene info
    if (m_scene) {
        ImGui::Text("Scene Objects: %zu", m_scene->getObjects().size());
        
        // Count by type
        int spheres = 0, cubes = 0, planes = 0, others = 0;
        for (const auto& obj : m_scene->getObjects()) {
            switch (obj->getType()) {
                case ObjectType::Sphere: spheres++; break;
                case ObjectType::Cube: cubes++; break;
                case ObjectType::Plane: planes++; break;
                default: others++; break;
            }
        }
        
        ImGui::Indent();
        ImGui::Text("Spheres: %d", spheres);
        ImGui::Text("Cubes: %d", cubes);
        ImGui::Text("Planes: %d", planes);
        if (others > 0) ImGui::Text("Others: %d", others);
        ImGui::Unindent();
    }
    
    ImGui::Separator();
    
    // Grid
    ImGui::Checkbox("Show Grid", &m_showGrid);
    if (m_showGrid != m_renderer->getShowGrid()) {
        m_renderer->setShowGrid(m_showGrid);
    }
}

void DeveloperPanel::show_pipeline_deep_dive() {
    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "Rendering Pipeline Analysis");
    ImGui::Separator();
    
    if (ImGui::CollapsingHeader("1. Path Tracing Pass", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Indent();
        ImGui::TextWrapped("PathTracerCore::trace() - Main ray tracing compute");
        ImGui::BulletText("Converts Scene objects to GPU-friendly structures");
        ImGui::BulletText("Uploads camera matrices (view, projection, inverse)");
        ImGui::BulletText("Uploads scene geometry (spheres, planes, cubes)");
        ImGui::BulletText("Renders to HDR RGBA32F radiance texture");
        ImGui::BulletText("Uses fullscreen quad + fragment shader");
        
        ImGui::Spacing();
        ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "Key Uniforms:");
        ImGui::BulletText("u_samplesPerPixel: %d", m_renderer->getSamplesPerPixel());
        ImGui::BulletText("u_maxBounces: %d", m_renderer->getMaxBounces());
        ImGui::BulletText("u_frameIndex: Progressive accumulation counter");
        
        ImGui::Unindent();
    }
    
    if (ImGui::CollapsingHeader("2. Temporal Accumulation", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Indent();
        ImGui::TextWrapped("TemporalAccumulator::accumulate() - Blends frames over time");
        ImGui::BulletText("Reprojects previous frame using motion vectors");
        ImGui::BulletText("Blends current with history (exponential moving average)");
        ImGui::BulletText("Handles camera movement and scene changes");
        ImGui::BulletText("Outputs to accumulated_texture (HDR)");
        
        ImGui::Spacing();
        ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "Blend Factor:");
        int samples = m_renderer->getAccumulatedSamples();
        float alpha = samples > 0 ? 1.0f / static_cast<float>(samples + 1) : 1.0f;
        ImGui::BulletText("Alpha: %.4f (1/%d)", alpha, samples + 1);
        
        ImGui::Unindent();
    }
    
    if (ImGui::CollapsingHeader("3. Denoising Pass")) {
        ImGui::Indent();
        ImGui::TextWrapped("OIDNDenoiser::denoise() or SpatialDenoiser::denoise()");
        ImGui::BulletText("Active when samples < 64");
        ImGui::BulletText("Downloads texture from GPU to CPU (OIDN)");
        ImGui::BulletText("Applies Intel Open Image Denoise filter");
        ImGui::BulletText("Uploads result back to GPU");
        ImGui::BulletText("OR: Spatial bilateral filter (GPU-based)");
        
        ImGui::Spacing();
        bool denoise_active = m_renderer->getAccumulatedSamples() < 64;
        ImGui::TextColored(denoise_active ? ImVec4(0.0f, 1.0f, 0.0f, 1.0f) : ImVec4(0.5f, 0.5f, 0.5f, 1.0f),
                          "Denoiser: %s", denoise_active ? "ACTIVE" : "BYPASSED");
        
        ImGui::Unindent();
    }
    
    if (ImGui::CollapsingHeader("4. Post-Processing Stack", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Indent();
        ImGui::TextWrapped("PostProcessStack::apply() - HDR to LDR conversion");
        
        ImGui::Spacing();
        ImGui::Text("Sub-passes:");
        ImGui::BulletText("Auto Exposure (compute average luminance)");
        ImGui::BulletText("Bloom (extract bright areas, blur, composite)");
        ImGui::BulletText("Tone Mapping (ACES or Reinhard)");
        ImGui::BulletText("Gamma Correction (linear to sRGB)");
        ImGui::BulletText("Depth of Field (optional)");
        
        ImGui::Spacing();
        ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "Current Settings:");
        ImGui::BulletText("Exposure: %.2f", m_renderer->getExposure());
        ImGui::BulletText("Tone Map: %s", m_renderer->isACESToneMapEnabled() ? "ACES" : "Reinhard");
        
        ImGui::Unindent();
    }
    
    if (ImGui::CollapsingHeader("5. Final Output")) {
        ImGui::Indent();
        ImGui::TextWrapped("Output: LDR RGBA8 texture");
        ImGui::BulletText("Format: GL_RGBA8 (8-bit per channel)");
        ImGui::BulletText("Color Space: sRGB");
        ImGui::BulletText("Displayed in Viewport via ImGui::Image()");
        
        Vec2 vp = m_renderer->getViewportSize();
        ImGui::BulletText("Resolution: %.0fx%.0f", vp.x, vp.y);
        ImGui::BulletText("Texture ID: %u", m_renderer->getDisplayTexture());
        
        ImGui::Unindent();
    }
    
    ImGui::Separator();
    
    if (ImGui::CollapsingHeader("Performance Breakdown")) {
        ImGui::Indent();
        ImGui::TextWrapped("Estimated time distribution (typical frame):");
        
        float total_ms = 1000.0f / (m_renderer->getFPS() > 0 ? m_renderer->getFPS() : 60.0f);
        
        ImGui::BulletText("Path Tracing: ~%.1f ms (70%%)", total_ms * 0.7f);
        ImGui::BulletText("Accumulation: ~%.1f ms (5%%)", total_ms * 0.05f);
        ImGui::BulletText("Denoising: ~%.1f ms (15%%)", total_ms * 0.15f);
        ImGui::BulletText("Post-Process: ~%.1f ms (10%%)", total_ms * 0.1f);
        
        ImGui::Spacing();
        ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.0f, 1.0f), 
                          "Note: Add GPU timers for accurate measurements!");
        
        ImGui::Unindent();
    }
    
    ImGui::Separator();
    
    if (ImGui::Button("Copy Pipeline Info")) {
        copy_pipeline_info();
    }
}

void DeveloperPanel::show_opengl_state() {
    ImGui::Text("OpenGL State Inspector");
    ImGui::SameLine();
    if (ImGui::SmallButton("Copy GL State")) {
        copy_gl_state();
    }
    ImGui::Separator();
    
    query_opengl_state();
    
    // Render states
    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "Render States:");
    ImGui::Columns(2, "glstates");
    
    ImGui::Text("Depth Test:"); ImGui::NextColumn();
    ImGui::TextColored(m_glState.depth_test ? ImVec4(0.0f, 1.0f, 0.0f, 1.0f) : ImVec4(0.5f, 0.5f, 0.5f, 1.0f),
                      "%s", m_glState.depth_test ? "ON" : "OFF");
    ImGui::NextColumn();
    
    ImGui::Text("Blending:"); ImGui::NextColumn();
    ImGui::TextColored(m_glState.blend ? ImVec4(0.0f, 1.0f, 0.0f, 1.0f) : ImVec4(0.5f, 0.5f, 0.5f, 1.0f),
                      "%s", m_glState.blend ? "ON" : "OFF");
    ImGui::NextColumn();
    
    ImGui::Text("Face Culling:"); ImGui::NextColumn();
    ImGui::TextColored(m_glState.cull_face ? ImVec4(0.0f, 1.0f, 0.0f, 1.0f) : ImVec4(0.5f, 0.5f, 0.5f, 1.0f),
                      "%s", m_glState.cull_face ? "ON" : "OFF");
    ImGui::NextColumn();
    
    ImGui::Text("Scissor Test:"); ImGui::NextColumn();
    ImGui::TextColored(m_glState.scissor_test ? ImVec4(0.0f, 1.0f, 0.0f, 1.0f) : ImVec4(0.5f, 0.5f, 0.5f, 1.0f),
                      "%s", m_glState.scissor_test ? "ON" : "OFF");
    ImGui::NextColumn();
    
    ImGui::Columns(1);
    ImGui::Separator();
    
    // Viewport
    ImGui::Text("Viewport: [%d, %d, %d, %d]", 
               m_glState.viewport[0], m_glState.viewport[1],
               m_glState.viewport[2], m_glState.viewport[3]);
    
    // Polygon mode
    const char* poly_mode_str[] = {"Point", "Line", "Fill"};
    int front_mode = m_glState.polygon_mode[0] - GL_POINT;
    int back_mode = m_glState.polygon_mode[1] - GL_POINT;
    
    ImGui::Text("Polygon Mode: Front=%s, Back=%s",
               poly_mode_str[front_mode],
               poly_mode_str[back_mode]);
    
    ImGui::Separator();
    
    // Bound objects
    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "Bound Objects:");
    ImGui::BulletText("VAO: %d", m_glState.bound_vao);
    ImGui::BulletText("FBO: %d", m_glState.bound_fbo);
    ImGui::BulletText("Active Texture: GL_TEXTURE%d", m_glState.active_texture);
    
    ImGui::Separator();
    
    // OpenGL version
    const GLubyte* vendor = glGetString(GL_VENDOR);
    const GLubyte* renderer = glGetString(GL_RENDERER);
    const GLubyte* version = glGetString(GL_VERSION);
    const GLubyte* glsl = glGetString(GL_SHADING_LANGUAGE_VERSION);
    
    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "GPU Info:");
    ImGui::BulletText("Vendor: %s", vendor);
    ImGui::BulletText("Renderer: %s", renderer);
    ImGui::BulletText("OpenGL: %s", version);
    ImGui::BulletText("GLSL: %s", glsl);
    
    // Max texture size
    int max_texture_size;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &max_texture_size);
    ImGui::BulletText("Max Texture Size: %d", max_texture_size);
    
    // Max viewport dims
    int max_viewport_dims[2];
    glGetIntegerv(GL_MAX_VIEWPORT_DIMS, max_viewport_dims);
    ImGui::BulletText("Max Viewport: %dx%d", max_viewport_dims[0], max_viewport_dims[1]);
}

void DeveloperPanel::query_opengl_state() {
    m_glState.depth_test = glIsEnabled(GL_DEPTH_TEST);
    m_glState.blend = glIsEnabled(GL_BLEND);
    m_glState.cull_face = glIsEnabled(GL_CULL_FACE);
    m_glState.scissor_test = glIsEnabled(GL_SCISSOR_TEST);
    
    glGetIntegerv(GL_VIEWPORT, m_glState.viewport);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &m_glState.active_texture);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &m_glState.bound_vao);
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &m_glState.bound_fbo);
    glGetIntegerv(GL_POLYGON_MODE, m_glState.polygon_mode);
    
    m_glState.active_texture -= GL_TEXTURE0;
}

void DeveloperPanel::show_performance_profiler() {
    ImGui::Text("Performance Profiler");
    ImGui::Separator();
    
    if (ImGui::Button("Clear Profile Data")) {
        m_profileData.clear();
    }
    
    ImGui::Spacing();
    
    if (m_profileData.empty()) {
        ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f),
                          "No profile data. Use begin_profile()/end_profile() in your code.");
        
        ImGui::Spacing();
        ImGui::TextWrapped("To add profiling:\n"
                          "1. Call m_devPanel->begin_profile(\"Section Name\");\n"
                          "2. ... your code ...\n"
                          "3. Call m_devPanel->end_profile();");
        return;
    }
    
    ImGui::Text("Last Frame: %.2f ms", m_lastFrameTime);
    ImGui::Separator();
    
    for (const auto& entry : m_profileData) {
        ImGui::Indent(entry.depth * 20.0f);
        
        ImVec4 color = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
        if (entry.time_ms > 16.6f) color = ImVec4(1.0f, 0.3f, 0.3f, 1.0f);
        else if (entry.time_ms > 8.0f) color = ImVec4(1.0f, 0.8f, 0.2f, 1.0f);
        
        ImGui::TextColored(color, "%s: %.3f ms", entry.name.c_str(), entry.time_ms);
        
        ImGui::Unindent(entry.depth * 20.0f);
    }
}

void DeveloperPanel::show_memory_usage() {
    ImGui::Text("Memory Usage (Estimated)");
    ImGui::SameLine();
    if (ImGui::SmallButton("Refresh")) {
        estimate_memory_usage();
    }
    ImGui::Separator();
    
    estimate_memory_usage();
    
    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "GPU Memory Breakdown:");
    
    ImGui::Spacing();
    
    // Textures
    ImGui::BulletText("Textures: %.2f MB (%d objects)", 
                     m_memoryStats.textures_bytes / (1024.0f * 1024.0f),
                     m_memoryStats.texture_count);
    
    // Buffers
    ImGui::BulletText("Buffers: %.2f MB (%d objects)",
                     m_memoryStats.buffers_bytes / (1024.0f * 1024.0f),
                     m_memoryStats.buffer_count);
    
    ImGui::Separator();
    
    // Total
    float total_mb = m_memoryStats.total_bytes / (1024.0f * 1024.0f);
    ImGui::Text("Total Estimated GPU Memory: %.2f MB", total_mb);
    
    ImGui::Spacing();
    
    // Progress bar for visual
    float max_estimate = 2048.0f; // Assume 2GB typical GPU
    float usage = total_mb / max_estimate;
    ImGui::ProgressBar(usage, ImVec2(-1, 0));
    
    ImGui::Spacing();
    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f),
                      "Note: Add memory tracking in Texture/Buffer classes for accuracy");
}

void DeveloperPanel::estimate_memory_usage() {
    m_memoryStats.textures_bytes = 0;
    m_memoryStats.buffers_bytes = 0;
    m_memoryStats.texture_count = 0;
    m_memoryStats.buffer_count = 0;
    
    // Estimate based on viewport size
    Vec2 vp = m_renderer->getViewportSize();
    int width = static_cast<int>(vp.x);
    int height = static_cast<int>(vp.y);
    
    // Main textures used in pipeline
    // 1. Radiance (RGBA32F)
    m_memoryStats.textures_bytes += width * height * 4 * 4;
    m_memoryStats.texture_count++;
    
    // 2. Accumulated (RGBA32F)
    m_memoryStats.textures_bytes += width * height * 4 * 4;
    m_memoryStats.texture_count++;
    
    // 3. History (RGBA32F)
    m_memoryStats.textures_bytes += width * height * 4 * 4;
    m_memoryStats.texture_count++;
    
    // 4. Denoised (RGBA32F)
    m_memoryStats.textures_bytes += width * height * 4 * 4;
    m_memoryStats.texture_count++;
    
    // 5. LDR Output (RGBA8)
    m_memoryStats.textures_bytes += width * height * 4;
    m_memoryStats.texture_count++;
    
    // 6. Motion vectors (RG16F)
    m_memoryStats.textures_bytes += width * height * 2 * 2;
    m_memoryStats.texture_count++;
    
    // Bloom textures (estimate 3 mip levels)
    for (int i = 0; i < 3; i++) {
        int mip_w = width >> (i + 1);
        int mip_h = height >> (i + 1);
        m_memoryStats.textures_bytes += mip_w * mip_h * 4 * 4; // RGBA16F
        m_memoryStats.texture_count++;
    }
    
    // Buffers (VBO, IBO)
    // Grid buffer
    m_memoryStats.buffers_bytes += 1024 * 12; // ~1k vertices
    m_memoryStats.buffer_count++;
    
    // Fullscreen quad
    m_memoryStats.buffers_bytes += 6 * 4 * 4; // 6 vertices, 4 floats
    m_memoryStats.buffer_count++;
    
    m_memoryStats.total_bytes = m_memoryStats.textures_bytes + m_memoryStats.buffers_bytes;
}

void DeveloperPanel::show_shader_inspector() {
    ImGui::Text("Shader Inspector");
    ImGui::Separator();
    
    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f),
                      "Shader introspection not yet fully implemented.");
    
    ImGui::Spacing();
    
    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "Active Shaders:");
    ImGui::BulletText("pathtracer_advanced.frag - Main ray tracing");
    ImGui::BulletText("temporal_accumulation.frag - Frame blending");
    ImGui::BulletText("spatial_denoise.frag - Bilateral filter");
    ImGui::BulletText("tonemap.frag - HDR to LDR conversion");
    ImGui::BulletText("bloom_extract.frag - Bright pass");
    ImGui::BulletText("bloom_blur.frag - Gaussian blur");
    ImGui::BulletText("grid.frag - Infinite grid");
    ImGui::BulletText("wireframe.frag - Debug wireframe");
    
    ImGui::Spacing();
    ImGui::Separator();
    
    if (ImGui::Button("Reload All Shaders (F5)")) {
        m_renderer->reloadShaders();
    }
    
    ImGui::Spacing();
    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "Features to add:");
    ImGui::BulletText("List all loaded shaders from ResourceManager");
    ImGui::BulletText("Show active shader for current pass");
    ImGui::BulletText("Display uniform values in real-time");
    ImGui::BulletText("Shader compilation errors/warnings");
    ImGui::BulletText("Hot reload individual shaders");
}

void DeveloperPanel::show_scene_graph() {
    ImGui::Text("Scene Graph");
    ImGui::Separator();
    
    if (!m_scene) {
        ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "No scene available");
        return;
    }
    
    ImGui::Text("Total Objects: %zu", m_scene->getObjects().size());
    
    ImGui::Separator();
    
    // Search filter
    static char search_buffer[256] = "";
    ImGui::InputText("Search", search_buffer, sizeof(search_buffer));
    
    ImGui::Spacing();
    
    // Object list with details
    for (size_t i = 0; i < m_scene->getObjects().size(); i++) {
        const auto& obj = m_scene->getObjects()[i];
        
        // Filter by search
        std::string obj_name = "Object_" + std::to_string(i);
        if (search_buffer[0] != '\0') {
            if (obj_name.find(search_buffer) == std::string::npos) {
                continue;
            }
        }
        
        ImGui::PushID(static_cast<int>(i));
        
        bool node_open = ImGui::TreeNode(obj_name.c_str());
        
        // Context menu
        if (ImGui::BeginPopupContextItem()) {
            if (ImGui::MenuItem("Copy Transform")) {
                copy_object_transform(*obj);
            }
            if (ImGui::MenuItem("Copy Material")) {
                copy_object_material(*obj);
            }
            ImGui::EndPopup();
        }
        
        if (node_open) {
            const auto& transform = obj->getTransform();
            const auto& material = obj->getMaterial();
            
            // Type
            const char* type_names[] = {"Sphere", "Cube", "Plane", "Unknown"};
            int type_idx = static_cast<int>(obj->getType());
            if (type_idx < 0 || type_idx > 2) type_idx = 3;
            
            ImGui::Text("Type: %s", type_names[type_idx]);
            
            ImGui::Separator();
            
            // Transform
            if (ImGui::TreeNode("Transform")) {
                ImGui::Text("Position: (%.2f, %.2f, %.2f)", 
                           transform.position.x, transform.position.y, transform.position.z);
                ImGui::Text("Rotation: (%.2f, %.2f, %.2f)", 
                           transform.rotation.x, transform.rotation.y, transform.rotation.z);
                ImGui::Text("Scale: (%.2f, %.2f, %.2f)", 
                           transform.scale.x, transform.scale.y, transform.scale.z);
                
                if (ImGui::SmallButton("Copy Transform")) {
                    copy_object_transform(*obj);
                }
                
                ImGui::TreePop();
            }
            
            // Material
            if (ImGui::TreeNode("Material")) {
                Vec3 color_copy = material.color;
                if (ImGui::ColorEdit3("Color", &color_copy.x, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_DisplayRGB)) {
                    // Read-only display, don't modify
                }
                ImGui::Text("Metalness: %.2f", material.metalness);
                ImGui::Text("Roughness: %.2f", material.roughness);
                ImGui::Text("IOR: %.2f", material.ior);
                
                if (material.emission.length() > 0.01f) {
                    ImGui::Text("Emission: (%.2f, %.2f, %.2f)", 
                               material.emission.x, material.emission.y, material.emission.z);
                }
                
                const char* mat_types[] = {"Lambertian", "GGX", "Glass", "Subsurface", "Emissive"};
                int mat_type_idx = static_cast<int>(material.type);
                if (mat_type_idx >= 0 && mat_type_idx < 5) {
                    ImGui::Text("Type: %s", mat_types[mat_type_idx]);
                }
                
                if (ImGui::SmallButton("Copy Material")) {
                    copy_object_material(*obj);
                }
                
                ImGui::TreePop();
            }
            
            ImGui::TreePop();
        }
        
        ImGui::PopID();
    }
    
    ImGui::Separator();
    
    // Camera info
    if (m_camera && ImGui::CollapsingHeader("Camera")) {
        ImGui::Text("Position: (%.2f, %.2f, %.2f)", 
                   m_camera->get_position().x, 
                   m_camera->get_position().y, 
                   m_camera->get_position().z);
        ImGui::Text("FOV: %.1f°", m_camera->getFOV());
        ImGui::Text("Near: %.2f, Far: %.2f", m_camera->getNear(), m_camera->getFar());
        
        if (ImGui::SmallButton("Copy Camera Info")) {
            copy_camera_info();
        }
    }
}

void DeveloperPanel::show_memory_debugger() {
    ImGui::Text("Memory Debugger & Call Tracer");
    ImGui::SameLine();
    
    if (ImGui::SmallButton("Export Full Log")) {
        copy_memory_debug_log();
    }
    
    ImGui::SameLine();
    
    bool enabled = MemoryDebugger::instance().is_enabled();
    if (ImGui::Checkbox("Enabled", &enabled)) {
        MemoryDebugger::instance().set_enabled(enabled);
    }
    
    ImGui::SameLine();
    
    if (ImGui::SmallButton("Clear All")) {
        MemoryDebugger::instance().clear();
    }
    
    ImGui::SameLine();
    
    if (ImGui::SmallButton("Clear Call Stack")) {
        MemoryDebugger::instance().clear_call_stack();
    }
    
    ImGui::Separator();
    
    // Summary statistics
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.4f, 0.8f, 1.0f, 1.0f));
    ImGui::Text("Memory Summary:");
    ImGui::PopStyleColor();
    
    auto& debugger = MemoryDebugger::instance();
    
    ImGui::Columns(4, "memsummary", false);
    
    ImGui::Text("Total Allocated:");
    ImGui::NextColumn();
    size_t total_alloc = debugger.get_total_allocated();
    ImGui::Text("%.2f MB", total_alloc / (1024.0f * 1024.0f));
    ImGui::NextColumn();
    
    ImGui::Text("Total Freed:");
    ImGui::NextColumn();
    size_t total_freed = debugger.get_total_deallocated();
    ImGui::Text("%.2f MB", total_freed / (1024.0f * 1024.0f));
    ImGui::NextColumn();
    
    ImGui::Columns(1);
    
    ImGui::Separator();
    
    ImGui::Text("Current Usage:");
    ImGui::SameLine();
    size_t current = debugger.get_current_usage();
    ImGui::TextColored(
        current > 100 * 1024 * 1024 ? ImVec4(1.0f, 0.3f, 0.3f, 1.0f) : ImVec4(0.0f, 1.0f, 0.0f, 1.0f),
        "%.2f MB", current / (1024.0f * 1024.0f)
    );
    
    ImGui::SameLine();
    ImGui::Text("| Allocations: %d | Deallocations: %d",
                debugger.get_allocation_count(),
                debugger.get_deallocation_count());
    
    ImGui::Separator();
    ImGui::Spacing();
    
    // Sub-tabs for different views
    if (ImGui::BeginTabBar("MemDebugTabs")) {
                if (ImGui::BeginTabItem("Call Stack")) {
            ImGui::Checkbox("Auto-scroll", &m_autoScrollCallStack);
            ImGui::SameLine();
            ImGui::Checkbox("Collapse duplicates", &m_collapseCallStack);
            ImGui::SameLine();
            
            if (ImGui::SmallButton("Copy Call Stack")) {
                std::string log;
                std::string last_signature;
                int duplicate_count = 0;
                
                for (const auto& entry : debugger.get_call_stack()) {
                    std::string indent(entry.depth * 2, ' ');
                    
                    // Create signature for deduplication
                    std::string signature = entry.function_name + "|" + entry.description;
                    
                    if (m_collapseCallStack && signature == last_signature) {
                        duplicate_count++;
                        continue;
                    }
                    
                    // Output pending duplicates
                    if (duplicate_count > 0) {
                        log += "  ... (repeated " + std::to_string(duplicate_count) + " more times)\n\n";
                        duplicate_count = 0;
                    }
                    
                    last_signature = signature;
                    
                    // Format timestamp
                    int hours = static_cast<int>(entry.timestamp) / 3600;
                    int minutes = (static_cast<int>(entry.timestamp) % 3600) / 60;
                    int seconds = static_cast<int>(entry.timestamp) % 60;
                    int millis = static_cast<int>((entry.timestamp - static_cast<int>(entry.timestamp)) * 1000);
                    
                    char timebuf[32];
                    snprintf(timebuf, sizeof(timebuf), "%02d:%02d:%02d.%03d", hours, minutes, seconds, millis);
                    
                    log += "[" + std::string(timebuf) + "] ";
                    log += indent + entry.function_name;
                    
                    if (!entry.description.empty()) {
                        log += " - " + entry.description;
                    }
                    log += "\n";
                    
                    if (entry.return_address) {
                        char addrbuf[32];
                        snprintf(addrbuf, sizeof(addrbuf), "0x%012lx", 
                                reinterpret_cast<uintptr_t>(entry.return_address));
                        log += indent + "  -> address: " + std::string(addrbuf) + "\n";
                    }
                    
                    for (const auto& param : entry.parameters) {
                        log += indent + "  -> " + param + "\n";
                    }
                }
                
                // Final duplicates if any
                if (duplicate_count > 0) {
                    log += "  ... (repeated " + std::to_string(duplicate_count) + " more times)\n";
                }
                
                ImGui::SetClipboardText(log.c_str());
            }
            
            ImGui::Spacing();
            
            // Call stack window
            ImGui::BeginChild("CallStackView", ImVec2(0, 0), true);
            
            const auto& call_stack = debugger.get_call_stack();
            
            if (call_stack.empty()) {
                ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), 
                                  "No call stack entries. Start tracking by calling MEM_DEBUG_CALL()");
            } else {
                std::string last_signature;
                int duplicate_count = 0;
                
                for (size_t i = 0; i < call_stack.size(); i++) {
                    const auto& entry = call_stack[i];
                    
                    // Create signature for deduplication
                    std::string signature = entry.function_name + "|" + entry.description;
                    
                    if (m_collapseCallStack && signature == last_signature) {
                        duplicate_count++;
                        continue;
                    }
                    
                    // Display pending duplicates counter
                    if (duplicate_count > 0) {
                        ImGui::Indent(call_stack[i-1].depth * 20.0f);
                        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), 
                                          "... (repeated %d more times)", duplicate_count);
                        ImGui::Unindent(call_stack[i-1].depth * 20.0f);
                        ImGui::Spacing();
                        duplicate_count = 0;
                    }
                    
                    last_signature = signature;
                    
                    ImGui::PushID(static_cast<int>(i));
                    
                    // Indent based on depth
                    float indent = entry.depth * 20.0f;
                    ImGui::Indent(indent);
                    
                    // Timestamp
                    int hours = static_cast<int>(entry.timestamp) / 3600;
                    int minutes = (static_cast<int>(entry.timestamp) % 3600) / 60;
                    int seconds = static_cast<int>(entry.timestamp) % 60;
                    int millis = static_cast<int>((entry.timestamp - static_cast<int>(entry.timestamp)) * 1000);
                    
                    ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), 
                                      "[%02d:%02d:%02d.%03d]", hours, minutes, seconds, millis);
                    ImGui::SameLine();
                    
                    // Function name
                    ImVec4 color = ImVec4(0.8f, 0.9f, 1.0f, 1.0f);
                    if (entry.function_name.find("init") != std::string::npos ||
                        entry.function_name.find("create") != std::string::npos) {
                        color = ImVec4(0.3f, 1.0f, 0.5f, 1.0f);
                    } else if (entry.function_name.find("shutdown") != std::string::npos ||
                              entry.function_name.find("destroy") != std::string::npos) {
                        color = ImVec4(1.0f, 0.5f, 0.3f, 1.0f);
                    }
                    
                    ImGui::TextColored(color, "%s", entry.function_name.c_str());
                    
                    if (!entry.description.empty()) {
                        ImGui::SameLine();
                        ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), 
                                          "- %s", entry.description.c_str());
                    }
                    
                    // Show address if available
                    if (entry.return_address) {
                        ImGui::Indent(indent + 20.0f);
                        ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.3f, 1.0f), 
                                          "-> address: 0x%012lx", 
                                          reinterpret_cast<uintptr_t>(entry.return_address));
                        ImGui::Unindent(indent + 20.0f);
                    }
                    
                    // Show parameters
                    if (!entry.parameters.empty()) {
                        ImGui::Indent(indent + 20.0f);
                        for (const auto& param : entry.parameters) {
                            ImGui::TextColored(ImVec4(0.5f, 0.8f, 0.9f, 1.0f), 
                                              "-> %s", param.c_str());
                        }
                        ImGui::Unindent(indent + 20.0f);
                    }
                    
                    ImGui::Unindent(indent);
                    ImGui::PopID();
                }
                
                // Final duplicates counter if any
                if (duplicate_count > 0) {
                    if (!call_stack.empty()) {
                        ImGui::Indent(call_stack.back().depth * 20.0f);
                        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), 
                                          "... (repeated %d more times)", duplicate_count);
                        ImGui::Unindent(call_stack.back().depth * 20.0f);
                    }
                }
                
                // Auto-scroll to bottom
                if (m_autoScrollCallStack) {
                    ImGui::SetScrollHereY(1.0f);
                }
            }
            
            ImGui::EndChild();
            ImGui::EndTabItem();
        }
        
        if (ImGui::BeginTabItem("Allocations")) {
            ImGui::InputText("Filter", m_allocationFilter, sizeof(m_allocationFilter));
            ImGui::SameLine();
            
            if (ImGui::SmallButton("Copy Allocations")) {
                std::string log;
                for (const auto& alloc : debugger.get_allocations()) {
                    if (!alloc.active) continue;
                    
                    char addrbuf[32];
                    snprintf(addrbuf, sizeof(addrbuf), "0x%012lx", 
                            reinterpret_cast<uintptr_t>(alloc.address));
                    
                    log += std::string(addrbuf) + " | ";
                    log += std::to_string(alloc.size) + " bytes | ";
                    log += alloc.get_type_string() + " | ";
                    log += alloc.name + "\n";
                }
                ImGui::SetClipboardText(log.c_str());
            }
            
            ImGui::Spacing();
            
            // Allocations table
            ImGui::BeginChild("AllocationsView", ImVec2(0, 0), true);
            
            const auto& allocations = debugger.get_allocations();
            
            if (allocations.empty()) {
                ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), 
                                  "No allocations tracked");
            } else {
                // Table header
                ImGui::Columns(6, "alloctable");
                ImGui::Separator();
                ImGui::Text("Address"); ImGui::NextColumn();
                ImGui::Text("Size"); ImGui::NextColumn();
                ImGui::Text("Type"); ImGui::NextColumn();
                ImGui::Text("Name"); ImGui::NextColumn();
                ImGui::Text("Frame"); ImGui::NextColumn();
                ImGui::Text("Status"); ImGui::NextColumn();
                ImGui::Separator();
                
                std::string filter_str = m_allocationFilter;
                
                for (const auto& alloc : allocations) {
                    // Apply filter
                    if (!filter_str.empty()) {
                        if (alloc.name.find(filter_str) == std::string::npos) {
                            continue;
                        }
                    }
                    
                    // Color based on status
                    ImVec4 row_color = alloc.active ? 
                        ImVec4(0.9f, 0.9f, 0.9f, 1.0f) : 
                        ImVec4(0.5f, 0.5f, 0.5f, 1.0f);
                    
                    // Address
                    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.3f, 1.0f), 
                                      "0x%012lx", reinterpret_cast<uintptr_t>(alloc.address));
                    if (ImGui::IsItemHovered()) {
                        ImGui::BeginTooltip();
                        ImGui::Text("Click to copy address");
                        ImGui::EndTooltip();
                    }
                    if (ImGui::IsItemClicked()) {
                        char addrbuf[32];
                        snprintf(addrbuf, sizeof(addrbuf), "0x%012lx", 
                                reinterpret_cast<uintptr_t>(alloc.address));
                        ImGui::SetClipboardText(addrbuf);
                    }
                    ImGui::NextColumn();
                    
                    // Size
                    ImGui::TextColored(row_color, "%zu B", alloc.size);
                    if (alloc.size >= 1024) {
                        ImGui::SameLine();
                        if (alloc.size >= 1024 * 1024) {
                            ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), 
                                              "(%.2f MB)", alloc.size / (1024.0f * 1024.0f));
                        } else {
                            ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), 
                                              "(%.2f KB)", alloc.size / 1024.0f);
                        }
                    }
                    ImGui::NextColumn();
                    
                    // Type
                    ImVec4 type_color;
                    switch (alloc.type) {
                        case AllocationType::Texture: 
                            type_color = ImVec4(1.0f, 0.5f, 0.8f, 1.0f); break;
                        case AllocationType::Framebuffer: 
                            type_color = ImVec4(0.5f, 0.8f, 1.0f, 1.0f); break;
                        case AllocationType::Buffer: 
                            type_color = ImVec4(0.5f, 1.0f, 0.5f, 1.0f); break;
                        case AllocationType::ShaderProgram: 
                            type_color = ImVec4(1.0f, 0.8f, 0.3f, 1.0f); break;
                        default: 
                            type_color = ImVec4(0.8f, 0.8f, 0.8f, 1.0f); break;
                    }
                    ImGui::TextColored(type_color, "%s", alloc.get_type_string().c_str());
                    ImGui::NextColumn();
                    
                    // Name
                    ImGui::TextColored(row_color, "%s", alloc.name.c_str());
                    if (ImGui::IsItemHovered() && !alloc.file.empty()) {
                        ImGui::BeginTooltip();
                        ImGui::Text("Location: %s:%d", alloc.file.c_str(), alloc.line);
                        ImGui::EndTooltip();
                    }
                    ImGui::NextColumn();
                    
                    // Frame
                    ImGui::TextColored(row_color, "%d", alloc.frame_number);
                    ImGui::NextColumn();
                    
                    // Status
                    if (alloc.active) {
                        ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "ACTIVE");
                    } else {
                        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "FREED");
                    }
                    ImGui::NextColumn();
                }
                
                ImGui::Columns(1);
            }
            
            ImGui::EndChild();
            ImGui::EndTabItem();
        }
        
        if (ImGui::BeginTabItem("OpenGL Objects")) {
            ImGui::InputText("Filter", m_glObjectFilter, sizeof(m_glObjectFilter));
            ImGui::SameLine();
            
            if (ImGui::SmallButton("Copy GL State")) {
                std::string state = debugger.export_gl_state();
                ImGui::SetClipboardText(state.c_str());
            }
            
            ImGui::Spacing();
            
            // GL Objects view
            ImGui::BeginChild("GLObjectsView", ImVec2(0, 0), true);
            
            const auto& gl_objects = debugger.get_gl_objects();
            
            if (gl_objects.empty()) {
                ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), 
                                  "No OpenGL objects tracked");
            } else {
                // Table header
                ImGui::Columns(6, "globjtable");
                ImGui::Separator();
                ImGui::Text("ID"); ImGui::NextColumn();
                ImGui::Text("Type"); ImGui::NextColumn();
                ImGui::Text("Name"); ImGui::NextColumn();
                ImGui::Text("Dimensions"); ImGui::NextColumn();
                ImGui::Text("Size"); ImGui::NextColumn();
                ImGui::Text("Status"); ImGui::NextColumn();
                ImGui::Separator();
                
                std::string filter_str = m_glObjectFilter;
                
                for (const auto& [id, obj] : gl_objects) {
                    // Apply filter
                    if (!filter_str.empty()) {
                        if (obj.name.find(filter_str) == std::string::npos &&
                            obj.type.find(filter_str) == std::string::npos) {
                            continue;
                        }
                    }
                    
                    // ID
                    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.3f, 1.0f), "%u", id);
                    ImGui::NextColumn();
                    
                    // Type
                    ImVec4 type_color;
                    if (obj.type == "Texture") {
                        type_color = ImVec4(1.0f, 0.5f, 0.8f, 1.0f);
                    } else if (obj.type == "Framebuffer") {
                        type_color = ImVec4(0.5f, 0.8f, 1.0f, 1.0f);
                    } else if (obj.type == "Buffer") {
                        type_color = ImVec4(0.5f, 1.0f, 0.5f, 1.0f);
                    } else if (obj.type == "Shader") {
                        type_color = ImVec4(1.0f, 0.8f, 0.3f, 1.0f);
                    } else {
                        type_color = ImVec4(0.8f, 0.8f, 0.8f, 1.0f);
                    }
                    ImGui::TextColored(type_color, "%s", obj.type.c_str());
                    ImGui::NextColumn();
                    
                    // Name
                    ImGui::Text("%s", obj.name.c_str());
                    ImGui::NextColumn();
                    
                    // Dimensions
                    if (obj.width > 0 && obj.height > 0) {
                        ImGui::Text("%dx%d", obj.width, obj.height);
                    } else {
                        ImGui::TextDisabled("N/A");
                    }
                    ImGui::NextColumn();
                    
                    // Size
                    if (obj.size_bytes > 0) {
                        if (obj.size_bytes >= 1024 * 1024) {
                            ImGui::Text("%.2f MB", obj.size_bytes / (1024.0f * 1024.0f));
                        } else if (obj.size_bytes >= 1024) {
                            ImGui::Text("%.2f KB", obj.size_bytes / 1024.0f);
                        } else {
                            ImGui::Text("%zu B", obj.size_bytes);
                        }
                    } else {
                        ImGui::TextDisabled("N/A");
                    }
                    ImGui::NextColumn();
                    
                    // Status
                    if (obj.is_bound) {
                        ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "BOUND");
                    } else {
                        ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "unbound");
                    }
                    ImGui::NextColumn();
                }
                
                ImGui::Columns(1);
            }
            
            ImGui::EndChild();
            ImGui::EndTabItem();
        }
        
        ImGui::EndTabBar();
    }
}

void DeveloperPanel::copy_memory_debug_log() {
    std::string full_log = MemoryDebugger::instance().export_full_log();
    ImGui::SetClipboardText(full_log.c_str());
}

void DeveloperPanel::copy_renderer_stats() {
    if (!m_renderer) return;
    
    std::string stats;
    stats += "=== Renderer Statistics ===\n";
    stats += "FPS: " + std::to_string(m_renderer->getFPS()) + "\n";
    
    float frame_time = m_renderer->getFPS() > 0 ? (1000.0f / m_renderer->getFPS()) : 0.0f;
    stats += "Frame Time: " + std::to_string(frame_time) + " ms\n";
    stats += "Draw Calls: " + std::to_string(m_renderer->getDrawCalls()) + "\n";
    
    Vec2 vp = m_renderer->getViewportSize();
    stats += "Viewport: " + std::to_string(static_cast<int>(vp.x)) + "x" + std::to_string(static_cast<int>(vp.y)) + "\n";
    
    stats += "\nPath Tracing:\n";
    stats += "Target SPP: " + std::to_string(m_renderer->getSamplesPerPixel()) + "\n";
    stats += "Accumulated: " + std::to_string(m_renderer->getAccumulatedSamples()) + "\n";
    stats += "Max Bounces: " + std::to_string(m_renderer->getMaxBounces()) + "\n";
    
    ImGui::SetClipboardText(stats.c_str());
}

void DeveloperPanel::copy_gl_state() {
    query_opengl_state();
    
    std::string state;
    state += "=== OpenGL State ===\n";
    state += "Depth Test: " + std::string(m_glState.depth_test ? "ON" : "OFF") + "\n";
    state += "Blending: " + std::string(m_glState.blend ? "ON" : "OFF") + "\n";
    state += "Face Culling: " + std::string(m_glState.cull_face ? "ON" : "OFF") + "\n";
    state += "Scissor Test: " + std::string(m_glState.scissor_test ? "ON" : "OFF") + "\n";
    
    state += "\nViewport: [" + std::to_string(m_glState.viewport[0]) + ", " +
             std::to_string(m_glState.viewport[1]) + ", " +
             std::to_string(m_glState.viewport[2]) + ", " +
             std::to_string(m_glState.viewport[3]) + "]\n";
    
    state += "\nBound Objects:\n";
    state += "VAO: " + std::to_string(m_glState.bound_vao) + "\n";
    state += "FBO: " + std::to_string(m_glState.bound_fbo) + "\n";
    state += "Active Texture: GL_TEXTURE" + std::to_string(m_glState.active_texture) + "\n";
    
    const GLubyte* vendor = glGetString(GL_VENDOR);
    const GLubyte* renderer = glGetString(GL_RENDERER);
    const GLubyte* version = glGetString(GL_VERSION);
    
    state += "\nGPU Info:\n";
    state += "Vendor: " + std::string(reinterpret_cast<const char*>(vendor)) + "\n";
    state += "Renderer: " + std::string(reinterpret_cast<const char*>(renderer)) + "\n";
    state += "OpenGL: " + std::string(reinterpret_cast<const char*>(version)) + "\n";
    
    ImGui::SetClipboardText(state.c_str());
}

void DeveloperPanel::copy_pipeline_info() {
    std::string info;
    info += "=== Rendering Pipeline ===\n\n";
    
    info += "1. Path Tracing Pass\n";
    info += "   - PathTracerCore::trace()\n";
    info += "   - Shader: pathtracer_advanced.frag\n";
    info += "   - Output: HDR RGBA32F radiance texture\n\n";
    
    info += "2. Temporal Accumulation\n";
    info += "   - TemporalAccumulator::accumulate()\n";
    info += "   - Blends current + history frames\n";
    info += "   - Output: accumulated HDR texture\n\n";
    
    info += "3. Denoising\n";
    info += "   - OIDNDenoiser or SpatialDenoiser\n";
    info += "   - Active when samples < 64\n\n";
    
    info += "4. Post-Processing\n";
    info += "   - Auto Exposure\n";
    info += "   - Bloom\n";
    info += "   - Tone Mapping (ACES/Reinhard)\n";
    info += "   - Gamma Correction\n";
    info += "   - Output: LDR RGBA8 texture\n\n";
    
    info += "Current Settings:\n";
    info += "SPP Target: " + std::to_string(m_renderer->getSamplesPerPixel()) + "\n";
    info += "Max Bounces: " + std::to_string(m_renderer->getMaxBounces()) + "\n";
    info += "Exposure: " + std::to_string(m_renderer->getExposure()) + "\n";
    
    ImGui::SetClipboardText(info.c_str());
}

void DeveloperPanel::copy_all_stats_to_clipboard() {
    std::string all_stats;
    
    all_stats += "=== MiniGPU Engine Developer Stats ===\n\n";
    
    // Renderer stats
    all_stats += "RENDERER:\n";
    all_stats += "FPS: " + std::to_string(m_renderer->getFPS()) + "\n";
    float ft = m_renderer->getFPS() > 0 ? (1000.0f / m_renderer->getFPS()) : 0.0f;
    all_stats += "Frame Time: " + std::to_string(ft) + " ms\n";
    all_stats += "Draw Calls: " + std::to_string(m_renderer->getDrawCalls()) + "\n\n";
    
    // Scene stats
    if (m_scene) {
        all_stats += "SCENE:\n";
        all_stats += "Objects: " + std::to_string(m_scene->getObjects().size()) + "\n\n";
    }
    
    // OpenGL state
    query_opengl_state();
    all_stats += "OPENGL STATE:\n";
    all_stats += "Depth Test: " + std::string(m_glState.depth_test ? "ON" : "OFF") + "\n";
    all_stats += "Blending: " + std::string(m_glState.blend ? "ON" : "OFF") + "\n";
    
    const GLubyte* renderer = glGetString(GL_RENDERER);
    all_stats += "GPU: " + std::string(reinterpret_cast<const char*>(renderer)) + "\n\n";
    
    // Memory
    estimate_memory_usage();
    all_stats += "MEMORY:\n";
    all_stats += "GPU Memory: " + std::to_string(m_memoryStats.total_bytes / (1024 * 1024)) + " MB\n";
    all_stats += "Textures: " + std::to_string(m_memoryStats.texture_count) + "\n";
    
    ImGui::SetClipboardText(all_stats.c_str());
}

void DeveloperPanel::copy_object_transform(const Object& obj) {
    const auto& t = obj.getTransform();
    
    std::string transform;
    transform += "Position: (" + std::to_string(t.position.x) + ", " + 
                 std::to_string(t.position.y) + ", " + std::to_string(t.position.z) + ")\n";
    transform += "Rotation: (" + std::to_string(t.rotation.x) + ", " + 
                 std::to_string(t.rotation.y) + ", " + std::to_string(t.rotation.z) + ")\n";
    transform += "Scale: (" + std::to_string(t.scale.x) + ", " + 
                 std::to_string(t.scale.y) + ", " + std::to_string(t.scale.z) + ")\n";
    
    ImGui::SetClipboardText(transform.c_str());
}

void DeveloperPanel::copy_object_material(const Object& obj) {
    const auto& m = obj.getMaterial();
    
    std::string material;
    material += "Color: (" + std::to_string(m.color.x) + ", " + 
                std::to_string(m.color.y) + ", " + std::to_string(m.color.z) + ")\n";
    material += "Metalness: " + std::to_string(m.metalness) + "\n";
    material += "Roughness: " + std::to_string(m.roughness) + "\n";
    material += "IOR: " + std::to_string(m.ior) + "\n";
    
    if (m.emission.length() > 0.01f) {
        material += "Emission: (" + std::to_string(m.emission.x) + ", " + 
                    std::to_string(m.emission.y) + ", " + std::to_string(m.emission.z) + ")\n";
    }
    
    ImGui::SetClipboardText(material.c_str());
}

void DeveloperPanel::copy_camera_info() {
    if (!m_camera) return;
    
    std::string info;
    info += "Camera:\n";
    info += "Position: (" + std::to_string(m_camera->get_position().x) + ", " +
            std::to_string(m_camera->get_position().y) + ", " +
            std::to_string(m_camera->get_position().z) + ")\n";
    info += "FOV: " + std::to_string(m_camera->getFOV()) + "°\n";
    info += "Near: " + std::to_string(m_camera->getNear()) + "\n";
    info += "Far: " + std::to_string(m_camera->getFar()) + "\n";
    
    ImGui::SetClipboardText(info.c_str());
}

void DeveloperPanel::begin_profile(const std::string& name) {
    m_currentDepth++;
}

void DeveloperPanel::end_profile() {
    m_currentDepth--;
}