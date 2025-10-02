cmake_minimum_required(VERSION 3.15)
project(MiniGPU)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# OpenGL
find_package(OpenGL REQUIRED)

# GLFW
find_package(PkgConfig)
if(PkgConfig_FOUND)
    pkg_check_modules(GLFW3 glfw3)
endif()

if(NOT GLFW3_FOUND)
    find_package(glfw3 QUIET)
endif()

if(NOT glfw3_FOUND AND NOT GLFW3_FOUND)
    message(FATAL_ERROR "GLFW not found. Please install GLFW3")
endif()

# GLAD
set(GLAD_SOURCES third_party/glad/src/glad.c)

# ImGui
set(IMGUI_SOURCES "")
if(EXISTS "${CMAKE_SOURCE_DIR}/third_party/imgui/imgui.cpp")
    set(IMGUI_SOURCES
        third_party/imgui/imgui.cpp
        third_party/imgui/imgui_draw.cpp
        third_party/imgui/imgui_tables.cpp
        third_party/imgui/imgui_widgets.cpp
        third_party/imgui/imgui_demo.cpp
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

# ========================================
# Intel OIDN (Open Image Denoise)
# ========================================
set(OIDN_ROOT "${CMAKE_SOURCE_DIR}/third_party/oidn" CACHE PATH "Path to OIDN installation")
set(OIDN_FOUND FALSE)

if(EXISTS "${OIDN_ROOT}/include/OpenImageDenoise/oidn.h" OR 
   EXISTS "${OIDN_ROOT}/include/OpenImageDenoise/oidn.hpp")
    set(OIDN_FOUND TRUE)
    message(STATUS "✓ OIDN found at: ${OIDN_ROOT}")
    
    # OIDN include directory
    include_directories(${OIDN_ROOT}/include)
    
    # OIDN library
    if(WIN32)
        set(OIDN_LIBRARY "${OIDN_ROOT}/lib/OpenImageDenoise.lib")
        set(OIDN_BIN_DIR "${OIDN_ROOT}/bin")
    elseif(UNIX AND NOT APPLE)
        set(OIDN_LIBRARY "${OIDN_ROOT}/lib/libOpenImageDenoise.so")
        set(OIDN_BIN_DIR "${OIDN_ROOT}/lib")
    elseif(APPLE)
        set(OIDN_LIBRARY "${OIDN_ROOT}/lib/libOpenImageDenoise.dylib")
        set(OIDN_BIN_DIR "${OIDN_ROOT}/lib")
    endif()
    
    if(EXISTS "${OIDN_LIBRARY}")
        add_definitions(-DUSE_OIDN)
        message(STATUS "✓ OIDN library: ${OIDN_LIBRARY}")
    else()
        set(OIDN_FOUND FALSE)
        message(WARNING "✗ OIDN library file not found: ${OIDN_LIBRARY}")
    endif()
else()
    message(WARNING "✗ OIDN not found at ${OIDN_ROOT}")
    message(STATUS "  Path tracing denoising will use fallback implementation")
endif()

# ========================================
# Source Files
# ========================================
set(CORE_SOURCES
    src/core/Application.cpp
    src/core/Window.cpp
    src/core/Logger.cpp
    src/core/Time.cpp
    src/core/Input.cpp
)

set(MODULE_SYSTEM_SOURCES
    src/core/modules/Module.cpp
    src/core/modules/ModuleManager.cpp
)

set(MODULE_SOURCES
    src/modules/CoreModule.cpp
    src/modules/RenderingModule.cpp
    src/modules/SceneModule.cpp
    src/modules/CameraModule.cpp
    src/modules/EditorModule.cpp
)

file(GLOB MATH_SOURCES "src/math/*.cpp")

set(RENDERER_BASE_SOURCES
    src/renderer/Framebuffer.cpp
    src/renderer/Renderer.cpp
    src/renderer/Shader.cpp
    src/renderer/Texture.cpp
)

file(GLOB PATHTRACING_SOURCES "src/renderer/pathtracing/*.cpp")
file(GLOB ACCUMULATION_SOURCES "src/renderer/accumulation/*.cpp")
file(GLOB DENOISING_SOURCES "src/renderer/denoising/*.cpp")
file(GLOB POSTPROCESSING_SOURCES "src/renderer/postprocessing/*.cpp")

set(RENDERER_SOURCES
    ${RENDERER_BASE_SOURCES}
    ${PATHTRACING_SOURCES}
    ${ACCUMULATION_SOURCES}
    ${DENOISING_SOURCES}
    ${POSTPROCESSING_SOURCES}
)

file(GLOB SCENE_SOURCES "src/scene/*.cpp")
file(GLOB EDITOR_SOURCES "src/editor/*.cpp")
file(GLOB GUI_SOURCES "src/gui/*.cpp")
file(GLOB UTILS_SOURCES "src/utils/*.cpp")

# ========================================
# Include Directories
# ========================================
include_directories(
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/third_party/glad/include
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/imgui/backends
    ${CMAKE_SOURCE_DIR}/third_party/ImGuizmo
    ${CMAKE_SOURCE_DIR}/third_party/stb
)

# ========================================
# Executable
# ========================================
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

# ========================================
# Link Libraries
# ========================================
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

# Platform-specific libraries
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

# ========================================
# Post-Build: Copy Resources
# ========================================

# Copy shaders
if(EXISTS "${CMAKE_SOURCE_DIR}/shaders")
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/shaders"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders"
        COMMENT "Copying shaders to build directory..."
    )
