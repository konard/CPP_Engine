#pragma once

#include "scene/CameraBase.h"

namespace MiniGPU {

/**
 * @brief Orbit camera for object inspection
 * 
 * Features:
 * - Orbits around a target point
 * - Mouse drag to rotate
 * - Mouse wheel to zoom in/out
 * - Alt+Middle mouse to pan
 * - Smooth transitions between targets
 */
class OrbitCamera : public CameraBase {
public:
    OrbitCamera();
    ~OrbitCamera() override = default;
    
    void update(float dt) override;
    void reset() override;
    
    // === Target Control ===
    void set_target(const Vec3& target);
    Vec3 get_target() const { return m_target; }
    
    void set_distance(float distance);
    float get_distance() const { return m_distance; }
    
    // === Input Handling ===
    void process_rotate(float delta_x, float delta_y);
    void process_pan(float delta_x, float delta_y);
    void process_zoom(float delta);
    
    // === Distance Limits ===
    void set_distance_limits(float min_dist, float max_dist);
    
    // === Auto-frame ===
    void frame_bounds(const Vec3& min_bounds, const Vec3& max_bounds);
    
private:
    void update_position_from_orbit();
    
    // Orbit parameters
    Vec3 m_target{0.0f, 0.0f, 0.0f};
    Vec3 m_target_goal{0.0f, 0.0f, 0.0f};
    
    float m_distance = 10.0f;
    float m_target_distance = 10.0f;
    
    float m_min_distance = 0.5f;
    float m_max_distance = 100.0f;
    
    // Orbit angles (in degrees)
    float m_orbit_yaw = -90.0f;
    float m_orbit_pitch = 20.0f;
    
    // Mouse sensitivity
    float m_rotate_sensitivity = 0.3f;
    float m_pan_sensitivity = 0.005f;
    float m_zoom_sensitivity = 0.5f;
};

} // namespace MiniGPU