#pragma once

#include "math/Vec3.h"
#include <vector>
#include <string>

namespace PathTracing {

enum class MaterialType {
    Lambertian = 0,  // Diffuse
    GGX = 1,         // Microfacet specular
    Glass = 2,       // Dielectric
    Subsurface = 3,  // SSS (future)
    Emissive = 4     // Light source
};

struct PBRMaterial {
    Vec3 albedo{0.8f, 0.8f, 0.8f};
    float metallic = 0.0f;
    float roughness = 0.5f;
    float ior = 1.5f;
    Vec3 emission{0.0f, 0.0f, 0.0f};
    float emission_strength = 1.0f;
    
    MaterialType type = MaterialType::Lambertian;
    
    // Texture slots (future)
    int albedo_texture_id = -1;
    int normal_texture_id = -1;
    int roughness_texture_id = -1;
    int metallic_texture_id = -1;
};

class MaterialSystem {
public:
    MaterialSystem();
    ~MaterialSystem() = default;
    
    // Material creation
    int create_material(const PBRMaterial& material);
    void update_material(int id, const PBRMaterial& material);
    void delete_material(int id);
    
    const PBRMaterial& get_material(int id) const;
    
    // Presets (Unreal-like material library)
    int create_preset_material(const std::string& preset_name);
    
    // Upload to shader
    void upload_to_shader(class Shader* shader);
    
private:
    std::vector<PBRMaterial> m_materials;
    
    void create_default_materials();
};

} // namespace PathTracing