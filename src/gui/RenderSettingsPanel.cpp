#include "gui/RenderSettingsPanel.h"
#include <imgui.h>
#include "renderer/Renderer.h"
#include "renderer/pathtracing/PathTracingPipeline.h"

RenderSettingsPanel::RenderSettingsPanel(Renderer& renderer)
    : m_renderer(renderer) {}

void RenderSettingsPanel::render() {
    if (ImGui::CollapsingHeader("Quality Settings", ImGuiTreeNodeFlags_DefaultOpen)) {
        renderQualitySection();
    }
    
    if (ImGui::CollapsingHeader("Path Tracing", ImGuiTreeNodeFlags_DefaultOpen)) {
        renderPathTracingSection();
    }
    
    if (ImGui::CollapsingHeader("Optimization", ImGuiTreeNodeFlags_DefaultOpen)) {
        renderOptimizationSection();
    }
    
    if (ImGui::CollapsingHeader("Post Processing")) {
        renderPostProcessSection();
    }
    
    if (ImGui::CollapsingHeader("Performance", ImGuiTreeNodeFlags_DefaultOpen)) {
        renderPerformanceSection();
    }
    
    if (m_showAdvanced) {
        if (ImGui::CollapsingHeader("Debug & Visualization")) {
            renderDebugSection();
        }
    }
    
    ImGui::Separator();
    ImGui::Checkbox("Show Advanced Settings", &m_showAdvanced);
}

void RenderSettingsPanel::renderQualitySection() {
    static const char* quality_names[] = {
        "Preview (1 SPP)",
        "Interactive (2-4 SPP)",
        "High (8-16 SPP)",
        "Final (32+ SPP)"
    };
    
    int current_quality = static_cast<int>(m_renderer.getQuality());
    
    if (ImGui::Combo("Quality Preset", &current_quality, quality_names, 4)) {
        m_renderer.setQuality(static_cast<PathTracing::Quality>(current_quality));
    }
    
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip(
            "Preview: Instant feedback, spatial denoise\n"
            "Interactive: Real-time editing, 60+ FPS\n"
            "High: Preview renders, 30+ FPS\n"
            "Final: Offline quality renders"
        );
    }
    
    ImGui::Spacing();
    
    static const char* render_modes[] = {
        "Path Tracing",
        "Wireframe",
        "Normals",
        "Depth",
        "Lit (Final)"
    };
    
    int current_mode = static_cast<int>(m_renderer.getRenderMode());
    
    if (ImGui::Combo("Render Mode", &current_mode, render_modes, 5)) {
        m_renderer.setRenderMode(static_cast<RenderMode>(current_mode));
    }
}

void RenderSettingsPanel::renderPathTracingSection() {
    int spp = m_renderer.getSamplesPerPixel();
    if (ImGui::SliderInt("Target SPP", &spp, 1, 512)) {
        m_renderer.setSamplesPerPixel(spp);
    }
    
    ImGui::SameLine();
    ImGui::TextDisabled("(?)");
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Samples per pixel - higher = cleaner but slower");
    }
    
    int bounces = m_renderer.getMaxBounces();
    if (ImGui::SliderInt("Max Bounces", &bounces, 1, 32)) {
        m_renderer.setMaxBounces(bounces);
    }
    
    ImGui::SameLine();
    ImGui::TextDisabled("(?)");
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Light bounces - more = better GI but slower");
    }
    
    ImGui::Separator();
    
    int accumulated = m_renderer.getAccumulatedSamples();
    ImGui::Text("Accumulated: %d / %d samples", accumulated, spp);
    
    ImGui::ProgressBar(
        static_cast<float>(accumulated) / spp, 
        ImVec2(-1, 0),
        ""
    );
    
    if (ImGui::Button("Reset Accumulation", ImVec2(-1, 0))) {
        m_renderer.resetAccumulation();
    }
    
    ImGui::Spacing();
    
    const auto& stats = m_renderer.getRenderStats();
    float convergence = stats.convergence * 100.0f;
    
    ImGui::Text("Convergence: %.1f%%", convergence);
    ImGui::ProgressBar(stats.convergence, ImVec2(-1, 0), "");
}

