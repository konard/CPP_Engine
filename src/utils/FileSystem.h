#pragma once

#include <string>

class FileSystem {
public:
    static std::string read_text_file(const std::string& filepath);
};
