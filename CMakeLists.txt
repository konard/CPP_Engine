cmake_minimum_required(VERSION 3.15)
project(MiniGPU VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Compiler flags
if(MSVC)
    add_compile_options(/W4 /permissive-)
    add_compile_options(/fp:fast)  # Fast floating point
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
    add_compile_options(-ffast-math)  # Fast floating point
    
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        add_compile_options(-O3 -march=native)
    endif()
endif()

# ============================================
# DEPENDENCIES
# ============================================

# OpenGL
find_package(OpenGL REQUIRED)

# GLFW
find_package(glfw3 QUIET)
if(NOT glfw3_FOUND)
    find_package(GLFW3 QUIET)
endif()

if(NOT glfw3_FOUND AND NOT GLFW3_FOUND)
    message(FATAL_ERROR "GLFW not found")
endif()

# Intel OIDN (optional but recommended)
find_package(OpenImageDenoise QUIET)

if(OpenImageDenoise_FOUND)
    set(OIDN_FOUND TRUE)
    set(OIDN_LIBRARY OpenImageDenoise)
    add_definitions(-DUSE_OIDN)
    message(STATUS "OIDN found - using Intel Open Image Denoise")
    message(STATUS "OIDN library: ${OIDN_LIBRARY}")
else()
    set(OIDN_FOUND FALSE)
    message(STATUS "OIDN not found - using fallback spatial denoiser")
    message(STATUS "Install OIDN for better quality: https://www.openimagedenoise.org/")
endif()

# ============================================
# SOURCE FILES
# ============================================

# Core
set(CORE_SOURCES
    src/core/Application.cpp
    src/core/Window.cpp
    src/core/Logger.cpp
    src/core/Time.cpp
    src/core/Input.cpp
)

# Debug
set(DEBUG_SOURCES
    src/debug/MemoryDebugger.cpp
)

# Module System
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

# Renderer Base
set(RENDERER_BASE_SOURCES
    src/renderer/Framebuffer.cpp
    src/renderer/Renderer.cpp
    src/renderer/Shader.cpp
    src/renderer/Texture.cpp
)

# Path Tracing V2
set(PATHTRACING_SOURCES
    src/renderer/pathtracing/PathTracingPipeline.cpp
    src/renderer/pathtracing/PathTracerCore.cpp
    src/renderer/pathtracing/MaterialSystem.cpp
    src/renderer/pathtracing/LightingSystem.cpp
    src/renderer/pathtracing/TileScheduler.cpp
    src/renderer/pathtracing/AdaptiveSampler.cpp
)

# Temporal Accumulation
set(ACCUMULATION_SOURCES
    src/renderer/accumulation/TemporalAccumulator.cpp
)

# Denoising
set(DENOISING_SOURCES
    src/renderer/denoising/DenoiserInterface.cpp
    src/renderer/denoising/SpatialDenoiser.cpp
    src/renderer/denoising/OIDNDenoiser.cpp
)

# Post-Processing V2
set(POSTPROCESSING_SOURCES
    src/renderer/postprocessing/PostProcessStack.cpp
    src/renderer/postprocessing/BloomPass.cpp
    src/renderer/postprocessing/TonemapPass.cpp
    src/renderer/postprocessing/DOFPass.cpp
    src/renderer/postprocessing/VignettePass.cpp
    src/renderer/postprocessing/ChromaticAberrationPass.cpp
    src/renderer/postprocessing/AutoExposurePass.cpp
)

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

# GUI
file(GLOB GUI_SOURCES "src/gui/*.cpp")

# Utils
file(GLOB UTILS_SOURCES "src/utils/*.cpp")

# Third Party
set(IMGUI_DIR "${CMAKE_SOURCE_DIR}/third_party/imgui")
set(IMGUI_SOURCES
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)

set(IMGUIZMO_DIR "${CMAKE_SOURCE_DIR}/third_party/ImGuizmo")
set(IMGUIZMO_SOURCES
    ${IMGUIZMO_DIR}/ImGuizmo.cpp
)

set(GLAD_SOURCES
    "${CMAKE_SOURCE_DIR}/third_party/glad/src/glad.c"
)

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
    ${DEBUG_SOURCES}
    ${IMGUI_SOURCES}
    ${IMGUIZMO_SOURCES}
    ${GLAD_SOURCES}
)

# ============================================
# LINKING
# ============================================

target_link_libraries(${PROJECT_NAME} OpenGL::GL)

# GLFW
if(glfw3_FOUND)
    target_link_libraries(${PROJECT_NAME} glfw)
elseif(GLFW3_FOUND)
    target_link_libraries(${PROJECT_NAME} ${GLFW3_LIBRARIES})
    target_include_directories(${PROJECT_NAME} PRIVATE ${GLFW3_INCLUDE_DIRS})
endif()

# OIDN
if(OIDN_FOUND)
    target_link_libraries(${PROJECT_NAME} ${OIDN_LIBRARY})
endif()

# Platform-specific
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

if(APPLE)
    target_link_libraries(${PROJECT_NAME}
        "-framework OpenGL"
        "-framework Cocoa"
        "-framework IOKit"
        "-framework CoreVideo"
    )
endif()

# ============================================
# POST-BUILD COMMANDS
# ============================================

# Copy shaders
if(EXISTS "${CMAKE_SOURCE_DIR}/shaders")
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/shaders"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders"
        COMMENT "Copying shaders to build directory"
    )
endif()

# Copy assets
if(EXISTS "${CMAKE_SOURCE_DIR}/assets")
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/assets"
        COMMENT "Copying assets to build directory"
    )
endif()

# ============================================
# INSTALLATION
# ============================================

install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION bin
)

install(DIRECTORY shaders/
    DESTINATION bin/shaders
    FILES_MATCHING PATTERN "*.vert" PATTERN "*.frag" PATTERN "*.glsl"
)

if(EXISTS "${CMAKE_SOURCE_DIR}/assets")
    install(DIRECTORY assets/
        DESTINATION bin/assets
    )
endif()

# ============================================
# INFORMATION
# ============================================

message(STATUS "")
message(STATUS "============================================")
message(STATUS "MiniGPU V2 - GPU Path Tracer Configuration")
message(STATUS "============================================")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ Standard: C++${CMAKE_CXX_STANDARD}")
message(STATUS "Compiler: ${CMAKE_CXX_COMPILER_ID}")
message(STATUS "")
message(STATUS "Features:")
message(STATUS "  GLFW:  ${glfw3_FOUND}")
message(STATUS "  OIDN:  ${OIDN_FOUND}")
message(STATUS "")
message(STATUS "Optimizations:")
message(STATUS "  Tile-based rendering:   ON")
message(STATUS "  Adaptive sampling:      ON")
message(STATUS "  Temporal accumulation:  ON")
message(STATUS "  FP16 buffers:          ON")
message(STATUS "")
message(STATUS "Target: 60+ FPS @ 1080p")
message(STATUS "============================================")
message(STATUS "")