#include "renderer/Shader.h"
#include "core/Logger.h"
#include "utils/FileSystem.h"

#include <glad/glad.h>
#include <fstream>
#include <sstream>

Shader::Shader(const std::string& name)
    : m_name(name) {
}

Shader::~Shader() {
    if (m_program != 0) {
        glDeleteProgram(m_program);
        m_program = 0;
    }
}

bool Shader::loadFromFiles(const std::string& vertexPath, 
                           const std::string& fragmentPath) {
    std::string vertexSource = FileSystem::read_text_file(vertexPath);
    std::string fragmentSource = FileSystem::read_text_file(fragmentPath);
    
    if (vertexSource.empty() || fragmentSource.empty()) {
        LOG_ERROR("Failed to load shader files: {} or {}", vertexPath, fragmentPath);
        return false;
    }
    
    return loadFromSource(vertexSource, fragmentSource);
}

bool Shader::loadFromSource(const std::string& vertexSource, 
                            const std::string& fragmentSource) {
    const unsigned int vertex = compileShader(vertexSource, GL_VERTEX_SHADER);
    if (vertex == 0) {
        return false;
    }
    
    const unsigned int fragment = compileShader(fragmentSource, GL_FRAGMENT_SHADER);
    if (fragment == 0) {
        glDeleteShader(vertex);
        return false;
    }
    
    const bool success = linkProgram(vertex, fragment);
    
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    
    if (success) {
        LOG_INFO("Shader '{}' compiled successfully", m_name);
    }
    
    return success;
}

void Shader::use() const {
    if (m_program != 0) {
        glUseProgram(m_program);
    }
}

void Shader::unbind() const {
    glUseProgram(0);
}

unsigned int Shader::compileShader(const std::string& source, unsigned int type) {
    const unsigned int shader = glCreateShader(type);
    const char* src = source.c_str();
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);
    
    int success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    
    if (!success) {
        char infoLog[1024];
        glGetShaderInfoLog(shader, 1024, nullptr, infoLog);
        const char* typeStr = (type == GL_VERTEX_SHADER) ? "VERTEX" : "FRAGMENT";
        LOG_ERROR("Shader compilation failed ({}): {}", typeStr, infoLog);
        glDeleteShader(shader);
        return 0;
    }
    
    return shader;
}

bool Shader::linkProgram(unsigned int vertex, unsigned int fragment) {
    m_program = glCreateProgram();
    glAttachShader(m_program, vertex);
    glAttachShader(m_program, fragment);
    glLinkProgram(m_program);
    
    int success = 0;
    glGetProgramiv(m_program, GL_LINK_STATUS, &success);
    
    if (!success) {
        char infoLog[1024];
        glGetProgramInfoLog(m_program, 1024, nullptr, infoLog);
        LOG_ERROR("Shader linking failed: {}", infoLog);
        glDeleteProgram(m_program);
        m_program = 0;
        return false;
    }
    
    return true;
}

int Shader::getUniformLocation(const std::string& name) {
    const auto it = m_uniformCache.find(name);
    if (it != m_uniformCache.end()) {
        return it->second;
    }
    
    const int location = glGetUniformLocation(m_program, name.c_str());
    
    if (location == -1) {
        LOG_WARN("Uniform '{}' not found in shader '{}'", name, m_name);
    }
    
    m_uniformCache[name] = location;
    return location;
}

void Shader::setInt(const std::string& name, int value) {
    const int loc = getUniformLocation(name);
    if (loc != -1) {
        glUniform1i(loc, value);
    }
}

void Shader::setFloat(const std::string& name, float value) {
    const int loc = getUniformLocation(name);
    if (loc != -1) {
        glUniform1f(loc, value);
    }
}

void Shader::setVec2(const std::string& name, const Vec2& value) {
    const int loc = getUniformLocation(name);
    if (loc != -1) {
        glUniform2fv(loc, 1, value.data());
    }
}

void Shader::setVec3(const std::string& name, const Vec3& value) {
    const int loc = getUniformLocation(name);
    if (loc != -1) {
        glUniform3fv(loc, 1, value.data());
    }
}

void Shader::setMat4(const std::string& name, const Mat4& value) {
    const int loc = getUniformLocation(name);
    if (loc != -1) {
        glUniformMatrix4fv(loc, 1, GL_FALSE, value.data());
    }
}

bool Shader::isValid() const {
    return m_program != 0;
}