endif()

# Copy OIDN DLLs (Windows only)
if(WIN32 AND OIDN_FOUND)
    message(STATUS "Setting up OIDN DLL copy commands...")
    
    # Список всех необходимых DLL для OIDN
    set(OIDN_DLLS
        "OpenImageDenoise.dll"
        "OpenImageDenoise_core.dll"
        "OpenImageDenoise_device_cpu.dll"
        "tbb12.dll"
        "tbbmalloc.dll"
    )
    
    # Копируем каждую DLL, если она существует
    foreach(DLL_NAME ${OIDN_DLLS})
        set(DLL_PATH "${OIDN_BIN_DIR}/${DLL_NAME}")
        if(EXISTS "${DLL_PATH}")
            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${DLL_PATH}"
                "$<TARGET_FILE_DIR:${PROJECT_NAME}>/${DLL_NAME}"
                COMMENT "Copying ${DLL_NAME}..."
            )
            message(STATUS "  ✓ Will copy: ${DLL_NAME}")
        else()
            message(STATUS "  ⚠ Optional DLL not found: ${DLL_NAME}")
        endif()
    endforeach()
    
    # Дополнительно: копируем ВСЕ DLL из bin директории OIDN
    # (на случай, если есть другие зависимости)
    file(GLOB OIDN_ALL_DLLS "${OIDN_BIN_DIR}/*.dll")
    foreach(DLL_FILE ${OIDN_ALL_DLLS})
        get_filename_component(DLL_NAME "${DLL_FILE}" NAME)
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${DLL_FILE}"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/${DLL_NAME}"
            COMMENT "Copying OIDN dependency: ${DLL_NAME}..."
        )
    endforeach()
    
    message(STATUS "✓ OIDN DLL copy commands configured")
endif()

# ========================================
# Build Configuration Summary
# ========================================
message(STATUS "")
message(STATUS "═══════════════════════════════════════")
message(STATUS "    MiniGPU Build Configuration")
message(STATUS "═══════════════════════════════════════")
message(STATUS "Build Type:          ${CMAKE_BUILD_TYPE}")
message(STATUS "Compiler:            ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS "C++ Standard:        C++${CMAKE_CXX_STANDARD}")
message(STATUS "")
message(STATUS "--- Dependencies ---")
message(STATUS "OpenGL:              ✓ Required")
message(STATUS "GLFW:                ${glfw3_FOUND} / ${GLFW3_FOUND}")
if(OIDN_FOUND)
    message(STATUS "OIDN (Denoising):    ✓ ENABLED")
else()
    message(STATUS "OIDN (Denoising):    ✗ DISABLED (using fallback)")
endif()
message(STATUS "")
message(STATUS "--- Features ---")
message(STATUS "Path Tracing:        ✓ ENABLED")
message(STATUS "Temporal AA:         ✓ ENABLED")
message(STATUS "Post Processing:     ✓ ENABLED")
message(STATUS "Module System:       ✓ ENABLED")
message(STATUS "Editor/GUI:          ✓ ENABLED")
message(STATUS "═══════════════════════════════════════")
message(STATUS "")