#pragma once

#include "math/Vec3.h"
#include "math/Vec2.h"
#include "math/Mat4.h"
#include "math/Ray.h"
#include <cstdint>

namespace MiniGPU {

// Camera projection modes
enum class ProjectionMode {
    Perspective,
    Orthographic
};

// Camera movement state flags
enum CameraMovementFlags {
    CAMERA_MOVEMENT_NONE     = 0,
    CAMERA_MOVEMENT_FORWARD  = 1 << 0,
    CAMERA_MOVEMENT_BACKWARD = 1 << 1,
    CAMERA_MOVEMENT_LEFT     = 1 << 2,
    CAMERA_MOVEMENT_RIGHT    = 1 << 3,
    CAMERA_MOVEMENT_UP       = 1 << 4,
    CAMERA_MOVEMENT_DOWN     = 1 << 5
};

struct CameraSettings {
    // Projection settings
    float fov = 45.0f;
    float aspect_ratio = 16.0f / 9.0f;
    float near_clip = 0.1f;
    float far_clip = 1000.0f;
    
    // Orthographic settings
    float ortho_size = 10.0f;
    
    // Movement settings
    float movement_speed = 5.0f;
    float sprint_multiplier = 3.0f;
    float slow_multiplier = 0.3f;
    float rotation_speed = 0.15f;
    
    // Smoothing/Interpolation
    float movement_smoothing = 0.1f;
    float rotation_smoothing = 0.1f;
    
    // Post-processing hints (for future)
    float depth_of_field_distance = 10.0f;
    float depth_of_field_range = 2.0f;
    bool enable_motion_blur = false;
    float motion_blur_strength = 1.0f;
    
    // TAA jitter
    bool enable_jitter = false;
    Vec2 jitter_offset{0.0f, 0.0f};
};

/**
 * @brief Base camera class providing core functionality
 * 
 * Designed with Unreal Engine-like architecture:
 * - Clean separation of concerns
 * - Smooth interpolation for all movements
 * - Support for various projection modes
 * - Extensible for cinematic cameras, VR, etc.
 */
class CameraBase {
public:
    CameraBase();
    virtual ~CameraBase() = default;
    
    // === Core Update ===
    virtual void update(float dt);
    virtual void reset();
    
    // === Transform ===
    void set_position(const Vec3& position);
    void set_rotation(float yaw, float pitch, float roll = 0.0f);
    void look_at(const Vec3& target);
    
    Vec3 get_position() const { return m_position; }
    Vec3 get_target_position() const { return m_target_position; }
    
    // Rotation in degrees
    float get_yaw() const { return m_yaw; }
    float get_pitch() const { return m_pitch; }
    float get_roll() const { return m_roll; }
    
    // Direction vectors
    Vec3 get_forward() const { return m_forward; }
    Vec3 get_right() const { return m_right; }
    Vec3 get_up() const { return m_up; }
    
    // === Projection ===
    Mat4 get_view_matrix() const;
    Mat4 get_projection_matrix() const;
    Mat4 get_view_projection_matrix() const;
    
    void set_projection_mode(ProjectionMode mode) { m_projection_mode = mode; m_changed = true; }
    ProjectionMode get_projection_mode() const { return m_projection_mode; }
    
    // === Movement ===
    void move_forward(float amount);
    void move_right(float amount);
    void move_up(float amount);
    
    void rotate(float delta_yaw, float delta_pitch, float delta_roll = 0.0f);
    
    Ray screen_to_world_ray(const Vec2& screen_pos, const Vec2& screen_size) const;
    
    CameraSettings& settings() { return m_settings; }
    const CameraSettings& settings() const { return m_settings; }
    
    bool has_changed() const { return m_changed; }
    void mark_changed() { m_changed = true; }
    void clear_changed() { m_changed = false; }
    
    Mat4 get_previous_view_matrix() const { return m_previous_view; }
    Mat4 get_previous_projection_matrix() const { return m_previous_projection; }

    
    // Camera matrices
    Mat4 getCameraToWorld() const;
    Mat4 getInverseProjection() const;
    
    // Camera parameters
    float getFOV() const { return m_fov; }
    float getNear() const { return m_near; }
    float getFar() const { return m_far; }
    
    void setFOV(float fov) { m_fov = fov; mark_changed(); }


private:
    Vec3 m_previousPosition;
    
    float m_fov = 60.0f;
    float m_near = 0.1f;
    float m_far = 1000.0f;
    
protected:
    // Update internal vectors based on rotation
    void update_vectors();
    
    // Smooth interpolation
    void apply_smoothing(float dt);
    
    // Transform state
    Vec3 m_position{0.0f, 2.0f, 5.0f};
    Vec3 m_target_position{0.0f, 2.0f, 5.0f};
    
    float m_yaw = -90.0f;
    float m_pitch = 0.0f;
    float m_roll = 0.0f;
    
    float m_target_yaw = -90.0f;
    float m_target_pitch = 0.0f;
    float m_target_roll = 0.0f;
    
    // Direction vectors
    Vec3 m_forward{0.0f, 0.0f, -1.0f};
    Vec3 m_right{1.0f, 0.0f, 0.0f};
    Vec3 m_up{0.0f, 1.0f, 0.0f};
    Vec3 m_world_up{0.0f, 1.0f, 0.0f};
    
    // Projection
    ProjectionMode m_projection_mode = ProjectionMode::Perspective;
    CameraSettings m_settings;
    
    // Previous frame data
    Mat4 m_previous_view;
    Mat4 m_previous_projection;
    
    // State tracking
    bool m_changed = true;
    uint32_t m_movement_flags = CAMERA_MOVEMENT_NONE;
};

} // namespace MiniGPU