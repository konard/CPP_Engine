#pragma once

#include "scene/CameraBase.h"
#include "scene/FreeCamera.h"
#include "scene/OrbitCamera.h"
#include <memory>

namespace MiniGPU {

enum class CameraMode {
    Free,    // Free-flying camera
    Orbit,   // Orbit around target
};

/**
 * @brief High-level camera controller for editor
 * 
 * Manages multiple camera types and provides unified interface.
 * Handles input routing and camera switching.
 */
class CameraController {
public:
    CameraController();
    ~CameraController() = default;
    
    // === Update ===
    void update(float dt, bool viewport_focused);
    
    // === Mode Switching ===
    void set_mode(CameraMode mode);
    CameraMode get_mode() const { return m_current_mode; }
    
    // === Camera Access ===
    CameraBase* get_active_camera();
    const CameraBase* get_active_camera() const;
    
    FreeCamera* get_free_camera() { return m_free_camera.get(); }
    OrbitCamera* get_orbit_camera() { return m_orbit_camera.get(); }
    
    // === Input Processing ===
    void process_input(float dt);
    
    // === Quick Actions ===
    void focus_on_point(const Vec3& point, float distance = 5.0f);
    void focus_on_bounds(const Vec3& min_bounds, const Vec3& max_bounds);
    void reset_camera();
    
    // === Settings ===
    void set_mouse_sensitivity(float sensitivity);
    void set_movement_speed(float speed);
    
private:
    void handle_keyboard_input(float dt);
    void handle_mouse_input(float dt);
    
    std::unique_ptr<FreeCamera> m_free_camera;
    std::unique_ptr<OrbitCamera> m_orbit_camera;
    
    CameraMode m_current_mode = CameraMode::Free;
    
    // Input state
    bool m_viewport_focused = false;
    bool m_mouse_captured = false;
};

} // namespace MiniGPU