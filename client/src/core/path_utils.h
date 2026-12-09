#pragma once

#include <string>

namespace path_utils {
std::string currentDirectory();
std::string absolutePath(const std::string& path);
std::string parentPath(const std::string& path);
std::string stem(const std::string& path);
std::string join(const std::string& directory, const std::string& path);

bool isAbsolute(const std::string& path) noexcept;
bool isRegularFile(const std::string& path) noexcept;

std::string readTextFile(const std::string& path);
}
