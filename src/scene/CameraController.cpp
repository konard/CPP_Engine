#include "scene/CameraController.h"
#include "core/Input.h"
#include "core/Logger.h"
#include <GLFW/glfw3.h>

namespace MiniGPU {

CameraController::CameraController() {
    m_free_camera = std::make_unique<FreeCamera>();
    m_orbit_camera = std::make_unique<OrbitCamera>();
    
    LOG_INFO("CameraController initialized");
}

void CameraController::update(float dt, bool viewport_focused) {
    m_viewport_focused = viewport_focused;
    
    if (viewport_focused) {
        process_input(dt);
    }
    
    // Update active camera
    get_active_camera()->update(dt);
}

void CameraController::set_mode(CameraMode mode) {
    if (m_current_mode == mode) {
        return;
    }
    
    // Transfer state when switching modes
    CameraBase* old_camera = get_active_camera();
    m_current_mode = mode;
    CameraBase* new_camera = get_active_camera();
    
    // Copy position and rotation
    new_camera->set_position(old_camera->get_position());
    new_camera->set_rotation(old_camera->get_yaw(), old_camera->get_pitch(), 0.0f);
    
    // For orbit camera, set target in front of camera
    if (mode == CameraMode::Orbit) {
        Vec3 forward = old_camera->get_forward();
        Vec3 target = old_camera->get_position() + forward * 5.0f;
        m_orbit_camera->set_target(target);
        m_orbit_camera->set_distance(5.0f);
    }
    
    LOG_INFO("Switched to {} camera mode", mode == CameraMode::Free ? "Free" : "Orbit");
}

CameraBase* CameraController::get_active_camera() {
    switch (m_current_mode) {
        case CameraMode::Free:
            return m_free_camera.get();
        case CameraMode::Orbit:
            return m_orbit_camera.get();
        default:
            return m_free_camera.get();
    }
}

const CameraBase* CameraController::get_active_camera() const {
    switch (m_current_mode) {
        case CameraMode::Free:
            return m_free_camera.get();
        case CameraMode::Orbit:
            return m_orbit_camera.get();
        default:
            return m_free_camera.get();
    }
}

void CameraController::process_input(float dt) {
    if (!m_viewport_focused) {
        return;
    }
    
    handle_keyboard_input(dt);
    handle_mouse_input(dt);
}

void CameraController::handle_keyboard_input(float dt) {
    // Mode switching
    if (Input::isKeyPressed(GLFW_KEY_TAB)) {
        CameraMode new_mode = (m_current_mode == CameraMode::Free) ? 
                              CameraMode::Orbit : CameraMode::Free;
        set_mode(new_mode);
    }
    
    // Reset camera
    if (Input::isKeyPressed(GLFW_KEY_HOME)) {
        reset_camera();
    }
    
    // Camera-specific input
    if (m_current_mode == CameraMode::Free) {
        // Build movement flags
        uint32_t movement_flags = CAMERA_MOVEMENT_NONE;
        
        if (Input::isKeyHeld(GLFW_KEY_W)) movement_flags |= CAMERA_MOVEMENT_FORWARD;
        if (Input::isKeyHeld(GLFW_KEY_S)) movement_flags |= CAMERA_MOVEMENT_BACKWARD;
        if (Input::isKeyHeld(GLFW_KEY_A)) movement_flags |= CAMERA_MOVEMENT_LEFT;
        if (Input::isKeyHeld(GLFW_KEY_D)) movement_flags |= CAMERA_MOVEMENT_RIGHT;
        if (Input::isKeyHeld(GLFW_KEY_E) || Input::isKeyHeld(GLFW_KEY_SPACE)) {
            movement_flags |= CAMERA_MOVEMENT_UP;
        }
        if (Input::isKeyHeld(GLFW_KEY_Q) || Input::isKeyHeld(GLFW_KEY_LEFT_CONTROL)) {
            movement_flags |= CAMERA_MOVEMENT_DOWN;
        }
        
        bool sprint = Input::isKeyHeld(GLFW_KEY_LEFT_SHIFT);
        bool slow = Input::isKeyHeld(GLFW_KEY_LEFT_ALT);
        
        m_free_camera->process_keyboard(movement_flags, dt, sprint, slow);
    }
}

void CameraController::handle_mouse_input(float dt) {
    Vec2 mouse_delta = Input::getMouseDelta();
    float scroll_delta = Input::getScrollDelta();
    
    bool right_button = Input::isMouseButtonPressed(GLFW_MOUSE_BUTTON_RIGHT);
    bool middle_button = Input::isMouseButtonPressed(GLFW_MOUSE_BUTTON_MIDDLE);
    bool alt_pressed = Input::isKeyHeld(GLFW_KEY_LEFT_ALT);
    
    if (m_current_mode == CameraMode::Free) {
        // Right-click to rotate
        if (right_button) {
            if (!m_mouse_captured) {
                Input::setMouseCursorEnabled(false);
                m_mouse_captured = true;
            }
            
            m_free_camera->process_mouse_movement(mouse_delta.x, mouse_delta.y, true);
        } else if (m_mouse_captured) {
            Input::setMouseCursorEnabled(true);
            m_mouse_captured = false;
        }
        
        // Scroll to adjust speed
        if (scroll_delta != 0.0f) {
            m_free_camera->process_mouse_scroll(scroll_delta);
        }
    }
    else if (m_current_mode == CameraMode::Orbit) {
        // Right-click or Alt+Left-click to rotate
        if (right_button || (alt_pressed && Input::isMouseButtonPressed(GLFW_MOUSE_BUTTON_LEFT))) {
            m_orbit_camera->process_rotate(mouse_delta.x, mouse_delta.y);
        }
        
        // Middle-click or Alt+Middle-click to pan
        if (middle_button || (alt_pressed && middle_button)) {
            m_orbit_camera->process_pan(mouse_delta.x, mouse_delta.y);
        }
        
        // Scroll to zoom
        if (scroll_delta != 0.0f) {
            m_orbit_camera->process_zoom(scroll_delta);
        }
    }
}

void CameraController::focus_on_point(const Vec3& point, float distance) {
    if (m_current_mode == CameraMode::Free) {
        m_free_camera->focus_on_point(point, distance);
    } else if (m_current_mode == CameraMode::Orbit) {
        m_orbit_camera->set_target(point);
        m_orbit_camera->set_distance(distance);
    }
}

void CameraController::focus_on_bounds(const Vec3& min_bounds, const Vec3& max_bounds) {
    if (m_current_mode == CameraMode::Free) {
        m_free_camera->focus_on_bounds(min_bounds, max_bounds);
    } else if (m_current_mode == CameraMode::Orbit) {
        m_orbit_camera->frame_bounds(min_bounds, max_bounds);
    }
}

void CameraController::reset_camera() {
    get_active_camera()->reset();
    LOG_INFO("Camera reset");
}

void CameraController::set_mouse_sensitivity(float sensitivity) {
    // Set sensitivity for all cameras
    m_free_camera->settings().rotation_speed = sensitivity;
    m_orbit_camera->settings().rotation_speed = sensitivity;
}

void CameraController::set_movement_speed(float speed) {
    m_free_camera->set_base_speed(speed);
}

} // namespace MiniGPU