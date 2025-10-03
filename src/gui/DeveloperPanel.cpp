#include "gui/DeveloperPanel.h"
#include "renderer/Renderer.h"
#include "scene/Scene.h"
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
        
        if (ImGui::BeginTabItem("OpenGL State")) {
            show_opengl_state();
            ImGui::EndTabItem();
        }
        
        if (ImGui::BeginTabItem("Performance")) {
            show_performance_profiler();
            ImGui::EndTabItem();
        }
        
        if (ImGui::BeginTabItem("Memory")) {
            show_memory_usage();
            ImGui::EndTabItem();
        }
        
        if (ImGui::BeginTabItem("Shaders")) {
            show_shader_inspector();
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
        unsigned int viewportTex = m_renderer->getViewportTexture();
        if (viewportTex != 0) {
            int w = static_cast<int>(m_renderer->getViewportSize().x);
            int h = static_cast<int>(m_renderer->getViewportSize().y);
            draw_texture_preview(viewportTex, "Viewport Color", w, h);
        }
    }
    
    ImGui::Spacing();
    ImGui::Text("PathTracer Buffers:");
    
    // unsigned int radianceTex = m_renderer->getPathTracerRadianceTexture();
    // if (radianceTex != 0) {
    //     draw_texture_preview(radianceTex, "Radiance (HDR)", width, height);
    // }
    
    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), 
                      "Hint: Add getters in Renderer for PathTracer textures");
}

void DeveloperPanel::draw_texture_preview(unsigned int texture_id,
                                          const char* label,
                                          int width, int height,
                                          bool is_depth) {
    ImGui::Text("%s (%dx%d)", label, width, height);
    
    float preview_w = width * m_previewScale;
    float preview_h = height * m_previewScale;
    
    ImTextureID tex = reinterpret_cast<ImTextureID>(static_cast<uintptr_t>(texture_id));
    ImGui::Image(tex, ImVec2(preview_w, preview_h), 
                 ImVec2(0, 1), ImVec2(1, 0));  // Флип по Y для OpenGL
    
    if (ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        ImGui::Text("Texture ID: %u", texture_id);
        ImGui::Text("Resolution: %dx%d", width, height);
        ImGui::Text("Type: %s", is_depth ? "Depth" : "Color");
        ImGui::EndTooltip();
    }
    
    ImGui::Spacing();
}

void DeveloperPanel::show_renderer_stats() {
    ImGui::Text("Render Statistics");
    ImGui::Separator();
    
    // FPS и frame time
    float fps = m_renderer->getFPS();
    float frame_time = (fps > 0.0f) ? (1000.0f / fps) : 0.0f;
    
    ImGui::Text("FPS: %.1f", fps);
    ImGui::SameLine();
    ImGui::TextColored(
        frame_time < 16.6f ? ImVec4(0.0f, 1.0f, 0.0f, 1.0f) : ImVec4(1.0f, 0.5f, 0.0f, 1.0f),
        "(%.2f ms)", frame_time
    );
    
    // Draw calls
    ImGui::Text("Draw Calls: %d", m_renderer->getDrawCalls());
    
    ImGui::Separator();
    
    // Render mode
    const char* mode_names[] = {"Path Tracing", "Lit", "Wireframe", "Normals", "Depth"};
    int mode = static_cast<int>(m_renderer->getRenderMode());
    ImGui::Text("Render Mode: %s", mode_names[mode]);
    
    // Viewport resolution
    Vec2 vp = m_renderer->getViewportSize();
    ImGui::Text("Viewport: %.0fx%.0f", vp.x, vp.y);
    
    ImGui::Separator();
    
    if (m_renderer->getRenderMode() == RenderMode::PathTracing) {
        ImGui::Text("Path Tracing:");
        ImGui::Indent();
        
        int spp = m_renderer->getSamplesPerPixel();
        int accumulated = m_renderer->getAccumulatedSamples();
        int bounces = m_renderer->getMaxBounces();
        
        ImGui::Text("Target SPP: %d", spp);
        ImGui::Text("Accumulated: %d / %d", accumulated, spp);
        
        float progress = (float)accumulated / (float)spp;
        ImGui::ProgressBar(progress, ImVec2(-1, 0));
        
        ImGui::Text("Max Bounces: %d", bounces);
        
        ImGui::Unindent();
    }
    
    ImGui::Separator();
    
    // Scene info
    if (m_scene) {
        ImGui::Text("Scene Objects: %zu", m_scene->getObjects().size());
    }
}

void DeveloperPanel::show_opengl_state() {
    ImGui::Text("OpenGL State Inspector");
    ImGui::Separator();
    
    query_opengl_state();
    
    // Render states
    ImGui::Text("Render States:");
    ImGui::BulletText("Depth Test: %s", m_glState.depth_test ? "ON" : "OFF");
    ImGui::BulletText("Blending: %s", m_glState.blend ? "ON" : "OFF");
    ImGui::BulletText("Face Culling: %s", m_glState.cull_face ? "ON" : "OFF");
    ImGui::BulletText("Scissor Test: %s", m_glState.scissor_test ? "ON" : "OFF");
    
    ImGui::Separator();
    
    // Viewport
    ImGui::Text("Viewport: %d, %d, %d, %d", 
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
    ImGui::Text("Bound Objects:");
    ImGui::BulletText("VAO: %d", m_glState.bound_vao);
    ImGui::BulletText("FBO: %d", m_glState.bound_fbo);
    ImGui::BulletText("Active Texture: GL_TEXTURE%d", m_glState.active_texture);
    
    ImGui::Separator();
    
    // OpenGL version
    const GLubyte* vendor = glGetString(GL_VENDOR);
    const GLubyte* renderer = glGetString(GL_RENDERER);
    const GLubyte* version = glGetString(GL_VERSION);
    const GLubyte* glsl = glGetString(GL_SHADING_LANGUAGE_VERSION);
    
    ImGui::Text("GPU Info:");
    ImGui::BulletText("Vendor: %s", vendor);
    ImGui::BulletText("Renderer: %s", renderer);
    ImGui::BulletText("OpenGL: %s", version);
    ImGui::BulletText("GLSL: %s", glsl);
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
    ImGui::Separator();
    
    
    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f),
                      "Memory tracking not yet implemented.");
    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f),
                      "Add tracking in Renderer/Texture/Buffer classes.");
    
    ImGui::Spacing();
    ImGui::Text("Estimated:");
    ImGui::BulletText("Textures: %zu KB (%d objects)", 
                     m_memoryStats.textures_bytes / 1024,
                     m_memoryStats.texture_count);
    ImGui::BulletText("Buffers: %zu KB (%d objects)",
                     m_memoryStats.buffers_bytes / 1024,
                     m_memoryStats.buffer_count);
    ImGui::Separator();
    ImGui::Text("Total GPU Memory: ~%zu MB", m_memoryStats.total_bytes / (1024 * 1024));
}

void DeveloperPanel::show_shader_inspector() {
    ImGui::Text("Shader Inspector");
    ImGui::Separator();
    
    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f),
                      "Shader introspection not yet implemented.");
    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f),
                      "Add API to query active shaders and uniforms.");
    
    ImGui::Spacing();
    ImGui::Text("Features to add:");
    ImGui::BulletText("List all loaded shaders");
    ImGui::BulletText("Show active shader");
    ImGui::BulletText("Display uniform values");
    ImGui::BulletText("Hot reload shaders");
}

void DeveloperPanel::begin_profile(const std::string& name) {
    m_currentDepth++;
}

void DeveloperPanel::end_profile() {
    m_currentDepth--;
}