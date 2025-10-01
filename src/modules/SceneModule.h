#pragma once

#include "core/modules/Module.h"
#include <memory>

class Scene;

namespace MiniGPU {

class CameraModule;

/**
 * @brief Scene management module
 * 
 * Manages scene lifecycle and objects.
 * Works with CameraModule for rendering.
 */
class SceneModule : public Module {
public:
    SceneModule();
    ~SceneModule() override;

    bool initialize() override;
    void shutdown() override;
    void update(float dt) override;

    Scene* scene() const { return m_scene.get(); }
    
    // Camera module dependency
    void set_camera_module(CameraModule* camera_module) { m_camera_module = camera_module; }
    CameraModule* camera_module() const { return m_camera_module; }

private:
    std::unique_ptr<Scene> m_scene;
    CameraModule* m_camera_module = nullptr;  // Dependency injection
};

} // namespace MiniGPU