#include "HotkeysPanel.h"
#include <imgui.h>
#include <algorithm>

HotkeysPanel::HotkeysPanel() {
    m_hotkeys = {
        {"New Scene", "Ctrl+N", "File"},
        {"Open Scene", "Ctrl+O", "File"},
        {"Save Scene", "Ctrl+S", "File"},
        {"Save As", "Ctrl+Shift+S", "File"},
        {"Delete Selection", "Delete", "Edit"},
        {"Duplicate", "Ctrl+D", "Edit"},
        {"Focus Selected", "F", "Edit"},
        {"Translate Mode", "W", "Gizmo"},
        {"Rotate Mode", "E", "Gizmo"},
        {"Scale Mode", "R", "Gizmo"},
        {"Toggle Viewport", "Alt+1", "View"},
        {"Toggle Outliner", "Alt+2", "View"},
        {"Toggle Details", "Alt+3", "View"},
        {"Command Palette", "Ctrl+P", "Tools"},
        {"Quick Settings", "Ctrl+`", "Tools"},
    };
}

void HotkeysPanel::show() {
    ImGui::Begin("Keyboard Shortcuts");
    
    ImGui::InputText("Search", m_searchBuffer, sizeof(m_searchBuffer));
    ImGui::Separator();
    
    // Group by category
    std::string current_category;
    
    for (const auto& hotkey : m_hotkeys) {
        if (hotkey.category != current_category) {
            if (!current_category.empty()) {
                ImGui::Spacing();
            }
            current_category = hotkey.category;
            ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f),
                             "%s", current_category.c_str());
            ImGui::Separator();
        }
        
        ImGui::Text("%-30s", hotkey.action.c_str());
        ImGui::SameLine(250);
        ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.2f, 1.0f),
                          "%s", hotkey.key.c_str());
    }
    
    ImGui::End();
}