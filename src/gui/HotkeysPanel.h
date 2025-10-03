#pragma once

#include <vector>
#include <string>

struct Hotkey {
    std::string action;
    std::string key;
    std::string category;
};

class HotkeysPanel {
public:
    HotkeysPanel();
    
    void show();
    
private:
    std::vector<Hotkey> m_hotkeys;
    char m_searchBuffer[256] = {};
};