void RenderSettingsPanel::renderOptimizationSection() {
    bool tile_rendering = m_renderer.isTileRenderingEnabled();
    if (ImGui::Checkbox("Tile-Based Rendering", &tile_rendering)) {
        m_renderer.setTileRendering(tile_rendering);
    }
    
    ImGui::SameLine();
    ImGui::TextDisabled("(?)");
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip(
            "Renders scene in 64x64 tiles\n"
            "Prioritizes high-variance areas\n"
            "Dramatically improves responsiveness"
        );
    }
    
    if (tile_rendering) {
        ImGui::Indent();
        
        const auto& stats = m_renderer.getRenderStats();
        ImGui::Text("Active Tiles: %d", stats.active_tiles);
        
        if (m_showAdvanced) {
            ImGui::Text("Avg Variance: %.5f", stats.avg_variance);
        }
        
        ImGui::Unindent();
    }
    
    ImGui::Spacing();
    
    bool adaptive_sampling = m_renderer.isAdaptiveSamplingEnabled();
    if (ImGui::Checkbox("Adaptive Sampling", &adaptive_sampling)) {
        m_renderer.setAdaptiveSampling(adaptive_sampling);
    }
    
    ImGui::SameLine();
    ImGui::TextDisabled("(?)");
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip(
            "Allocates more samples to noisy areas\n"
            "Skips converged regions\n"
            "Improves convergence speed"
        );
    }
    
    ImGui::Spacing();
    
    bool temporal_accumulation = m_renderer.isTemporalAccumulationEnabled();
    if (ImGui::Checkbox("Temporal Accumulation (TAA)", &temporal_accumulation)) {
        m_renderer.setTemporalAccumulation(temporal_accumulation);
    }
    
    ImGui::SameLine();
    ImGui::TextDisabled("(?)");
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip(
            "Reuses previous frame samples\n"
            "Motion vector reprojection\n"
            "Essential for real-time quality"
        );
    }
    
    ImGui::Spacing();
    
    bool fp16_buffers = m_renderer.isFP16BuffersEnabled();
    if (ImGui::Checkbox("FP16 Buffers", &fp16_buffers)) {
        m_renderer.setFP16Buffers(fp16_buffers);
    }
    
    ImGui::SameLine();
    ImGui::TextDisabled("(?)");
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("50% memory reduction, no visible quality loss");
    }
}

void RenderSettingsPanel::renderPostProcessSection() {
    ImGui::Text("Tonemapping");
    ImGui::Separator();
    
    bool aces_tonemap = m_renderer.isACESToneMapEnabled();
    if (ImGui::Checkbox("ACES Filmic", &aces_tonemap)) {
        m_renderer.setACESToneMap(aces_tonemap);
    }
    
    ImGui::SameLine();
    ImGui::TextDisabled("(?)");
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Film-like tonemapping (industry standard)");
    }
    
    float exposure = m_renderer.getExposure();
    if (ImGui::SliderFloat("Exposure", &exposure, 0.1f, 10.0f, "%.2f")) {
        m_renderer.setExposure(exposure);
    }
    
    ImGui::Spacing();
    ImGui::Text("Effects");
    ImGui::Separator();
    
    bool bloom = m_renderer.isBloomEnabled();
    if (ImGui::Checkbox("Bloom", &bloom)) {
        m_renderer.setBloom(bloom);
    }
    
    if (bloom && m_showAdvanced) {
        ImGui::Indent();
        
        float bloom_intensity = m_renderer.getBloomIntensity();
        if (ImGui::SliderFloat("Intensity##bloom", &bloom_intensity, 0.0f, 1.0f)) {
            m_renderer.setBloomIntensity(bloom_intensity);
        }
        
        float bloom_threshold = m_renderer.getBloomThreshold();
        if (ImGui::SliderFloat("Threshold##bloom", &bloom_threshold, 0.0f, 5.0f)) {
            m_renderer.setBloomThreshold(bloom_threshold);
        }
        
        ImGui::Unindent();
    }
    
    bool dof = m_renderer.isDOFEnabled();
    if (ImGui::Checkbox("Depth of Field", &dof)) {
        m_renderer.setDOF(dof);
    }
    
    if (dof && m_showAdvanced) {
        ImGui::Indent();
        
        float focus_distance = m_renderer.getFocusDistance();
        if (ImGui::SliderFloat("Focus Distance", &focus_distance, 0.1f, 100.0f)) {
            m_renderer.setFocusDistance(focus_distance);
        }
        
        float aperture = m_renderer.getAperture();
        if (ImGui::SliderFloat("Aperture", &aperture, 0.01f, 5.0f)) {
            m_renderer.setAperture(aperture);
        }
        
        ImGui::Unindent();
    }
    
    bool auto_exposure = m_renderer.isAutoExposureEnabled();
    if (ImGui::Checkbox("Auto Exposure", &auto_exposure)) {
        m_renderer.setAutoExposure(auto_exposure);
    }
    
    if (m_showAdvanced) {
        bool vignette = m_renderer.isVignetteEnabled();
        if (ImGui::Checkbox("Vignette", &vignette)) {
            m_renderer.setVignette(vignette);
        }
        
        bool chromatic_aberration = m_renderer.isChromaticAberrationEnabled();
        if (ImGui::Checkbox("Chromatic Aberration", &chromatic_aberration)) {
            m_renderer.setChromaticAberration(chromatic_aberration);
        }
    }
    
    ImGui::Spacing();
    ImGui::Text("Denoising");
    ImGui::Separator();
    
    bool denoise = m_renderer.isDenoiseEnabled();
    if (ImGui::Checkbox("Enable Denoiser", &denoise)) {
        m_renderer.setDenoise(denoise);
    }
    
    if (denoise) {
        ImGui::Indent();
        
        const char* denoiser_types[] = {"Spatial", "Intel OIDN"};
        int current_denoiser = m_renderer.hasOIDN() ? 1 : 0;
        
        ImGui::Combo("Denoiser", &current_denoiser, denoiser_types, 2);
        
        if (current_denoiser == 1 && !m_renderer.hasOIDN()) {
            ImGui::TextColored(ImVec4(1, 0.5f, 0, 1), "OIDN not available");
        }
        
        ImGui::Unindent();
    }
}

