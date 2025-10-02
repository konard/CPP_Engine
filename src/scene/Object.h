#pragma once

#include "Material.h"
#include "Transform.h"
#include <string>
#include <memory>

enum class ObjectType {
    Sphere,
    Plane,
    Cube,
    Mesh  // For future expansion
};

// Forward declarations
class ShaderProgram;
class Renderer;

class Object {
public:
    Object(const std::string& name, ObjectType type);
    virtual ~Object() = default;
    
    virtual void update(float dt);
    virtual void render(Renderer& renderer) const;
    
    // Geometry data access for ray tracing
    virtual void getIntersectionData(struct IntersectionData& data) const;
    
    // Accessors
    const std::string& getName() const { return m_name; }
    void setName(const std::string& name) { m_name = name; }
    
    ObjectType getType() const { return m_type; }  
    const std::string& getTypeString() const { return m_typeString; }
    void setTypeString(const std::string& type) { m_typeString = type; }

    
    Transform& getTransform() { return m_transform; }
    const Transform& getTransform() const { return m_transform; }
    
    Material& getMaterial() { return m_material; }
    const Material& getMaterial() const { return m_material; }
    
    Vec3 getScale() const { return m_transform.scale; }
    void setScale(const Vec3& scale) { m_transform.scale = scale; }
    
    bool isSelected() const { return m_selected; }
    void setSelected(bool selected) { m_selected = selected; }
    
    // For editor visibility
    bool isVisible() const { return m_visible; }
    void setVisible(bool visible) { m_visible = visible; }

     // Type
    const std::string& getType() const { return m_type; }
    void setType(const std::string& type) { m_type = type; }
    
    // Material properties
    const Vec3& getColor() const { return m_color; }
    void setColor(const Vec3& color) { m_color = color; }
    
    float getMetalness() const { return m_metalness; }
    void setMetalness(float metalness) { m_metalness = metalness; }
    
    float getRoughness() const { return m_roughness; }
    void setRoughness(float roughness) { m_roughness = roughness; }
    
    float getIOR() const { return m_ior; }
    void setIOR(float ior) { m_ior = ior; }
    
    const Vec3& getEmission() const { return m_emission; }
    void setEmission(const Vec3& emission) { m_emission = emission; }
    
    int getMaterialType() const { return m_materialType; }
    void setMaterialType(int type) { m_materialType = type; }

private:
    std::string m_name;
    ObjectType m_type;
    Transform m_transform;
    Material m_material;
    bool m_selected = false;
    bool m_visible = true;

    std::string m_type = "Sphere";  // "Sphere", "Plane", "Cube"
    Vec3 m_color{0.8f, 0.8f, 0.8f};
    float m_metalness = 0.0f;
    float m_roughness = 0.5f;
    float m_ior = 1.5f;
    Vec3 m_emission{0.0f, 0.0f, 0.0f};
    int m_materialType = 0;  // 0=Lambertian, 1=GGX, 2=Glass, 4=Emissive
};

// Structure for passing primitive data to shaders/ray tracing
struct IntersectionData {
    ObjectType type;
    Vec3 position;
    Vec3 scale;
    Vec3 color;
    int materialType;
    float roughness;
    float ior;
    float metalness;
    Vec3 emission;
    Vec3 normal; // For planes
    
    // For meshes
    unsigned int vertexCount = 0;
    const float* vertices = nullptr;
    unsigned int indexCount = 0;
    const unsigned int* indices = nullptr;
};