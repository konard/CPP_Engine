#include "scene/CameraBase.h"
#include "core/Logger.h"
#include <cmath>
#include <algorithm>
#include <cstdint>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace MiniGPU {

CameraBase::CameraBase() {
    reset();
}

void CameraBase::update(float dt) {
    Vec3 currentPos = get_position();  
    if (currentPos != m_previousPosition) {
        mark_changed();
        m_previousPosition = currentPos;
    }
}

Mat4 CameraBase::getCameraToWorld() const {
    return get_view_matrix().inverse();    // Inverse of view matrix
}

Mat4 CameraBase::getInverseProjection() const {
    return get_projection_matrix().inverse();
}

void CameraBase::reset() {
    // ✅ ФИКС: Камера должна смотреть на центр сцены
    m_position = Vec3{0.0f, 5.0f, 10.0f};  // Отодвинуть назад и вверх
    m_yaw = -90.0f;     // Смотрим на -Z (в сторону сцены)
    m_pitch = -20.0f;   // Слегка вниз
    m_roll = 0.0f;
    
    update_vectors();
    m_changed = true;
    
    LOG_INFO("Camera reset to default position");
    LOG_DEBUG("Camera pos: ({:.1f}, {:.1f}, {:.1f}), yaw: {:.1f}, pitch: {:.1f}",
              m_position.x, m_position.y, m_position.z, m_yaw, m_pitch);
}

void CameraBase::set_position(const Vec3& position) {
    m_target_position = position;
    
    // Instant update if no smoothing
    if (m_settings.movement_smoothing <= 0.001f) {
        m_position = position;
    }
    
    m_changed = true;
}

void CameraBase::set_rotation(float yaw, float pitch, float roll) {
    m_target_yaw = yaw;
    m_target_pitch = std::clamp(pitch, -89.0f, 89.0f);
    m_target_roll = roll;
    
    // Instant update if no smoothing
    if (m_settings.rotation_smoothing <= 0.001f) {
        m_yaw = m_target_yaw;
        m_pitch = m_target_pitch;
        m_roll = m_target_roll;
        update_vectors();
    }
    
    m_changed = true;
}

void CameraBase::look_at(const Vec3& target) {
    Vec3 direction = (target - m_position).normalized();
    
    // Calculate yaw and pitch from direction
    m_target_yaw = std::atan2(direction.z, direction.x) * (180.0f / M_PI);
    m_target_pitch = std::asin(direction.y) * (180.0f / M_PI);
    m_target_roll = 0.0f;
    
    // Instant update if no smoothing
    if (m_settings.rotation_smoothing <= 0.001f) {
        m_yaw = m_target_yaw;
        m_pitch = m_target_pitch;
        m_roll = m_target_roll;
        update_vectors();
    }
    
    m_changed = true;
}

void CameraBase::move_forward(float amount) {
    Vec3 movement = m_forward * amount;
    m_target_position += movement;
    m_changed = true;
}

void CameraBase::move_right(float amount) {
    Vec3 movement = m_right * amount;
    m_target_position += movement;
    m_changed = true;
}

void CameraBase::move_up(float amount) {
    Vec3 movement = m_world_up * amount;
    m_target_position += movement;
    m_changed = true;
}

void CameraBase::rotate(float delta_yaw, float delta_pitch, float delta_roll) {
    m_target_yaw += delta_yaw;
    m_target_pitch += delta_pitch;
    m_target_roll += delta_roll;
    
    // Clamp pitch to prevent gimbal lock
    m_target_pitch = std::clamp(m_target_pitch, -89.0f, 89.0f);
    
    // Normalize yaw to [-180, 180]
    while (m_target_yaw > 180.0f) m_target_yaw -= 360.0f;
    while (m_target_yaw < -180.0f) m_target_yaw += 360.0f;
    
    m_changed = true;
}

void CameraBase::update_vectors() {
    // Convert to radians
    float yaw_rad = m_yaw * (M_PI / 180.0f);
    float pitch_rad = m_pitch * (M_PI / 180.0f);
    float roll_rad = m_roll * (M_PI / 180.0f);
    
    // Calculate forward direction
    Vec3 forward;
    forward.x = std::cos(yaw_rad) * std::cos(pitch_rad);
    forward.y = std::sin(pitch_rad);
    forward.z = std::sin(yaw_rad) * std::cos(pitch_rad);
    m_forward = forward.normalized();
    
    // Calculate right and up vectors
    m_right = cross(m_forward, m_world_up).normalized();
    m_up = cross(m_right, m_forward).normalized();
    
    // Apply roll (optional, for advanced cameras)
    if (std::abs(m_roll) > 0.001f) {
        float cos_roll = std::cos(roll_rad);
        float sin_roll = std::sin(roll_rad);
        
        Vec3 rolled_right = m_right * cos_roll + m_up * sin_roll;
        Vec3 rolled_up = m_up * cos_roll - m_right * sin_roll;
        
        m_right = rolled_right;
        m_up = rolled_up;
    }
}

