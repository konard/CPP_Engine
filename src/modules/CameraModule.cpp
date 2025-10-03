#include "modules/CameraModule.h"
#include "core/Input.h"
#include "core/Logger.h"
#include <GLFW/glfw3.h>

namespace MiniGPU {

CameraModule::CameraModule() 
    : Module("Camera", Priority::Normal) {
}

CameraModule::~CameraModule() = default;

bool CameraModule::initialize() {
    LOG_INFO("Initializing Camera Module");
    
    m_free_camera = std::make_unique<FreeCamera>();
    m_orbit_camera = std::make_unique<OrbitCamera>();
    
    m_current_mode = CameraMode::Free;
    
    m_initialized = true;
    LOG_INFO("Camera Module initialized");
    return true;
}

void CameraModule::shutdown() {
    LOG_INFO("Shutting down Camera Module");
    
    m_free_camera.reset();
    m_orbit_camera.reset();
    
    m_initialized = false;
}

void CameraModule::update(float dt) {
    if (!m_initialized || !m_viewport_focused) {
        return;
    }
    
    process_input(dt);
    
    CameraBase* active = get_active_camera();
    if (active) {
        active->update(dt);
    }
}

void CameraModule::set_mode(CameraMode mode) {
    if (m_current_mode == mode) return;
    
    CameraBase* old_camera = get_active_camera();
    m_current_mode = mode;
    CameraBase* new_camera = get_active_camera();
    
    if (old_camera && new_camera) {
        new_camera->set_position(old_camera->get_position());
        new_camera->set_rotation(old_camera->get_yaw(), old_camera->get_pitch(), 0.0f);
        
        if (mode == CameraMode::Orbit && m_orbit_camera) {
            Vec3 forward = old_camera->get_forward();
            Vec3 target = old_camera->get_position() + forward * 5.0f;
            m_orbit_camera->set_target(target);
            m_orbit_camera->set_distance(5.0f);
        }
        
        LOG_INFO("Switched to {} camera mode", 
                 mode == CameraMode::Free ? "Free" : "Orbit");
    }
}

CameraBase* CameraModule::get_active_camera() {
    return m_current_mode == CameraMode::Free 
        ? static_cast<CameraBase*>(m_free_camera.get())
        : static_cast<CameraBase*>(m_orbit_camera.get());
}

const CameraBase* CameraModule::get_active_camera() const {
    return m_current_mode == CameraMode::Free 
        ? static_cast<const CameraBase*>(m_free_camera.get())
        : static_cast<const CameraBase*>(m_orbit_camera.get());
}

void CameraModule::process_input(float dt) {
    handle_keyboard_input(dt);
    handle_mouse_input(dt);
}

void CameraModule::handle_keyboard_input(float dt) {
    // Mode switching
    if (Input::isKeyPressed(GLFW_KEY_TAB)) {
        CameraMode new_mode = (m_current_mode == CameraMode::Free) 
            ? CameraMode::Orbit : CameraMode::Free;
        set_mode(new_mode);
    }
    
    // Reset camera
    if (Input::isKeyPressed(GLFW_KEY_HOME)) {
        reset_active_camera();
    }
    
    // Free camera movement
    if (m_current_mode == CameraMode::Free && m_free_camera) {
        uint32_t movement = CAMERA_MOVEMENT_NONE;
        
        if (Input::isKeyHeld(GLFW_KEY_W)) movement |= CAMERA_MOVEMENT_FORWARD;
        if (Input::isKeyHeld(GLFW_KEY_S)) movement |= CAMERA_MOVEMENT_BACKWARD;
        if (Input::isKeyHeld(GLFW_KEY_A)) movement |= CAMERA_MOVEMENT_LEFT;
        if (Input::isKeyHeld(GLFW_KEY_D)) movement |= CAMERA_MOVEMENT_RIGHT;
        if (Input::isKeyHeld(GLFW_KEY_E) || Input::isKeyHeld(GLFW_KEY_SPACE)) {
            movement |= CAMERA_MOVEMENT_UP;
        }
        if (Input::isKeyHeld(GLFW_KEY_Q) || Input::isKeyHeld(GLFW_KEY_LEFT_CONTROL)) {
            movement |= CAMERA_MOVEMENT_DOWN;
        }
        
        bool sprint = Input::isKeyHeld(GLFW_KEY_LEFT_SHIFT);
        bool slow = Input::isKeyHeld(GLFW_KEY_LEFT_ALT);
        
        m_free_camera->process_keyboard(movement, dt, sprint, slow);
    }
}

void CameraModule::handle_mouse_input([[maybe_unused]] float dt) {
    Vec2 mouse_delta = Input::getMouseDelta();
    float scroll_delta = Input::getScrollDelta();
    
    bool right_button = Input::isMouseButtonPressed(GLFW_MOUSE_BUTTON_RIGHT);
    bool middle_button = Input::isMouseButtonPressed(GLFW_MOUSE_BUTTON_MIDDLE);
    bool alt_pressed = Input::isKeyHeld(GLFW_KEY_LEFT_ALT);
    
    if (m_current_mode == CameraMode::Free && m_free_camera) {
        if (right_button) {
            if (!m_mouse_captured) {
                Input::setMouseCursorEnabled(false);
                m_mouse_captured = true;
            }
            
            if (mouse_delta.x != 0.0f || mouse_delta.y != 0.0f) {
                m_free_camera->process_mouse_movement(mouse_delta.x, mouse_delta.y, true);
            }
        } else if (m_mouse_captured) {
            Input::setMouseCursorEnabled(true);
            m_mouse_captured = false;
        }
        
        if (scroll_delta != 0.0f) {
            m_free_camera->process_mouse_scroll(scroll_delta);
        }
    }
    else if (m_current_mode == CameraMode::Orbit && m_orbit_camera) {
        if (right_button || (alt_pressed && Input::isMouseButtonPressed(GLFW_MOUSE_BUTTON_LEFT))) {
            if (mouse_delta.x != 0.0f || mouse_delta.y != 0.0f) {
                m_orbit_camera->process_rotate(mouse_delta.x, mouse_delta.y);
            }
        }
        
        if (middle_button || (alt_pressed && middle_button)) {
            if (mouse_delta.x != 0.0f || mouse_delta.y != 0.0f) {
                m_orbit_camera->process_pan(mouse_delta.x, mouse_delta.y);
            }
        }
        
        if (scroll_delta != 0.0f) {
            m_orbit_camera->process_zoom(scroll_delta);
        }
    }
}

void CameraModule::focus_on_point(const Vec3& point, float distance) {
    if (m_current_mode == CameraMode::Free && m_free_camera) {
        m_free_camera->focus_on_point(point, distance);
    } else if (m_current_mode == CameraMode::Orbit && m_orbit_camera) {
        m_orbit_camera->set_target(point);
        m_orbit_camera->set_distance(distance);
    }
}

void CameraModule::focus_on_bounds(const Vec3& min_bounds, const Vec3& max_bounds) {
    if (m_current_mode == CameraMode::Free && m_free_camera) {
        m_free_camera->focus_on_bounds(min_bounds, max_bounds);
    } else if (m_current_mode == CameraMode::Orbit && m_orbit_camera) {
        m_orbit_camera->frame_bounds(min_bounds, max_bounds);
    }
}

void CameraModule::reset_active_camera() {
    CameraBase* active = get_active_camera();
    if (active) {
        active->reset();
        LOG_INFO("Active camera reset");
    }
}

void CameraModule::set_mouse_sensitivity(float sensitivity) {
    if (m_free_camera) {
        m_free_camera->settings().rotation_speed = sensitivity;
    }
    if (m_orbit_camera) {
        m_orbit_camera->settings().rotation_speed = sensitivity;
    }
}

void CameraModule::set_movement_speed(float speed) {
    if (m_free_camera) {
        m_free_camera->set_base_speed(speed);
    }
}

} // namespace MiniGPU