#include "utils/FileSystem.h"
#include "core/Logger.h"

#include <fstream>
#include <sstream>

std::string FileSystem::read_text_file(const std::string& filepath) {
    std::ifstream file(filepath);

    if (!file.is_open()) {
        LOG_ERROR("Failed to open file: {}", filepath);
        return "";
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    file.close();

    return buffer.str();
}
