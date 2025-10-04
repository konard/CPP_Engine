#pragma once
#include <glad/glad.h>

namespace PathTracing {

class AutoExposurePass {
public:
    AutoExposurePass() = default;
    ~AutoExposurePass() = default;
    
    void initialize(int width, int height) {
        m_width = width;
        m_height = height;
    }
    
    void resize(int width, int height) {
        m_width = width;
        m_height = height;
    }
    
    void compute_exposure(unsigned int input) {
        // Stub: keep exposure at 1.0
        m_current_exposure = 1.0f;
    }
    
    float get_exposure() const { return m_current_exposure; }
    
    void set_speed(float speed) { m_adaptation_speed = speed; }
    void set_min(float min_exp) { m_min_exposure = min_exp; }
    void set_max(float max_exp) { m_max_exposure = max_exp; }
    
private:
    int m_width = 0;
    int m_height = 0;
    float m_current_exposure = 1.0f;
    float m_adaptation_speed = 1.0f;
    float m_min_exposure = 0.1f;
    float m_max_exposure = 10.0f;
};

} // namespace PathTracing