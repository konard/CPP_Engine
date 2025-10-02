#pragma once

#include "math/Vec3.h"
#include <vector>
#include <string>

namespace PathTracing {

// Forward declaration
class Shader;

enum class MaterialType {
    Lambertian = 0,
    GGX = 1,
    Glass = 2,
    Subsurface = 3,
    Emissive = 4
};

struct PBRMaterial {
    Vec3 albedo{0.8f, 0.8f, 0.8f};
    float metallic = 0.0f;
    float roughness = 0.5f;
    float ior = 1.5f;
    Vec3 emission{0.0f, 0.0f, 0.0f};
    float emission_strength = 1.0f;
    
    MaterialType type = MaterialType::Lambertian;
    
    int albedo_texture_id = -1;
    int normal_texture_id = -1;
    int roughness_texture_id = -1;
    int metallic_texture_id = -1;
};

class MaterialSystem {
public:
    MaterialSystem();
    ~MaterialSystem() = default;
    
    int create_material(const PBRMaterial& material);
    void update_material(int id, const PBRMaterial& material);
    void delete_material(int id);
    
    const PBRMaterial& get_material(int id) const;
    
    // Presets
    int create_preset_material(const std::string& preset_name);
    std::vector<std::string> get_preset_names() const;  // ДОБАВЛЕНО
    
    // Upload to shader
    void upload_to_shader(Shader* shader);
    
private:
    std::vector<PBRMaterial> m_materials;
    
    void create_default_materials();
};

} // namespace PathTracing