void CameraBase::apply_smoothing(float dt) {
    // Position smoothing (exponential decay)
    if (m_settings.movement_smoothing > 0.001f) {
        float movement_factor = 1.0f - std::exp(-dt / m_settings.movement_smoothing);
        m_position = lerp(m_position, m_target_position, movement_factor);
        
        // Snap to target if very close
        if ((m_position - m_target_position).lengthSq() < 0.0001f) {
            m_position = m_target_position;
        }
    } else {
        m_position = m_target_position;
    }
    
    // Rotation smoothing
    if (m_settings.rotation_smoothing > 0.001f) {
        float rotation_factor = 1.0f - std::exp(-dt / m_settings.rotation_smoothing);
        
        // Interpolate yaw (handle wrapping)
        float yaw_diff = m_target_yaw - m_yaw;
        if (yaw_diff > 180.0f) yaw_diff -= 360.0f;
        if (yaw_diff < -180.0f) yaw_diff += 360.0f;
        m_yaw += yaw_diff * rotation_factor;
        
        // Interpolate pitch and roll
        m_pitch = std::lerp(m_pitch, m_target_pitch, rotation_factor);
        m_roll = std::lerp(m_roll, m_target_roll, rotation_factor);
        
        // Snap to target if very close
        if (std::abs(m_target_yaw - m_yaw) < 0.01f && 
            std::abs(m_target_pitch - m_pitch) < 0.01f &&
            std::abs(m_target_roll - m_roll) < 0.01f) {
            m_yaw = m_target_yaw;
            m_pitch = m_target_pitch;
            m_roll = m_target_roll;
        }
    } else {
        m_yaw = m_target_yaw;
        m_pitch = m_target_pitch;
        m_roll = m_target_roll;
    }
}

Mat4 CameraBase::get_view_matrix() const {
    return Mat4::lookAt(m_position, m_position + m_forward, m_up);
}

Mat4 CameraBase::get_projection_matrix() const {
    if (m_projection_mode == ProjectionMode::Perspective) {
        float fov_rad = m_settings.fov * (M_PI / 180.0f);
        return Mat4::perspective(fov_rad, m_settings.aspect_ratio, 
                                 m_settings.near_clip, m_settings.far_clip);
    } else {
        // Orthographic projection (TODO: implement if needed)
        float half_width = m_settings.ortho_size * m_settings.aspect_ratio * 0.5f;
        float half_height = m_settings.ortho_size * 0.5f;
        
        // Simple orthographic for now
        Mat4 ortho;
        ortho.m[0] = 1.0f / half_width;
        ortho.m[5] = 1.0f / half_height;
        ortho.m[10] = -2.0f / (m_settings.far_clip - m_settings.near_clip);
        ortho.m[14] = -(m_settings.far_clip + m_settings.near_clip) / 
                      (m_settings.far_clip - m_settings.near_clip);
        ortho.m[15] = 1.0f;
        return ortho;
    }
}

Mat4 CameraBase::get_view_projection_matrix() const {
    return get_projection_matrix() * get_view_matrix();
}

Ray CameraBase::screen_to_world_ray(const Vec2& screen_pos, const Vec2& screen_size) const {
    // Convert screen coordinates to NDC [-1, 1]
    float x = (2.0f * screen_pos.x) / screen_size.x - 1.0f;
    float y = 1.0f - (2.0f * screen_pos.y) / screen_size.y;
    
    if (m_projection_mode == ProjectionMode::Perspective) {
        // Perspective ray
        float tan_half_fov = std::tan(m_settings.fov * 0.5f * (M_PI / 180.0f));
        
        Vec3 ray_dir;
        ray_dir.x = x * m_settings.aspect_ratio * tan_half_fov;
        ray_dir.y = y * tan_half_fov;
        ray_dir.z = -1.0f;
        
        // Transform to world space
        Vec3 world_dir = (ray_dir.x * m_right + ray_dir.y * m_up - ray_dir.z * m_forward).normalized();
        
        return Ray(m_position, world_dir);
    } else {
        // Orthographic ray
        float half_width = m_settings.ortho_size * m_settings.aspect_ratio * 0.5f;
        float half_height = m_settings.ortho_size * 0.5f;
        
        Vec3 origin = m_position + m_right * (x * half_width) + m_up * (y * half_height);
        
        return Ray(origin, m_forward);
    }
}

} // namespace MiniGPU