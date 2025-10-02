#include "MaterialSystem.h"
#include "renderer/Shader.h"
#include "core/Logger.h"

namespace PathTracing {

MaterialSystem::MaterialSystem() {
    create_default_materials();
}

void MaterialSystem::create_default_materials() {
    // Default diffuse white
    PBRMaterial white;
    white.albedo = Vec3{0.8f, 0.8f, 0.8f};
    white.type = MaterialType::Lambertian;
    m_materials.push_back(white);
    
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
    return default_mat;
}

int MaterialSystem::create_preset_material(const std::string& preset_name) {
    PBRMaterial mat;
    
    if (preset_name == "Gold") {
        mat.albedo = Vec3{1.0f, 0.8f, 0.0f};
        mat.metallic = 1.0f;
        mat.roughness = 0.2f;
        mat.type = MaterialType::GGX;
    } else if (preset_name == "Silver") {
        mat.albedo = Vec3{0.95f, 0.95f, 0.95f};
        mat.metallic = 1.0f;
        mat.roughness = 0.1f;
        mat.type = MaterialType::GGX;
    } else if (preset_name == "Glass") {
        mat.albedo = Vec3{1.0f, 1.0f, 1.0f};
        mat.ior = 1.5f;
        mat.roughness = 0.0f;
        mat.type = MaterialType::Glass;
    } else if (preset_name == "Plastic") {
        mat.albedo = Vec3{0.8f, 0.2f, 0.2f};
        mat.roughness = 0.4f;
        mat.metallic = 0.0f;
        mat.type = MaterialType::Lambertian;
    } else if (preset_name == "Marble") {
        mat.albedo = Vec3{0.9f, 0.9f, 0.85f};
        mat.roughness = 0.3f;
        mat.metallic = 0.0f;
        mat.type = MaterialType::GGX;
    } else if (preset_name == "Copper") {
        mat.albedo = Vec3{0.95f, 0.6f, 0.4f};
        mat.metallic = 1.0f;
        mat.roughness = 0.3f;
        mat.type = MaterialType::GGX;
    } else if (preset_name == "Diamond") {
        mat.albedo = Vec3{1.0f, 1.0f, 1.0f};
        mat.ior = 2.42f;
        mat.type = MaterialType::Glass;
    }
    
    return create_material(mat);
}

void MaterialSystem::upload_to_shader(Shader* shader) {
    // Upload material array to shader (if needed)
    // For now, materials are uploaded per-object in scene data
}

} // namespace PathTracing