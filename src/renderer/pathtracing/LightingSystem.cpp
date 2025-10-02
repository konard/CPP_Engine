#include "LightingSystem.h"
#include "renderer/Shader.h"
#include "core/Logger.h"
#include <glad/glad.h>
#include <stb_image.h>

namespace PathTracing {

LightingSystem::LightingSystem() {
    create_default_lights();
}

void LightingSystem::create_default_lights() {
    // Default key light
    Light key_light;
    key_light.type = LightType::Point;
    key_light.position = Vec3{5, 8, 5};
    key_light.color = Vec3{1, 1, 1};
    key_light.intensity = 50.0f;
    m_lights.push_back(key_light);
    
    LOG_INFO("LightingSystem initialized with {} default lights", m_lights.size());
}

int LightingSystem::add_light(const Light& light) {
    int id = static_cast<int>(m_lights.size());
    m_lights.push_back(light);
    LOG_INFO("Light {} added (type: {})", id, static_cast<int>(light.type));
    return id;
}

void LightingSystem::remove_light(int id) {
    if (id >= 0 && id < static_cast<int>(m_lights.size())) {
        m_lights.erase(m_lights.begin() + id);
    }
}

void LightingSystem::update_light(int id, const Light& light) {
    if (id >= 0 && id < static_cast<int>(m_lights.size())) {
        m_lights[id] = light;
    }
}

void LightingSystem::load_hdri(const std::string& path) {
    stbi_set_flip_vertically_on_load(true);
    
    int width, height, channels;
    float* data = stbi_loadf(path.c_str(), &width, &height, &channels, 0);
    
    if (!data) {
        LOG_ERROR("Failed to load HDRI: {}", path);
        return;
    }
    
    // Create HDR texture
    if (m_hdri_texture) {
        glDeleteTextures(1, &m_hdri_texture);
    }
    
    glGenTextures(1, &m_hdri_texture);
    glBindTexture(GL_TEXTURE_2D, m_hdri_texture);
    
    GLenum format = (channels == 3) ? GL_RGB : GL_RGBA;
    GLenum internal_format = (channels == 3) ? GL_RGB16F : GL_RGBA16F;
    
    glTexImage2D(GL_TEXTURE_2D, 0, internal_format, width, height, 0, format, GL_FLOAT, data);
    
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    
    glBindTexture(GL_TEXTURE_2D, 0);
    
    stbi_image_free(data);
    
    LOG_INFO("HDRI loaded: {} ({}x{}, {} channels)", path, width, height, channels);
}

void LightingSystem::upload_to_shader(Shader* shader) {
    if (!shader) return;
    
    // Upload lights array
    for (size_t i = 0; i < m_lights.size() && i < 32; i++) {
        const auto& light = m_lights[i];
        std::string base = "u_lights[" + std::to_string(i) + "]";
        
        shader->setInt(base + ".type", static_cast<int>(light.type));
        shader->setVec3(base + ".position", light.position);
        shader->setVec3(base + ".direction", light.direction);
        shader->setVec3(base + ".color", light.color);
        shader->setFloat(base + ".intensity", light.intensity);
        
        if (light.type == LightType::Area) {
            shader->setVec3(base + ".u_axis", light.u_axis);
            shader->setVec3(base + ".v_axis", light.v_axis);
            shader->setFloat(base + ".width", light.width);
            shader->setFloat(base + ".height", light.height);
        }
    }
    
    shader->setInt("u_numLights", static_cast<int>(m_lights.size()));
    
    // HDRI
    if (m_hdri_texture) {
        shader->setInt("u_hdriTexture", 10);  // Texture unit 10
        shader->setFloat("u_hdriIntensity", m_hdri_intensity);
        shader->setFloat("u_hdriRotation", m_hdri_rotation);
        shader->setInt("u_hasHDRI", 1);
        
        glActiveTexture(GL_TEXTURE10);
        glBindTexture(GL_TEXTURE_2D, m_hdri_texture);
    } else {
        shader->setInt("u_hasHDRI", 0);
    }
}

} // namespace PathTracing