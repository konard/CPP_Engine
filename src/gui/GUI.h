#pragma once

#include <memory>
#include <imgui.h>

class Window;
class Renderer;
class Scene;
class Editor;
class TransformGizmo;

namespace MiniGPU {
    class CameraBase;
}

namespace ImGui {
    IMGUI_API ImGuiID DockBuilderAddNode(ImGuiID node_id, ImGuiDockNodeFlags flags = 0);
    IMGUI_API void DockBuilderRemoveNode(ImGuiID node_id);
    IMGUI_API void DockBuilderSetNodeSize(ImGuiID node_id, ImVec2 size);
    IMGUI_API ImGuiID DockBuilderSplitNode(ImGuiID node_id, ImGuiDir split_dir, float size_ratio_for_node_at_dir, ImGuiID* out_id_at_dir, ImGuiID* out_id_at_opposite_dir);
    IMGUI_API void DockBuilderDockWindow(const char* window_name, ImGuiID node_id);
    IMGUI_API void DockBuilderFinish(ImGuiID node_id);
}

#define ImGuiDockNodeFlags_DockSpace ImGuiDockNodeFlags_PassthruCentralNode

enum class GizmoMode;
enum class GizmoSpace;

// GUI components
class Viewport;
class SceneOutliner;
class DetailsPanel;
class ContentBrowser;
class ToolBar;
class StatusBar;
class LogWindow;
class RenderSettingsPanel;
class DeveloperPanel;
class CommandPalette;
class QuickSettings;
class HotkeysPanel;

enum class ObjectType;

enum class LayoutConfig {
    UnrealStyle,
    UnityStyle,
    Minimal
};

class GUI {
public:
    GUI(Window& window, Editor& editor);
    ~GUI();
    
    void update(Scene& scene, MiniGPU::CameraBase& camera, Renderer& renderer);
    void render();
    void onWindowResize(int width, int height);
    
    bool isViewportFocused() const;
    bool isViewportHovered() const;
    
    void setLayout(LayoutConfig config);

private:
    void newFrame();
    void setupDockspace();
    void setupLayout(ImGuiID dockspaceId);
    void showMenuBar();
    void showAboutDialog();
    void setupUnrealStyle();
    void processShortcuts();
    
    void createPrimitive(ObjectType type);
    
    Window& m_window;
    Editor& m_editor;
    
    LayoutConfig m_layoutConfig;
    
    // Main panels
    std::unique_ptr<Viewport> m_viewport;
    std::unique_ptr<SceneOutliner> m_sceneOutliner;
    std::unique_ptr<DetailsPanel> m_detailsPanel;
    std::unique_ptr<ContentBrowser> m_contentBrowser;
    std::unique_ptr<ToolBar> m_toolBar;
    std::unique_ptr<StatusBar> m_statusBar;
    std::unique_ptr<LogWindow> m_logWindow;
    std::unique_ptr<RenderSettingsPanel> m_renderSettings;
    
    // Developer tools
    std::unique_ptr<DeveloperPanel> m_devPanel;
    std::unique_ptr<CommandPalette> m_commandPalette;
    std::unique_ptr<QuickSettings> m_quickSettings;
    std::unique_ptr<HotkeysPanel> m_hotkeysPanel;
    
    // Visibility flags
    bool m_showViewport = true;
    bool m_showOutliner = true;
    bool m_showDetails = true;
    bool m_showContentBrowser = true;
    bool m_showToolBar = true;
    bool m_showStatusBar = true;
    bool m_showLogger = false;
    bool m_showQuickSettings = false;
    bool m_showCommandPalette = false;
    bool m_showRenderSettings = true;
    bool m_showDevPanel = false;
    bool m_showHotkeys = false;
    bool m_showDemo = false;
    bool m_showAboutModal = false;
};