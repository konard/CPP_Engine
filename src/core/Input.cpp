#include "Input.h"
#include "Window.h"
#include "Logger.h"
#include <GLFW/glfw3.h>
#include <chrono>

Vec2 Input::s_mousePos{0, 0};
Vec2 Input::s_lastMousePos{0, 0};
Vec2 Input::s_mouseDelta{0, 0};
float Input::s_scrollDelta = 0.0f;
bool Input::s_firstMouse = true;
GLFWwindow* Input::s_windowHandle = nullptr;

std::unordered_map<int, bool> Input::s_keyPressed;
std::unordered_map<int, bool> Input::s_keyHeld;
std::unordered_map<int, bool> Input::s_mouseButtonPressed;
std::unordered_map<int, bool> Input::s_mouseButtonReleased;
std::unordered_map<int, bool> Input::s_lastKeyPressed;
std::unordered_map<int, bool> Input::s_lastMouseButtonPressed;
std::unordered_map<int, std::chrono::steady_clock::time_point> Input::s_lastClickTime;
std::unordered_map<int, bool> Input::s_mouseButtonDoubleClicked;

namespace {
    void scroll_callback([[maybe_unused]] GLFWwindow* window, 
                        [[maybe_unused]] double xoffset, 
                        double yoffset) {
        Input::s_scrollDelta = static_cast<float>(yoffset);
    }

    void key_callback([[maybe_unused]] GLFWwindow* window, 
                     int key, 
                     [[maybe_unused]] int scancode, 
                     int action, 
                     [[maybe_unused]] int mods) {
        if (action == GLFW_PRESS) {
            Input::s_keyPressed[key] = true;
            Input::s_keyHeld[key] = true;
        } 
        else if (action == GLFW_RELEASE) {
            Input::s_keyHeld[key] = false;
            Input::s_keyPressed[key] = false;
        }
    }

    void mouse_button_callback([[maybe_unused]] GLFWwindow* window, 
                              int button, 
                              int action, 
                              [[maybe_unused]] int mods) {
        using namespace std::chrono;
        
        if (action == GLFW_PRESS) {
            auto now = steady_clock::now();
            if (Input::s_lastClickTime.find(button) != Input::s_lastClickTime.end()) {
                auto elapsed = duration_cast<duration<double>>(now - Input::s_lastClickTime[button]).count();
                
                if (elapsed < Input::DOUBLE_CLICK_TIME) {
                    Input::s_mouseButtonDoubleClicked[button] = true;
                }
            }
            
            Input::s_lastClickTime[button] = now;
            Input::s_mouseButtonPressed[button] = true;
        } 
        else if (action == GLFW_RELEASE) {
            Input::s_mouseButtonPressed[button] = false;
            Input::s_mouseButtonReleased[button] = true;
        }
    }

    void cursor_pos_callback([[maybe_unused]] GLFWwindow* window, double xpos, double ypos) {
        Input::s_mousePos = Vec2{static_cast<float>(xpos), static_cast<float>(ypos)};
    }
}

void Input::init(GLFWwindow* window) {
    s_windowHandle = window;
    
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetKeyCallback(window, key_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetCursorPosCallback(window, cursor_pos_callback);
    
    double x, y;
    glfwGetCursorPos(window, &x, &y);
    s_mousePos = Vec2{static_cast<float>(x), static_cast<float>(y)};
    s_lastMousePos = s_mousePos;
    
    LOG_INFO("Input system initialized");
}

void Input::update() {
    if (!s_windowHandle) {
        return;
    }
    
    if (s_firstMouse) {
        s_lastMousePos = s_mousePos;
        s_firstMouse = false;
        s_mouseDelta = Vec2{0, 0};
    } else {
        s_mouseDelta = s_mousePos - s_lastMousePos;
        s_lastMousePos = s_mousePos;
    }
    
    for (auto& [button, double_clicked] : s_mouseButtonDoubleClicked) {
        if (double_clicked) {
            double_clicked = false;
        }
    }
    
    for (auto& [key, pressed] : s_keyPressed) {
        if (pressed && s_lastKeyPressed[key]) {
            pressed = false;
        }
        s_lastKeyPressed[key] = s_keyHeld[key];
    }
    
    for (auto& [button, released] : s_mouseButtonReleased) {
        released = false;
    }
    
    for (auto& [button, pressed] : s_mouseButtonPressed) {
        s_lastMouseButtonPressed[button] = pressed;
    }
}

bool Input::isKeyPressed(int key) {
    return s_keyPressed[key];
}

bool Input::isKeyHeld(int key) {
    return s_keyHeld[key];
}

bool Input::isMouseButtonPressed(int button) {
    return s_mouseButtonPressed[button];
}

bool Input::isMouseButtonReleased(int button) {
    return s_mouseButtonReleased[button];
}

Vec2 Input::getMousePosition() {
    return s_mousePos;
}

Vec2 Input::getMouseDelta() {
    return s_mouseDelta;
}

bool Input::isMouseButtonDoubleClicked(int button) {
    return s_mouseButtonDoubleClicked[button];
}

float Input::getScrollDelta() {
    float delta = s_scrollDelta;
    s_scrollDelta = 0.0f;
    return delta;
}

void Input::setMouseCursorEnabled(bool enabled) {
    if (!s_windowHandle) return;
    glfwSetInputMode(s_windowHandle, GLFW_CURSOR, 
                     enabled ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED);
}