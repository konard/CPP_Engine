#pragma once
#include <glad/glad.h>

namespace PathTracing {

class DOFPass {
public:
    DOFPass() = default;
    ~DOFPass() = default;
    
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
    
    void set_focus_distance(float distance) { m_focus_distance = distance; }
    void set_aperture(float aperture) { m_aperture = aperture; }
    void set_focal_length(float length) { m_focal_length = length; }
    
private:
    int m_width = 0;
    int m_height = 0;
    float m_focus_distance = 10.0f;
    float m_aperture = 0.1f;
    float m_focal_length = 50.0f;
};

} // namespace PathTracing