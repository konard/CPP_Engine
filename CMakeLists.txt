cmake_minimum_required(VERSION 3.15)
project(MiniGPU VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Compiler flags
if(MSVC)
    add_compile_options(/W4 /permissive- /fp:fast /wd4251 /wd4275)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Wno-unused-parameter -ffast-math)
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        add_compile_options(-O3 -march=native -mtune=native)
    endif()
endif()

# ============================================
# DEPENDENCIES
# ============================================

find_package(OpenGL REQUIRED)
find_package(glfw3 QUIET)
if(NOT glfw3_FOUND)
    find_package(GLFW3 QUIET)
endif()
if(NOT glfw3_FOUND AND NOT GLFW3_FOUND)
    message(FATAL_ERROR "GLFW not found")
endif()

find_package(OpenImageDenoise QUIET)
if(OpenImageDenoise_FOUND)
    set(OIDN_FOUND TRUE)
    set(OIDN_LIBRARY OpenImageDenoise)
    add_definitions(-DUSE_OIDN)
    message(STATUS "✓ OIDN enabled")
else()
    set(OIDN_FOUND FALSE)
    message(STATUS "✗ OIDN not found - using spatial fallback")
endif()

# ============================================
# SOURCE FILES - Only .cpp files that exist!
# ============================================

file(GLOB_RECURSE PROJECT_SOURCES
    "src/core/*.cpp"
    "src/modules/*.cpp"
    "src/renderer/*.cpp"
    "src/scene/*.cpp"
    "src/editor/*.cpp"
    "src/gui/*.cpp"
    "src/utils/*.cpp"
    "src/debug/*.cpp"
    "src/main.cpp"
)

# ImGui
set(IMGUI_DIR "${CMAKE_SOURCE_DIR}/third_party/imgui")
set(IMGUI_SOURCES
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_demo.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)

# ImGuizmo
set(IMGUIZMO_DIR "${CMAKE_SOURCE_DIR}/third_party/ImGuizmo")
file(GLOB IMGUIZMO_SOURCES "${IMGUIZMO_DIR}/*.cpp")

# GLAD
set(GLAD_SOURCES "${CMAKE_SOURCE_DIR}/third_party/glad/src/glad.c")

# ============================================
# INCLUDE DIRECTORIES
# ============================================

include_directories(
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/third_party/glad/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/imgui/backends
    ${CMAKE_SOURCE_DIR}/third_party/ImGuizmo
    ${CMAKE_SOURCE_DIR}/third_party/stb
)

# ============================================
# EXECUTABLE
# ============================================

add_executable(${PROJECT_NAME}
    ${PROJECT_SOURCES}
    ${IMGUI_SOURCES}
    ${IMGUIZMO_SOURCES}
    ${GLAD_SOURCES}
)

# ============================================
# LINKING
# ============================================

target_link_libraries(${PROJECT_NAME} OpenGL::GL)

if(glfw3_FOUND)
    target_link_libraries(${PROJECT_NAME} glfw)
elseif(GLFW3_FOUND)
    target_link_libraries(${PROJECT_NAME} ${GLFW3_LIBRARIES})
    target_include_directories(${PROJECT_NAME} PRIVATE ${GLFW3_INCLUDE_DIRS})
endif()

if(OIDN_FOUND)
    target_link_libraries(${PROJECT_NAME} ${OIDN_LIBRARY})
endif()

# Platform-specific
if(WIN32)
    target_link_libraries(${PROJECT_NAME} opengl32 gdi32 user32 kernel32 shell32)
endif()

if(UNIX AND NOT APPLE)
    target_link_libraries(${PROJECT_NAME} GL X11 pthread Xrandr Xi dl)
endif()

if(APPLE)
    target_link_libraries(${PROJECT_NAME}
        "-framework OpenGL" "-framework Cocoa"
        "-framework IOKit" "-framework CoreVideo"
    )
endif()

# ============================================
# POST-BUILD
# ============================================

if(EXISTS "${CMAKE_SOURCE_DIR}/shaders")
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/shaders"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders"
    )
endif()

if(EXISTS "${CMAKE_SOURCE_DIR}/assets")
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/assets"
    )
endif()

message(STATUS "")
message(STATUS "═══════════════════════════════════════════")
message(STATUS "  MiniGPU V2 - GPU Path Tracer")
message(STATUS "═══════════════════════════════════════════")
message(STATUS "Build: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++:   ${CMAKE_CXX_STANDARD}")
message(STATUS "")
message(STATUS "Features:")
message(STATUS "  • PBR path tracing")
message(STATUS "  • Temporal accumulation")
message(STATUS "  • Adaptive sampling")
message(STATUS "  • FP16 HDR buffers")
if(OIDN_FOUND)
    message(STATUS "  • Intel OIDN denoising")
else()
    message(STATUS "  • Spatial denoising")
endif()
message(STATUS "")
message(STATUS "Target: 60 FPS @ 1080p")
message(STATUS "═══════════════════════════════════════════")
message(STATUS "")