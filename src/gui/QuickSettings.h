#pragma once

class Renderer;

class QuickSettings {
public:
    explicit QuickSettings(Renderer* renderer);
    
    void show();
    void toggle() { m_isOpen = !m_isOpen; }
    bool is_open() const { return m_isOpen; }
    
private:
    Renderer* m_renderer;
    bool m_isOpen = false;
};