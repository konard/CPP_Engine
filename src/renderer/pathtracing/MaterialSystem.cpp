#include "renderer/pathtracing/MaterialSystem.h"
#include "renderer/Shader.h"
#include "core/Logger.h"

namespace PathTracing {

MaterialSystem::MaterialSystem() {
    create_default_materials();
}

void MaterialSystem::create_default_materials() {
    // Material 0: Diffuse white
    PBRMaterial white;
    white.albedo = Vec3{0.8f, 0.8f, 0.8f};
    white.metallic = 0.0f;
    white.roughness = 1.0f;
    white.type = MaterialType::Lambertian;
    m_materials.push_back(white);
    
    // Material 1: Metallic
    PBRMaterial metal;
    metal.albedo = Vec3{0.95f, 0.95f, 0.95f};
    metal.metallic = 1.0f;
    metal.roughness = 0.1f;
    metal.type = MaterialType::GGX;
    m_materials.push_back(metal);
    
    // Material 2: Glass
    PBRMaterial glass;
    glass.albedo = Vec3{1.0f, 1.0f, 1.0f};
    glass.metallic = 0.0f;
    glass.roughness = 0.0f;
    glass.ior = 1.5f;
    glass.type = MaterialType::Glass;
    m_materials.push_back(glass);
    
    LOG_INFO("MaterialSystem initialized with {} default materials", m_materials.size());
}

int MaterialSystem::create_material(const PBRMaterial& material) {
    int id = static_cast<int>(m_materials.size());
    m_materials.push_back(material);
    return id;
}

void MaterialSystem::update_material(int id, const PBRMaterial& material) {
    if (id >= 0 && id < static_cast<int>(m_materials.size())) {
        m_materials[id] = material;
    } else {
        LOG_WARN("Invalid material ID: {}", id);
    }
}

void MaterialSystem::delete_material(int id) {
    if (id >= 0 && id < static_cast<int>(m_materials.size())) {
        m_materials.erase(m_materials.begin() + id);
    }
}

const PBRMaterial& MaterialSystem::get_material(int id) const {
    static PBRMaterial default_mat;
    if (id >= 0 && id < static_cast<int>(m_materials.size())) {
        return m_materials[id];
    }
    LOG_WARN("Invalid material ID: {}, returning default", id);
    return default_mat;
}

int MaterialSystem::create_preset_material(const std::string& preset_name) {
    PBRMaterial mat;
    
    if (preset_name == "Gold") {
        mat.albedo = Vec3{1.0f, 0.765557f, 0.336057f};
        mat.metallic = 1.0f;
        mat.roughness = 0.2f;
        mat.type = MaterialType::GGX;
    } 
    else if (preset_name == "Silver") {
        mat.albedo = Vec3{0.971519f, 0.959915f, 0.915324f};
        mat.metallic = 1.0f;
        mat.roughness = 0.1f;
        mat.type = MaterialType::GGX;
    } 
    else if (preset_name == "Copper") {
        mat.albedo = Vec3{0.955008f, 0.637427f, 0.538163f};
        mat.metallic = 1.0f;
        mat.roughness = 0.3f;
        mat.type = MaterialType::GGX;
    }
    else if (preset_name == "Chrome") {
        mat.albedo = Vec3{0.549585f, 0.556114f, 0.554256f};
        mat.metallic = 1.0f;
        mat.roughness = 0.05f;
        mat.type = MaterialType::GGX;
    }
    else if (preset_name == "Glass") {
        mat.albedo = Vec3{1.0f, 1.0f, 1.0f};
        mat.metallic = 0.0f;
        mat.roughness = 0.0f;
        mat.ior = 1.5f;
        mat.type = MaterialType::Glass;
    }
    else if (preset_name == "Diamond") {
        mat.albedo = Vec3{1.0f, 1.0f, 1.0f};
        mat.metallic = 0.0f;
        mat.roughness = 0.0f;
        mat.ior = 2.417f;
        mat.type = MaterialType::Glass;
    }
    else if (preset_name == "Water") {
        mat.albedo = Vec3{0.8f, 0.9f, 1.0f};
        mat.metallic = 0.0f;
        mat.roughness = 0.0f;
        mat.ior = 1.33f;
        mat.type = MaterialType::Glass;
    }
    else if (preset_name == "Plastic") {
        mat.albedo = Vec3{0.8f, 0.2f, 0.2f};
        mat.metallic = 0.0f;
        mat.roughness = 0.4f;
        mat.type = MaterialType::GGX;
    }
    else if (preset_name == "Rubber") {
        mat.albedo = Vec3{0.1f, 0.1f, 0.1f};
        mat.metallic = 0.0f;
        mat.roughness = 0.9f;
        mat.type = MaterialType::Lambertian;
    }
    else if (preset_name == "Marble") {
        mat.albedo = Vec3{0.9f, 0.9f, 0.85f};
        mat.metallic = 0.0f;
        mat.roughness = 0.3f;
        mat.type = MaterialType::GGX;
    }
    else if (preset_name == "Concrete") {
        mat.albedo = Vec3{0.6f, 0.6f, 0.6f};
        mat.metallic = 0.0f;
        mat.roughness = 0.8f;
        mat.type = MaterialType::Lambertian;
    }
    else if (preset_name == "Wood") {
        mat.albedo = Vec3{0.55f, 0.35f, 0.2f};
        mat.metallic = 0.0f;
        mat.roughness = 0.7f;
        mat.type = MaterialType::Lambertian;
    }
    else if (preset_name == "Emissive_White") {
        mat.albedo = Vec3{1.0f, 1.0f, 1.0f};
        mat.emission = Vec3{1.0f, 1.0f, 1.0f};
        mat.emission_strength = 5.0f;
        mat.type = MaterialType::Emissive;
    }
    else if (preset_name == "Emissive_Red") {
        mat.albedo = Vec3{1.0f, 0.0f, 0.0f};
        mat.emission = Vec3{1.0f, 0.0f, 0.0f};
        mat.emission_strength = 3.0f;
        mat.type = MaterialType::Emissive;
    }
    else {
        LOG_WARN("Unknown preset: {}, using default white", preset_name);
        mat.albedo = Vec3{0.8f, 0.8f, 0.8f};
        mat.type = MaterialType::Lambertian;
    }
    
    return create_material(mat);
}

void MaterialSystem::upload_to_shader(Shader* shader) {
    if (!shader) return;
    
    // Upload material count
    shader->setInt("u_numMaterials", static_cast<int>(m_materials.size()));
    
    // Upload material array (limited to 64 materials for now)
    for (size_t i = 0; i < m_materials.size() && i < 64; ++i) {
        const auto& mat = m_materials[i];
        std::string base = "u_materials[" + std::to_string(i) + "]";
        
        shader->setVec3(base + ".albedo", mat.albedo);
        shader->setFloat(base + ".metallic", mat.metallic);
        shader->setFloat(base + ".roughness", mat.roughness);
        shader->setFloat(base + ".ior", mat.ior);
        shader->setVec3(base + ".emission", mat.emission);
        shader->setFloat(base + ".emission_strength", mat.emission_strength);
        shader->setInt(base + ".type", static_cast<int>(mat.type));
        
        shader->setInt(base + ".albedo_texture_id", mat.albedo_texture_id);
        shader->setInt(base + ".normal_texture_id", mat.normal_texture_id);
        shader->setInt(base + ".roughness_texture_id", mat.roughness_texture_id);
        shader->setInt(base + ".metallic_texture_id", mat.metallic_texture_id);
    }
}

std::vector<std::string> MaterialSystem::get_preset_names() const {
    return {
        "Gold", "Silver", "Copper", "Chrome",
        "Glass", "Diamond", "Water",
        "Plastic", "Rubber", "Marble", "Concrete", "Wood",
        "Emissive_White", "Emissive_Red"
    };
}

} // namespace PathTracing