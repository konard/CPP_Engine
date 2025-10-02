#pragma once

#include "math/Vec3.h"
#include <vector>
#include <string>

namespace PathTracing {

// Forward declaration
class Shader;

enum class LightType {
    Point,
    Directional,
    Spot,
    Area,
    HDRI
};

struct Light {
    LightType type = LightType::Point;
    Vec3 position{0, 5, 0};
    Vec3 direction{0, -1, 0};
    Vec3 color{1, 1, 1};
    float intensity = 10.0f;
    
    Vec3 u_axis{1, 0, 0};
    Vec3 v_axis{0, 0, 1};
    float width = 2.0f;
    float height = 2.0f;
    
    float inner_angle = 30.0f;
    float outer_angle = 45.0f;
};

class LightingSystem {
public:
    LightingSystem();
    ~LightingSystem() = default;
    
    int add_light(const Light& light);
    void remove_light(int id);
    void update_light(int id, const Light& light);
    
    const std::vector<Light>& get_lights() const { return m_lights; }
    
    void load_hdri(const std::string& path);
    void set_hdri_intensity(float intensity) { m_hdri_intensity = intensity; }
    void set_hdri_rotation(float rotation) { m_hdri_rotation = rotation; }
    
    unsigned int get_hdri_texture() const { return m_hdri_texture; }
    bool has_hdri() const { return m_hdri_texture != 0; }
    
    // Upload to shader
    void upload_to_shader(Shader* shader);
    
private:
    std::vector<Light> m_lights;
    
    unsigned int m_hdri_texture = 0;
    float m_hdri_intensity = 1.0f;
    float m_hdri_rotation = 0.0f;
    
    void create_default_lights();
};

} // namespace PathTracing