void RenderSettingsPanel::renderPerformanceSection() {
    const auto& stats = m_renderer.getRenderStats();
    
    ImGui::Text("Frame Time: %.2f ms (%.1f FPS)", 
                stats.frame_time_ms, 
                1000.0f / stats.frame_time_ms);
    
    ImGui::Separator();
    
    ImGui::Text("Breakdown:");
    ImGui::Indent();
    ImGui::Text("Path trace:   %.2f ms", stats.path_trace_ms);
    ImGui::Text("Accumulation: %.2f ms", stats.accumulation_ms);
    ImGui::Text("Denoise:      %.2f ms", stats.denoise_ms);
    ImGui::Text("Post-process: %.2f ms", stats.post_process_ms);
    ImGui::Unindent();
    
    ImGui::Separator();
    
    ImGui::Text("Samples this frame: %d SPP", stats.samples_this_frame);
    ImGui::Text("Total accumulated: %d", stats.total_samples);
    
    if (stats.frame_time_ms > 16.6f) {
        ImGui::TextColored(ImVec4(1, 0.5f, 0, 1), 
                          "Warning: Frame time > 16.6ms");
        ImGui::TextWrapped("Consider lowering quality or enabling tile rendering");
    } else {
        ImGui::TextColored(ImVec4(0, 1, 0, 1), "Performance: Excellent");
    }
    
    ImGui::Spacing();
    
    if (ImGui::Button("Toggle Stats Overlay", ImVec2(-1, 0))) {
        m_showDebugStats = !m_showDebugStats;
    }
}

void RenderSettingsPanel::renderDebugSection() {
    ImGui::Text("Visualization Modes");
    ImGui::Separator();
    
    static const char* viz_modes[] = {
        "Normal",
        "Variance Map",
        "Tile Priorities",
        "Sample Count Heatmap",
        "Motion Vectors"
    };
    
    static int current_viz = 0;
    ImGui::Combo("Visualization", &current_viz, viz_modes, 5);
    
    ImGui::Spacing();
    
    bool show_grid = m_renderer.getShowGrid();
    if (ImGui::Checkbox("Show Grid", &show_grid)) {
        m_renderer.setShowGrid(show_grid);
    }
    
    ImGui::Spacing();
    
    if (ImGui::Button("Reload Shaders", ImVec2(-1, 0))) {
        m_renderer.reloadShaders();
    }
    
    ImGui::Spacing();
    
    ImGui::Text("Memory Usage:");
    ImGui::Indent();
    
    const auto& mem_stats = m_renderer.getMemoryStats();
    ImGui::Text("Textures: %.1f MB", mem_stats.texture_memory_mb);
    ImGui::Text("Buffers:  %.1f MB", mem_stats.buffer_memory_mb);
    ImGui::Text("Total:    %.1f MB", mem_stats.total_memory_mb);
    
    ImGui::Unindent();
}