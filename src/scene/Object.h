#pragma once

#include "Material.h"
#include "Transform.h"
#include <string>
#include <memory>

enum class ObjectType {
    Sphere,
    Plane,
    Cube,
    Mesh
};

// Intersection data for ray tracing
struct IntersectionData {
    ObjectType type;
    Vec3 position;
    Vec3 scale;
    Vec3 normal;
    Vec3 color;
    Vec3 emission;
    int materialType;
    float roughness;
    float metalness;
    float ior;
};

class Renderer;

class Object {
public:
    Object(const std::string& name, ObjectType type);
    virtual ~Object() = default;
    
    virtual void update(float dt);
    virtual void render(Renderer& renderer) const;
    virtual void getIntersectionData(struct IntersectionData& data) const;
    
    // Name
    const std::string& getName() const { return m_name; }
    void setName(const std::string& name) { m_name = name; }
    
    // Type
    ObjectType getType() const { return m_type; }
    
    // Transform
    Transform& getTransform() { return m_transform; }
    const Transform& getTransform() const { return m_transform; }
    
    // Material
    Material& getMaterial() { return m_material; }
    const Material& getMaterial() const { return m_material; }
    
    // Scale (shortcut)
    Vec3 getScale() const { return m_transform.scale; }
    void setScale(const Vec3& scale) { m_transform.scale = scale; }
    
    // Selection state
    bool isSelected() const { return m_selected; }
    void setSelected(bool selected) { m_selected = selected; }
    
    // Visibility
    bool isVisible() const { return m_visible; }
    void setVisible(bool visible) { m_visible = visible; }
    
private:
    std::string m_name;
    ObjectType m_type;
    Transform m_transform;
    Material m_material;
    bool m_selected = false;
    bool m_visible = true;
};