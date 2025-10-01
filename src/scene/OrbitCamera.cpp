#include "scene/OrbitCamera.h"
#include "core/Logger.h"
#include <algorithm>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace MiniGPU {

OrbitCamera::OrbitCamera() {
    // Set default settings for orbit camera
    m_settings.movement_smoothing = 0.08f;
    m_settings.rotation_smoothing = 0.08f;
    
    m_orbit_yaw = -90.0f;
    m_orbit_pitch = 20.0f;
    m_distance = 10.0f;
    m_target_distance = 10.0f;
    
    update_position_from_orbit();
    
    LOG_INFO("OrbitCamera initialized");
}

void OrbitCamera::update(float dt) {
    // Smooth target interpolation
    if ((m_target - m_target_goal).lengthSq() > 0.001f) {
        float target_factor = 1.0f - std::exp(-dt / m_settings.movement_smoothing);
        m_target = lerp(m_target, m_target_goal, target_factor);
    }
    
    // Smooth distance interpolation
    if (std::abs(m_distance - m_target_distance) > 0.001f) {
        float dist_factor = 1.0f - std::exp(-dt / m_settings.movement_smoothing);
        m_distance = std::lerp(m_distance, m_target_distance, dist_factor);
    }
    
    // Update position based on orbit parameters
    update_position_from_orbit();
    
    // Update rotation to always look at target
    look_at(m_target);
    
    // Call base update
    CameraBase::update(dt);
}

void OrbitCamera::reset() {
    m_target = Vec3{0.0f, 0.0f, 0.0f};
    m_target_goal = m_target;
    m_distance = 10.0f;
    m_target_distance = 10.0f;
    m_orbit_yaw = -90.0f;
    m_orbit_pitch = 20.0f;
    
    update_position_from_orbit();
    CameraBase::reset();
    
    LOG_INFO("OrbitCamera reset");
}

void OrbitCamera::set_target(const Vec3& target) {
    m_target_goal = target;
    m_changed = true;
}

void OrbitCamera::set_distance(float distance) {
    m_target_distance = std::clamp(distance, m_min_distance, m_max_distance);
    m_changed = true;
}

void OrbitCamera::process_rotate(float delta_x, float delta_y) {
    m_orbit_yaw += delta_x * m_rotate_sensitivity;
    m_orbit_pitch -= delta_y * m_rotate_sensitivity;
    
    // Clamp pitch
    m_orbit_pitch = std::clamp(m_orbit_pitch, -89.0f, 89.0f);
    
    // Normalize yaw
    while (m_orbit_yaw > 180.0f) m_orbit_yaw -= 360.0f;
    while (m_orbit_yaw < -180.0f) m_orbit_yaw += 360.0f;
    
    m_changed = true;
}

void OrbitCamera::process_pan(float delta_x, float delta_y) {
    // Pan in screen space
    Vec3 right_movement = m_right * (-delta_x * m_pan_sensitivity * m_distance);
    Vec3 up_movement = m_up * (delta_y * m_pan_sensitivity * m_distance);
    
    Vec3 pan_delta = right_movement + up_movement;
    m_target_goal += pan_delta;
    
    m_changed = true;
}

void OrbitCamera::process_zoom(float delta) {
    float zoom_amount = delta * m_zoom_sensitivity * m_distance * 0.1f;
    m_target_distance -= zoom_amount;
    m_target_distance = std::clamp(m_target_distance, m_min_distance, m_max_distance);
    
    m_changed = true;
}

void OrbitCamera::set_distance_limits(float min_dist, float max_dist) {
    m_min_distance = std::max(0.1f, min_dist);
    m_max_distance = std::max(m_min_distance + 0.1f, max_dist);
    
    // Clamp current distance
    m_target_distance = std::clamp(m_target_distance, m_min_distance, m_max_distance);
    m_distance = std::clamp(m_distance, m_min_distance, m_max_distance);
}

void OrbitCamera::frame_bounds(const Vec3& min_bounds, const Vec3& max_bounds) {
    // Calculate center and size
    Vec3 center = (min_bounds + max_bounds) * 0.5f;
    Vec3 size = max_bounds - min_bounds;
    float radius = size.length() * 0.5f;
    
    // Set target to center
    m_target_goal = center;
    m_target = center;
    
    // Calculate appropriate distance based on FOV
    float fov_rad = m_settings.fov * (M_PI / 180.0f);
    float distance = radius / std::tan(fov_rad * 0.5f);
    distance *= 1.5f; // Add some padding
    
    m_target_distance = std::clamp(distance, m_min_distance, m_max_distance);
    m_distance = m_target_distance;
    
    update_position_from_orbit();
    
    LOG_INFO("Framed bounds: center=[{:.1f},{:.1f},{:.1f}], distance={:.1f}", 
             center.x, center.y, center.z, distance);
}

void OrbitCamera::update_position_from_orbit() {
    // Convert orbit angles to radians
    float yaw_rad = m_orbit_yaw * (M_PI / 180.0f);
    float pitch_rad = m_orbit_pitch * (M_PI / 180.0f);
    
    // Calculate position offset from target
    Vec3 offset;
    offset.x = std::cos(yaw_rad) * std::cos(pitch_rad);
    offset.y = std::sin(pitch_rad);
    offset.z = std::sin(yaw_rad) * std::cos(pitch_rad);
    
    offset = offset.normalized() * m_distance;
    
    // Update target position (not smoothed position)
    m_target_position = m_target + offset;
    
    // For immediate update without smoothing
    if (m_settings.movement_smoothing <= 0.001f) {
        m_position = m_target_position;
    }
}

} // namespace MiniGPU