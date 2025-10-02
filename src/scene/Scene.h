#pragma once

#include "Object.h"
#include <vector>
#include <memory>
#include <string>

class Scene {
public:
    Scene();
    ~Scene() = default;
    
    void update(float dt);
    void createDefaultScene();
    void clear();
    
    void addObject(std::unique_ptr<Object> object);
    void removeObject(int index);
    
    const std::vector<std::unique_ptr<Object>>& getObjects() const { return m_objects; }
    std::vector<std::unique_ptr<Object>>& getObjects() { return m_objects; }
    
    int getObjectCount() const { return static_cast<int>(m_objects.size()); }
    int getObjectIndex(const Object* object) const;
    Object* getObjectByName(const std::string& name);
    
    Object* getSelectedObject() const { return m_selectedObject; }
    void setSelectedObject(Object* object) { m_selectedObject = object; }
    int getSelectedIndex() const;
    
    void saveToDisk(const std::string& filePath);
    bool loadFromDisk(const std::string& filePath);
    
    static std::unique_ptr<Scene> createEmptyScene();
    
    void clearChanged() { m_changed = false; }
    void markChanged() { m_changed = true; }

    bool hasChanged() const { return m_sceneChanged; }
    void markDirty() { m_sceneChanged = true; }
    void clearDirty() { m_sceneChanged = false; }


private:
    std::vector<std::unique_ptr<Object>> m_objects;
    Object* m_selectedObject = nullptr;
    bool m_sceneChanged = true;
};