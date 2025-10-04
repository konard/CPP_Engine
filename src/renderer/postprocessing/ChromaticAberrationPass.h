#pragma once
#include <glad/glad.h>

namespace PathTracing {

class ChromaticAberrationPass {
public:
    ChromaticAberrationPass() = default;
    ~ChromaticAberrationPass() = default;
    
    void initialize(int width, int height) {
        m_width = width;
        m_height = height;
    }
    
    void resize(int width, int height) {
        m_width = width;
        m_height = height;
    }
    
    void apply(unsigned int input, unsigned int output) {
        glCopyImageSubData(
            input, GL_TEXTURE_2D, 0, 0, 0, 0,
            output, GL_TEXTURE_2D, 0, 0, 0, 0,
            m_width, m_height, 1
        );
    }
    
    void set_strength(float strength) { m_strength = strength; }
    
private:
    int m_width = 0;
    int m_height = 0;
    float m_strength = 0.5f;
};

} // namespace PathTracing