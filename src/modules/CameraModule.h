#pragma once

#include "core/modules/Module.h"
#include "scene/CameraBase.h"
#include "scene/FreeCamera.h"
#include "scene/OrbitCamera.h"
#include <memory>

namespace MiniGPU {

enum class CameraMode {
    Free,    // Free-flying camera (WASD + mouse)
    Orbit,   // Orbit around target
};

/**
 * @brief Camera system module
 * 
 * Manages camera lifecycle and provides unified access to camera system.
 * Integrates with module architecture for clean dependency management.
 */
class CameraModule : public Module {
public:
    CameraModule();
    ~CameraModule() override;
    
    bool initialize() override;
    void shutdown() override;
    void update(float dt) override;
    
    // === Mode Management ===
    void set_mode(CameraMode mode);
    CameraMode get_mode() const { return m_current_mode; }
    
    // === Camera Access ===
    CameraBase* get_active_camera();
    const CameraBase* get_active_camera() const;
    
    FreeCamera* get_free_camera() { return m_free_camera.get(); }
    OrbitCamera* get_orbit_camera() { return m_orbit_camera.get(); }
    
    const FreeCamera* get_free_camera() const { return m_free_camera.get(); }
    const OrbitCamera* get_orbit_camera() const { return m_orbit_camera.get(); }
    
    // === Input Control ===
    void set_viewport_focused(bool focused) { m_viewport_focused = focused; }
    bool is_viewport_focused() const { return m_viewport_focused; }
    
    void process_input(float dt);
    
    // === Quick Actions ===
    void focus_on_point(const Vec3& point, float distance = 5.0f);
    void focus_on_bounds(const Vec3& min_bounds, const Vec3& max_bounds);
    void reset_active_camera();
    
    // === Settings ===
    void set_mouse_sensitivity(float sensitivity);
    void set_movement_speed(float speed);
    
private:
    void handle_keyboard_input(float dt);
    void handle_mouse_input(float dt);
    void switch_camera_mode(CameraMode new_mode);
    
    std::unique_ptr<FreeCamera> m_free_camera;
    std::unique_ptr<OrbitCamera> m_orbit_camera;
    
    CameraMode m_current_mode = CameraMode::Free;
    bool m_viewport_focused = false;
    bool m_mouse_captured = false;
};

} // namespace MiniGPU