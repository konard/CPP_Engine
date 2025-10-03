#include "CommandPalette.h"
#include <imgui.h>
#include <algorithm>
#include <cctype>

CommandPalette::CommandPalette() {
    register_command("New Scene", "File", "Ctrl+N", []() {
        // TODO: implement
    });
    
    register_command("Open Scene", "File", "Ctrl+O", []() {
        // TODO: implement
    });
    
    register_command("Save Scene", "File", "Ctrl+S", []() {
        // TODO: implement
    });
    
    register_command("Toggle Wireframe", "View", "Alt+W", []() {
        // TODO: implement
    });
    
    register_command("Focus Selected", "Edit", "F", []() {
        // TODO: implement
    });
}

void CommandPalette::show() {
    if (!m_isOpen) return;
    
    ImGui::SetNextWindowSize(ImVec2(600, 400), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(
        ImVec2(ImGui::GetIO().DisplaySize.x * 0.5f, 100),
        ImGuiCond_Appearing,
        ImVec2(0.5f, 0.0f)
    );
    
    if (ImGui::Begin("Command Palette", &m_isOpen,
                     ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize)) {
        
        // Search box
        ImGui::SetNextItemWidth(-1);
        if (ImGui::InputText("##search", m_searchBuffer, sizeof(m_searchBuffer),
                            ImGuiInputTextFlags_AutoSelectAll)) {
            filter_commands();
        }
        
        if (ImGui::IsWindowAppearing()) {
            ImGui::SetKeyboardFocusHere(-1);
        }
        
        ImGui::Separator();
        
        // Command list
        if (ImGui::BeginChild("CommandList", ImVec2(0, -30))) {
            for (size_t i = 0; i < m_filteredIndices.size(); ++i) {
                int cmd_idx = m_filteredIndices[i];
                const auto& cmd = m_commands[cmd_idx];
                
                bool is_selected = (static_cast<int>(i) == m_selectedIndex);
                
                if (ImGui::Selectable(cmd.name.c_str(), is_selected)) {
                    cmd.action();
                    m_isOpen = false;
                }
                
                ImGui::SameLine(400);
                ImGui::TextDisabled("%s", cmd.category.c_str());
                
                if (!cmd.shortcut.empty()) {
                    ImGui::SameLine(500);
                    ImGui::TextColored(ImVec4(0.5f, 0.7f, 1.0f, 1.0f),
                                      "%s", cmd.shortcut.c_str());
                }
                
                if (is_selected) {
                    ImGui::SetScrollHereY();
                }
            }
            ImGui::EndChild();
        }
        
        ImGui::Separator();
        ImGui::TextDisabled("Tip: Type to search, Enter to execute, Esc to close");
        
        // Keyboard navigation
        if (ImGui::IsKeyPressed(ImGuiKey_DownArrow)) {
            m_selectedIndex = (m_selectedIndex + 1) % static_cast<int>(m_filteredIndices.size());
        }
        if (ImGui::IsKeyPressed(ImGuiKey_UpArrow)) {
            m_selectedIndex = (m_selectedIndex - 1 + static_cast<int>(m_filteredIndices.size()))
                            % static_cast<int>(m_filteredIndices.size());
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Enter) && !m_filteredIndices.empty()) {
            m_commands[m_filteredIndices[m_selectedIndex]].action();
            m_isOpen = false;
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Escape)) {
            m_isOpen = false;
        }
        
        ImGui::End();
    }
}

void CommandPalette::register_command(const std::string& name,
                                      const std::string& category,
                                      const std::string& shortcut,
                                      std::function<void()> action) {
    m_commands.push_back({name, category, shortcut, action});
    filter_commands();
}

void CommandPalette::filter_commands() {
    m_filteredIndices.clear();
    
    std::string search_lower = m_searchBuffer;
    std::transform(search_lower.begin(), search_lower.end(),
                  search_lower.begin(), ::tolower);
    
    if (search_lower.empty()) {
        for (size_t i = 0; i < m_commands.size(); ++i) {
            m_filteredIndices.push_back(static_cast<int>(i));
        }
    } else {
        for (size_t i = 0; i < m_commands.size(); ++i) {
            std::string cmd_lower = m_commands[i].name;
            std::transform(cmd_lower.begin(), cmd_lower.end(),
                          cmd_lower.begin(), ::tolower);
            
            if (cmd_lower.find(search_lower) != std::string::npos) {
                m_filteredIndices.push_back(static_cast<int>(i));
            }
        }
    }
    
    m_selectedIndex = 0;
}
