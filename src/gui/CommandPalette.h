#pragma once

#include <vector>
#include <string>
#include <functional>

struct Command {
    std::string name;
    std::string category;
    std::string shortcut;
    std::function<void()> action;
};

class CommandPalette {
public:
    CommandPalette();
    
    void show();
    bool is_open() const { return m_isOpen; }
    void toggle() { m_isOpen = !m_isOpen; }
    
    void register_command(const std::string& name,
                         const std::string& category,
                         const std::string& shortcut,
                         std::function<void()> action);
    
private:
    void filter_commands();
    
    bool m_isOpen = false;
    char m_searchBuffer[256] = {};
    std::vector<Command> m_commands;
    std::vector<int> m_filteredIndices;
    int m_selectedIndex = 0;
};
