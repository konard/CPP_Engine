cmake_minimum_required(VERSION 3.20)
project(MiniGPU)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenGL REQUIRED)
find_package(PkgConfig)

find_package(glfw3)
if(NOT glfw3_FOUND)
    if(PkgConfig_FOUND)
        pkg_check_modules(GLFW3 glfw3)
    endif()
endif()

include_directories(src)

if(EXISTS "${CMAKE_SOURCE_DIR}/third_party/glad/include")
    include_directories(third_party/glad/include)
endif()

if(EXISTS "${CMAKE_SOURCE_DIR}/third_party/imgui")
    include_directories(third_party/imgui)
    include_directories(third_party/imgui/backends)
endif()

if(EXISTS "${CMAKE_SOURCE_DIR}/third_party/ImGuizmo")
    include_directories(third_party/ImGuizmo)
endif()

if(EXISTS "${CMAKE_SOURCE_DIR}/third_party/stb")
    include_directories(third_party/stb)
endif()

# GLAD
set(GLAD_SOURCES "")
if(EXISTS "${CMAKE_SOURCE_DIR}/third_party/glad/src/glad.c")
    set(GLAD_SOURCES third_party/glad/src/glad.c)
elseif(EXISTS "${CMAKE_SOURCE_DIR}/third_party/glad/glad.c")
    set(GLAD_SOURCES third_party/glad/glad.c)
endif()

# ImGui
set(IMGUI_SOURCES "")
if(EXISTS "${CMAKE_SOURCE_DIR}/third_party/imgui/imgui.cpp")
    set(IMGUI_SOURCES
        third_party/imgui/imgui.cpp
        third_party/imgui/imgui_demo.cpp
        third_party/imgui/imgui_draw.cpp
        third_party/imgui/imgui_tables.cpp
        third_party/imgui/imgui_widgets.cpp
    )
    
    if(EXISTS "${CMAKE_SOURCE_DIR}/third_party/imgui/backends/imgui_impl_glfw.cpp")
        list(APPEND IMGUI_SOURCES third_party/imgui/backends/imgui_impl_glfw.cpp)
    endif()
    
    if(EXISTS "${CMAKE_SOURCE_DIR}/third_party/imgui/backends/imgui_impl_opengl3.cpp")
        list(APPEND IMGUI_SOURCES third_party/imgui/backends/imgui_impl_opengl3.cpp)
    endif()
endif()

# ImGuizmo
set(IMGUIZMO_SOURCES "")
if(EXISTS "${CMAKE_SOURCE_DIR}/third_party/ImGuizmo/ImGuizmo.cpp")
    set(IMGUIZMO_SOURCES third_party/ImGuizmo/ImGuizmo.cpp)
endif()

# Core
set(CORE_SOURCES
    src/core/Application.cpp
    src/core/Window.cpp
    src/core/Logger.cpp
    src/core/Time.cpp
    src/core/Input.cpp
)

# Module system
set(MODULE_SYSTEM_SOURCES
    src/core/modules/Module.cpp
    src/core/modules/ModuleManager.cpp
)

# Modules
set(MODULE_SOURCES
    src/modules/CoreModule.cpp
    src/modules/RenderingModule.cpp
    src/modules/SceneModule.cpp
    src/modules/CameraModule.cpp
    src/modules/EditorModule.cpp
)

# Math
file(GLOB MATH_SOURCES "src/math/*.cpp")

# Renderer - base files
set(RENDERER_BASE_SOURCES
    src/renderer/Framebuffer.cpp
    src/renderer/Renderer.cpp
    src/renderer/Shader.cpp
    src/renderer/Texture.cpp
)

# Renderer - pathtracing
file(GLOB PATHTRACING_SOURCES "src/renderer/pathtracing/*.cpp")

# Renderer - accumulation
file(GLOB ACCUMULATION_SOURCES "src/renderer/accumulation/*.cpp")

# Renderer - denoising
file(GLOB DENOISING_SOURCES "src/renderer/denoising/*.cpp")

# Renderer - postprocessing
file(GLOB POSTPROCESSING_SOURCES "src/renderer/postprocessing/*.cpp")

# Combine all renderer sources
set(RENDERER_SOURCES
    ${RENDERER_BASE_SOURCES}
    ${PATHTRACING_SOURCES}
    ${ACCUMULATION_SOURCES}
    ${DENOISING_SOURCES}
    ${POSTPROCESSING_SOURCES}
)

# Scene
file(GLOB SCENE_SOURCES "src/scene/*.cpp")

# Editor
file(GLOB EDITOR_SOURCES "src/editor/*.cpp")
file(GLOB GUI_SOURCES "src/gui/*.cpp")

# Utils
file(GLOB UTILS_SOURCES "src/utils/*.cpp")

add_executable(${PROJECT_NAME}
    src/main.cpp
    ${CORE_SOURCES}
    ${MODULE_SYSTEM_SOURCES}
    ${MODULE_SOURCES}
    ${MATH_SOURCES}
    ${RENDERER_SOURCES}
    ${SCENE_SOURCES}
    ${EDITOR_SOURCES}
    ${GUI_SOURCES}
    ${UTILS_SOURCES}
    ${IMGUI_SOURCES}
    ${IMGUIZMO_SOURCES}
    ${GLAD_SOURCES}
)

target_link_libraries(${PROJECT_NAME} OpenGL::GL)

if(glfw3_FOUND)
    target_link_libraries(${PROJECT_NAME} glfw)
elseif(GLFW3_FOUND)
    target_link_libraries(${PROJECT_NAME} ${GLFW3_LIBRARIES})
    target_include_directories(${PROJECT_NAME} PRIVATE ${GLFW3_INCLUDE_DIRS})
endif()

if(WIN32)
    target_link_libraries(${PROJECT_NAME} 
        opengl32 gdi32 user32 kernel32 shell32
    )
endif()

if(UNIX AND NOT APPLE)
    target_link_libraries(${PROJECT_NAME}
        GL X11 pthread Xrandr Xi dl
    )
endif()

if(EXISTS "${CMAKE_SOURCE_DIR}/shaders")
    file(COPY ${CMAKE_SOURCE_DIR}/shaders DESTINATION ${CMAKE_BINARY_DIR})
endif()

message(STATUS "=== MiniGPU Modular Build ===")
message(STATUS "Module system: ENABLED")
message(STATUS "PathTracing pipeline: ENABLED")
message(STATUS "Renderer sources found: ${RENDERER_SOURCES}")
message(STATUS "Core modules: ${MODULE_SOURCES}")