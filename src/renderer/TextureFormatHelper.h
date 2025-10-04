#pragma once

#include <glad/glad.h>

namespace PathTracing {

enum class TextureFormat {
    RGBA8,      // Standard LDR
    RGBA16F,    // Half precision HDR (memory efficient)
    RGBA32F,    // Full precision HDR
    RGB16F,
    RGB32F,
    RG16F,
    RG32F,
    R16F,
    R32F
};

struct TextureFormatInfo {
    GLenum internal_format;
    GLenum format;
    GLenum type;
    size_t bytes_per_pixel;
    const char* name;
};

inline TextureFormatInfo get_texture_format_info(TextureFormat format) {
    switch (format) {
        case TextureFormat::RGBA8:
            return {GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, 4, "RGBA8"};
        case TextureFormat::RGBA16F:
            return {GL_RGBA16F, GL_RGBA, GL_HALF_FLOAT, 8, "RGBA16F"};
        case TextureFormat::RGBA32F:
            return {GL_RGBA32F, GL_RGBA, GL_FLOAT, 16, "RGBA32F"};
        case TextureFormat::RGB16F:
            return {GL_RGB16F, GL_RGB, GL_HALF_FLOAT, 6, "RGB16F"};
        case TextureFormat::RGB32F:
            return {GL_RGB32F, GL_RGB, GL_FLOAT, 12, "RGB32F"};
        case TextureFormat::RG16F:
            return {GL_RG16F, GL_RG, GL_HALF_FLOAT, 4, "RG16F"};
        case TextureFormat::RG32F:
            return {GL_RG32F, GL_RG, GL_FLOAT, 8, "RG32F"};
        case TextureFormat::R16F:
            return {GL_R16F, GL_RED, GL_HALF_FLOAT, 2, "R16F"};
        case TextureFormat::R32F:
            return {GL_R32F, GL_RED, GL_FLOAT, 4, "R32F"};
        default:
            return {GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, 4, "RGBA8"};
    }
}

inline size_t calculate_texture_memory(int width, int height, TextureFormat format) {
    const auto info = get_texture_format_info(format);
    return width * height * info.bytes_per_pixel;
}

inline const char* format_to_string(TextureFormat format) {
    return get_texture_format_info(format).name;
}

} // namespace PathTracing