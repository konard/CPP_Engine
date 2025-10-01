#include "scene/FreeCamera.h"
#include "core/Logger.h"
#include <algorithm>
#include <cmath>

namespace MiniGPU {

FreeCamera::FreeCamera() {
    // Set default settings optimized for editor
    m_settings.movement_speed = 5.0f;
    m_settings.sprint_multiplier = 3.0f;
    m_settings.slow_multiplier = 0.3f;
    m_settings.rotation_speed = 0.15f;
    
    // Minimal smoothing for responsive editor controls
    m_settings.movement_smoothing = 0.05f;
    m_settings.rotation_smoothing = 0.05f;
    
    LOG_INFO("FreeCamera initialized");
}

void FreeCamera::update(float dt) {
    // Handle focus animation
    if (m_is_focusing) {
        m_focus_progress += dt / m_focus_duration;
        
        if (m_focus_progress >= 1.0f) {
            m_focus_progress = 1.0f;
            m_is_focusing = false;
        }
        
        // Smooth ease-out interpolation
        float t = m_focus_progress;
        float ease = 1.0f - std::pow(1.0f - t, 3.0f); // Cubic ease-out
        
        // Interpolate position
        m_target_position = lerp(m_focus_start_pos, m_focus_target_pos, ease);
        
        // Interpolate rotation
        float yaw_diff = m_focus_target_yaw - m_focus_start_yaw;
        if (yaw_diff > 180.0f) yaw_diff -= 360.0f;
        if (yaw_diff < -180.0f) yaw_diff += 360.0f;
        
        m_target_yaw = m_focus_start_yaw + yaw_diff * ease;
        m_target_pitch = std::lerp(m_focus_start_pitch, m_focus_target_pitch, ease);
    }
    
    // Apply velocity
    apply_velocity(dt);
    
    // Call base update for smoothing and vector updates
    CameraBase::update(dt);
}

void FreeCamera::process_keyboard(uint32_t movement_flags, float dt, bool sprint, bool slow) {
    if (m_is_focusing) {
        // Don't allow movement during focus animation
        return;
    }
    
    // Calculate desired velocity based on input
    Vec3 desired_velocity{0.0f, 0.0f, 0.0f};
    
    if (movement_flags & CAMERA_MOVEMENT_FORWARD) {
        desired_velocity += m_forward;
    }
    if (movement_flags & CAMERA_MOVEMENT_BACKWARD) {
        desired_velocity -= m_forward;
    }
    if (movement_flags & CAMERA_MOVEMENT_RIGHT) {
        desired_velocity += m_right;
    }
    if (movement_flags & CAMERA_MOVEMENT_LEFT) {
        desired_velocity -= m_right;
    }
    if (movement_flags & CAMERA_MOVEMENT_UP) {
        desired_velocity += m_world_up;
    }
    if (movement_flags & CAMERA_MOVEMENT_DOWN) {
        desired_velocity -= m_world_up;
    }
    
    // Normalize to prevent faster diagonal movement
    if (desired_velocity.lengthSq() > 0.001f) {
        desired_velocity = desired_velocity.normalized();
    }
    
    // Apply speed modifiers
    float speed = m_base_speed;
    if (sprint) speed *= m_settings.sprint_multiplier;
    if (slow) speed *= m_settings.slow_multiplier;
    
    desired_velocity *= speed;
    
    // Smooth acceleration/deceleration
    if (desired_velocity.lengthSq() > 0.001f) {
        // Accelerate towards desired velocity
        Vec3 delta = desired_velocity - m_velocity;
        float delta_len = delta.length();
        
        if (delta_len > 0.001f) {
            float accel = m_acceleration * dt;
            if (accel >= delta_len) {
                m_velocity = desired_velocity;
            } else {
                m_velocity += delta * (accel / delta_len);
            }
        }
        
        m_current_speed = m_velocity.length();
    } else {
        // Decelerate to stop
        float vel_len = m_velocity.length();
        
        if (vel_len > 0.001f) {
            float decel = m_deceleration * dt;
            if (decel >= vel_len) {
                m_velocity = Vec3{0.0f, 0.0f, 0.0f};
                m_current_speed = 0.0f;
            } else {
                m_velocity -= m_velocity * (decel / vel_len);
                m_current_speed = m_velocity.length();
            }
        }
    }
}

void FreeCamera::apply_velocity(float dt) {
    if (m_is_focusing) {
        return;
    }
    
    if (m_velocity.lengthSq() > 0.001f) {
        m_target_position += m_velocity * dt;
        m_changed = true;
    }
}

void FreeCamera::process_mouse_movement(float delta_x, float delta_y, bool rotate_enabled) {
    if (!rotate_enabled || m_is_focusing) {
        return;
    }
    
    // Apply mouse sensitivity
    float yaw_delta = delta_x * m_mouse_sensitivity;
    float pitch_delta = -delta_y * m_mouse_sensitivity;
    
    rotate(yaw_delta, pitch_delta, 0.0f);
}

void FreeCamera::process_mouse_scroll(float delta) {
    if (m_is_focusing) {
        return;
    }
    
    // Adjust movement speed with mouse wheel
    m_base_speed += delta * 0.5f;
    m_base_speed = std::clamp(m_base_speed, 0.5f, 50.0f);
    
    LOG_DEBUG("Camera speed adjusted to {:.1f}", m_base_speed);
}

void FreeCamera::focus_on_point(const Vec3& point, float distance) {
    // Start focus animation
    m_is_focusing = true;
    m_focus_progress = 0.0f;
    
    m_focus_start_pos = m_position;
    m_focus_start_yaw = m_yaw;
    m_focus_start_pitch = m_pitch;
    
    // Calculate target position (distance away from point)
    Vec3 direction = (m_position - point).normalized();
    if (direction.lengthSq() < 0.001f) {
        direction = Vec3{0.0f, 0.0f, 1.0f};
    }
    
    m_focus_target_pos = point + direction * distance;
    
    // Calculate target rotation to look at point
    Vec3 to_point = (point - m_focus_target_pos).normalized();
    m_focus_target_yaw = std::atan2(to_point.z, to_point.x) * (180.0f / M_PI);
    m_focus_target_pitch = std::asin(to_point.y) * (180.0f / M_PI);
    
    // Stop velocity
    m_velocity = Vec3{0.0f, 0.0f, 0.0f};
    m_current_speed = 0.0f;
    
    LOG_INFO("Focusing camera on point [{:.1f}, {:.1f}, {:.1f}]", point.x, point.y, point.z);
}

void FreeCamera::focus_on_bounds(const Vec3& min_bounds, const Vec3& max_bounds) {
    Vec3 center = (min_bounds + max_bounds) * 0.5f;
    Vec3 size = max_bounds - min_bounds;
    float radius = size.length() * 0.5f;
    
    // Distance should encompass entire bounds
    float distance = std::max(radius * 2.5f, 2.0f);
    
    focus_on_point(center, distance);
}

} // namespace MiniGPU