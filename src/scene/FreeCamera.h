#pragma once

#include "scene/CameraBase.h"

namespace MiniGPU {

/**
 * @brief Free-flying camera for editor viewport
 * 
 * Features:
 * - WASD movement with sprint/slow modifiers
 * - Mouse look (right-click + drag)
 * - Smooth acceleration and deceleration
 * - Focus on objects (F key)
 * - Mouse wheel zoom (adjusts movement speed)
 */
class FreeCamera : public CameraBase {
public:
    FreeCamera();
    ~FreeCamera() override = default;
    
    void update(float dt) override;
    
    void process_keyboard(uint32_t movement_flags, float dt, bool sprint, bool slow);
    void process_mouse_movement(float delta_x, float delta_y, bool rotate_enabled);
    void process_mouse_scroll(float delta);
    
    void focus_on_point(const Vec3& point, float distance = 5.0f);
    void focus_on_bounds(const Vec3& min_bounds, const Vec3& max_bounds);
    
    void set_base_speed(float speed) { m_base_speed = speed; }
    float get_base_speed() const { return m_base_speed; }
    
    float get_current_speed() const { return m_current_speed; }
    
private:
    void update_velocity(float dt);
    void apply_velocity(float dt);
    
    // Movement state
    Vec3 m_velocity{0.0f, 0.0f, 0.0f};
    float m_base_speed = 5.0f;
    float m_current_speed = 5.0f;
    
    // Acceleration
    float m_acceleration = 20.0f;
    float m_deceleration = 10.0f;
    
    // Mouse sensitivity
    float m_mouse_sensitivity = 0.15f;
    
    // Focus animation
    bool m_is_focusing = false;
    Vec3 m_focus_start_pos;
    Vec3 m_focus_target_pos;
    float m_focus_start_yaw;
    float m_focus_start_pitch;
    float m_focus_target_yaw;
    float m_focus_target_pitch;
    float m_focus_progress = 0.0f;
    float m_focus_duration = 0.3f;
};

} // namespace MiniGPU