#include "path_utils.h"

#include <windows.h>

#include <cctype>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace {
bool isSeparator(char character) noexcept {
    return character == '\\' || character == '/';
}
}

namespace path_utils {
std::string currentDirectory() {
    const DWORD requiredSize = GetCurrentDirectoryA(0, nullptr);
    if (requiredSize == 0) {
        throw std::runtime_error("Could not determine current directory");
    }

    std::vector<char> buffer(requiredSize, '\0');
    const DWORD written = GetCurrentDirectoryA(requiredSize, buffer.data());
    if (written == 0) {
        throw std::runtime_error("Could not determine current directory");
    }

    return std::string(buffer.data(), written);
}

std::string absolutePath(const std::string& path) {
    const DWORD requiredSize = GetFullPathNameA(path.c_str(), 0, nullptr, nullptr);
    if (requiredSize == 0) {
        throw std::runtime_error("Could not resolve absolute path: " + path);
    }

    std::vector<char> buffer(requiredSize, '\0');
    const DWORD written = GetFullPathNameA(path.c_str(), requiredSize, buffer.data(), nullptr);
    if (written == 0) {
        throw std::runtime_error("Could not resolve absolute path: " + path);
    }

    return std::string(buffer.data(), written);
}

std::string parentPath(const std::string& path) {
    const std::size_t separator = path.find_last_of("\\/");
    if (separator == std::string::npos) {
        return {};
    }
    if (separator == 0) {
        return path.substr(0, 1);
    }
    if (separator == 2 && path[1] == ':') {
        return path.substr(0, 3);
    }

    return path.substr(0, separator);
}

std::string stem(const std::string& path) {
    const std::size_t separator = path.find_last_of("\\/");
    const std::size_t nameBegin = separator == std::string::npos ? 0 : separator + 1;
    const std::size_t extension = path.find_last_of('.');

    if (extension == std::string::npos || extension < nameBegin) {
        return path.substr(nameBegin);
    }

    return path.substr(nameBegin, extension - nameBegin);
}

std::string join(const std::string& directory, const std::string& path) {
    if (directory.empty()) {
        return path;
    }
    if (path.empty()) {
        return directory;
    }
    if (isSeparator(directory[directory.size() - 1])) {
        return directory + path;
    }

    return directory + "\\" + path;
}

bool isAbsolute(const std::string& path) noexcept {
    if (path.empty()) {
        return false;
    }
    if (isSeparator(path[0])) {
        return true;
    }

    return path.size() >= 3
        && std::isalpha(static_cast<unsigned char>(path[0])) != 0
        && path[1] == ':'
        && isSeparator(path[2]);
}

bool isRegularFile(const std::string& path) noexcept {
    const DWORD attributes = GetFileAttributesA(path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES
        && (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

std::string readTextFile(const std::string& path) {
    std::ifstream file(path.c_str(), std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        throw std::runtime_error("Could not open file: " + path);
    }

    const std::streampos endPosition = file.tellg();
    if (endPosition < 0) {
        throw std::runtime_error("Could not determine file size: " + path);
    }

    std::string contents(static_cast<std::size_t>(endPosition), '\0');
    file.seekg(0, std::ios::beg);
    if (!contents.empty()) {
        file.read(&contents[0], static_cast<std::streamsize>(contents.size()));
    }

    if (!file) {
        throw std::runtime_error("Could not read file: " + path);
    }

    return contents;
}
}
