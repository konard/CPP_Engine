#pragma once

#include "core/modules/Module.h"
#include <memory>

class Scene;
class Camera;

namespace MiniGPU {

class SceneModule : public Module {
public:
    SceneModule();
    ~SceneModule() override;

    bool initialize() override;
    void shutdown() override;
    void update(float dt) override;

    Scene* scene() const { return m_scene.get(); }
    Camera* camera() const { return m_camera.get(); }

private:
    std::unique_ptr<Scene> m_scene;
    std::unique_ptr<Camera> m_camera;
};

} // namespace MiniGPU