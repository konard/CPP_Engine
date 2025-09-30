#pragma once

#include "core/modules/Module.h"
#include <memory>

class Renderer;
class Scene;
class Camera;

namespace MiniGPU {

class RenderingModule : public Module {
public:
    RenderingModule();
    ~RenderingModule() override;

    bool initialize() override;
    void shutdown() override;

    void render(const Scene& scene, const Camera& camera);
    void clear();
    
    Renderer* renderer() const { return m_renderer.get(); }
    
    void set_viewport_size(int width, int height);
    void reload_shaders();

private:
    std::unique_ptr<Renderer> m_renderer;
};

} // namespace MiniGPU