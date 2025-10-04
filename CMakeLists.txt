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
    add_compile_options(/W4 /permissive- /fp:fast)
    add_compile_options(/wd4251 /wd4275)  # Suppress DLL interface warnings
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Wno-unused-parameter)
    add_compile_options(-ffast-math)
    
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        add_compile_options(-O3 -march=native -mtune=native)
    endif()
endif()

# ============================================
# DEPENDENCIES
# ============================================

find_package(OpenGL REQUIRED)

# GLFW
find_package(glfw3 QUIET)
if(NOT glfw3_FOUND)
    find_package(GLFW3 QUIET)
endif()

if(NOT glfw3_FOUND AND NOT GLFW3_FOUND)
    message(FATAL_ERROR "GLFW not found")
endif()

# Intel OIDN
find_package(OpenImageDenoise QUIET)

if(OpenImageDenoise_FOUND)
    set(OIDN_FOUND TRUE)
    set(OIDN_LIBRARY OpenImageDenoise)
    add_definitions(-DUSE_OIDN)
    message(STATUS "✓ OIDN found - Intel Open Image Denoise enabled")
    message(STATUS "  Library: ${OIDN_LIBRARY}")
else()
    set(OIDN_FOUND FALSE)
    message(STATUS "✗ OIDN not found - using spatial denoiser fallback")
    message(STATUS "  Install: https://www.openimagedenoise.org/")
endif()

# ============================================
# SOURCE FILES
# ============================================

set(CORE_SOURCES
    src/core/Application.cpp
    src/core/Window.cpp
    src/core/Logger.cpp
    src/core/Time.cpp
    src/core/Input.cpp
)

set(DEBUG_SOURCES
    src/debug/MemoryDebugger.cpp
)

set(MODULE_SYSTEM_SOURCES
    src/core/modules/Module.cpp
    src/core/modules/ModuleManager.cpp
)

set(MODULE_SOURCES
    src/modules/CoreModule.cpp
    src/modules/RenderingModule.cpp
    src/modules/SceneModule.cpp
    src/modules/EditorModule.cpp
    src/modules/GUIModule.cpp
)

set(MATH_SOURCES
    src/math/Vec2.cpp
    src/math/Vec3.cpp
    src/math/Mat4.cpp
    src/math/Transform.cpp
)

set(RENDERER_SOURCES
    src/renderer/Renderer.cpp
    src/renderer/Shader.cpp
    src/renderer/ResourceManager.cpp
    src/renderer/RenderTarget.cpp
    src/renderer/GPUBufferManager.cpp
    
    # Path tracing
    src/renderer/pathtracing/PathTracingPipeline.cpp
    src/renderer/pathtracing/PathTracerCore.cpp
    src/renderer/pathtracing/MaterialSystem.cpp
    src/renderer/pathtracing/LightingSystem.cpp
    src/renderer/pathtracing/AdaptiveSampling.cpp
    
    # Accumulation
    src/renderer/accumulation/TemporalAccumulator.cpp
    
    # Denoising
    src/renderer/denoising/DenoiserInterface.cpp
    src/renderer/denoising/OIDNDenoiser.cpp
    src/renderer/denoising/SpatialDenoiser.cpp
    
    # Post-processing
    src/renderer/postprocessing/PostProcessStack.cpp
    src/renderer/postprocessing/Tonemap.cpp
    src/renderer/postprocessing/Bloom.cpp
    src/renderer/postprocessing/AutoExposure.cpp
)

set(SCENE_SOURCES
    src/scene/Scene.cpp
    src/scene/SceneObject.cpp
    src/scene/CameraBase.cpp
    src/scene/EditorCamera.cpp
    src/scene/Mesh.cpp
    src/scene/MeshPrimitives.cpp
)

set(EDITOR_SOURCES
    src/editor/Viewport.cpp
    src/editor/Grid.cpp
    src/editor/Gizmo.cpp
)

set(GUI_SOURCES
    src/gui/GUILayer.cpp
    src/gui/MainMenuBar.cpp
    src/gui/SceneHierarchyPanel.cpp
    src/gui/PropertiesPanel.cpp
    src/gui/RenderSettingsPanel.cpp
    src/gui/ViewportPanel.cpp
    src/gui/DeveloperPanel.cpp
)

set(UTILS_SOURCES
    src/utils/FileSystem.cpp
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

if(EXISTS "${CMAKE_SOURCE_DIR}/shaders")
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/shaders"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders"
        COMMENT "Copying shaders to build directory"
    )
endif()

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
# BUILD INFORMATION
# ============================================

message(STATUS "")
message(STATUS "═══════════════════════════════════════════")
message(STATUS "  MiniGPU V2 - GPU Path Tracer")
message(STATUS "═══════════════════════════════════════════")
message(STATUS "Build:     ${CMAKE_BUILD_TYPE}")
message(STATUS "C++:       ${CMAKE_CXX_STANDARD}")
message(STATUS "Compiler:  ${CMAKE_CXX_COMPILER_ID}")
message(STATUS "")
message(STATUS "Dependencies:")
message(STATUS "  OpenGL:  ✓")
message(STATUS "  GLFW:    ✓")
if(OIDN_FOUND)
    message(STATUS "  OIDN:    ✓ (Intel Open Image Denoise)")
else()
    message(STATUS "  OIDN:    ✗ (Spatial fallback)")
endif()
message(STATUS "")
message(STATUS "Features:")
message(STATUS "  • PBR path tracing (GGX + Lambertian)")
message(STATUS "  • Temporal accumulation")
message(STATUS "  • Motion vectors & reprojection")
message(STATUS "  • Adaptive sampling")
message(STATUS "  • FP16 HDR buffers (50% memory)")
message(STATUS "  • ACES tonemapping")
message(STATUS "  • Bloom & post-processing")
message(STATUS "  • Depth of field")
message(STATUS "  • Auto-exposure")
message(STATUS "  • Chromatic aberration")
if(OIDN_FOUND)
    message(STATUS "  • Intel OIDN denoising")
else()
    message(STATUS "  • Spatial denoising")
endif()
message(STATUS "")
message(STATUS "Target: 60 FPS @ 1080p")
message(STATUS "═══════════════════════════════════════════")
message(STATUS "")