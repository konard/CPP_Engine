#pragma once

#include <memory>

class Shader;

namespace PathTracing {

enum class TonemapOperator {
    ACES,           // Cinematic (Unreal default)
    Reinhard,       // Classic
    ReinhardExtended,
    Uncharted2,
    FilmicALU
};

class TonemapPass {
public:
    TonemapPass();
    ~TonemapPass();
    
    void initialize(int width, int height);
    void resize(int width, int height);
    
    void apply(unsigned int input_hdr, unsigned int output_ldr);
    
    void set_operator(TonemapOperator op) { m_operator = op; }
    void set_exposure(float exposure) { m_exposure = exposure; }
    void set_white_point(float white) { m_white_point = white; }
    
private:
    void create_resources();
    void cleanup_resources();
    
    std::shared_ptr<Shader> m_shader;
    
    unsigned int m_quad_vao = 0;
    unsigned int m_quad_vbo = 0;
    
    TonemapOperator m_operator = TonemapOperator::ACES;
    float m_exposure = 1.0f;
    float m_white_point = 11.2f;  // ACES default
    
    int m_width = 0;
    int m_height = 0;
};

} // namespace PathTracing