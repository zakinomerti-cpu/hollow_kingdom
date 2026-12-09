#include "texture.h"

#include "glinit.h"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <limits>
#include <stdexcept>
#include <utility>

namespace {
bool isPowerOfTwo(int value) noexcept {
    return value > 0 && (value & (value - 1)) == 0;
}

std::string imageError(const std::string& source) {
    const char* const reason = stbi_failure_reason();
    return "Could not load image " + source + ": " + (reason != nullptr ? reason : "unknown error");
}
}

Texture::Texture(
    const std::string& filePath,
    int mipLevel,
    Filtering filtering,
    bool requireSquarePowerOfTwo) {
    int channels = 0;
    stbi_uc* pixels = stbi_load(filePath.c_str(), &width_, &height_, &channels, 4);
    if (pixels == nullptr) {
        throw std::runtime_error(imageError(filePath));
    }

    try {
        create(pixels, mipLevel, filtering, requireSquarePowerOfTwo);
    } catch (...) {
        stbi_image_free(pixels);
        throw;
    }

    stbi_image_free(pixels);
}

Texture::Texture(
    const char* data,
    std::size_t length,
    int mipLevel,
    Filtering filtering,
    bool requireSquarePowerOfTwo) {
    if (data == nullptr || length == 0) {
        throw std::invalid_argument("Texture memory is empty");
    }
    if (length > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
        throw std::invalid_argument("Texture memory is too large");
    }

    int channels = 0;
    stbi_uc* pixels = stbi_load_from_memory(
        reinterpret_cast<const stbi_uc*>(data),
        static_cast<int>(length),
        &width_,
        &height_,
        &channels,
        4);
    if (pixels == nullptr) {
        throw std::runtime_error(imageError("from memory"));
    }

    try {
        create(pixels, mipLevel, filtering, requireSquarePowerOfTwo);
    } catch (...) {
        stbi_image_free(pixels);
        throw;
    }

    stbi_image_free(pixels);
}

Texture::Texture(
    const unsigned char* rgba,
    int width,
    int height,
    int mipLevel,
    Filtering filtering,
    bool requireSquarePowerOfTwo)
    : width_(width), height_(height) {
    if (rgba == nullptr || width <= 0 || height <= 0) {
        throw std::invalid_argument("Texture pixels are empty or have invalid dimensions");
    }

    create(rgba, mipLevel, filtering, requireSquarePowerOfTwo);
}

Texture::~Texture() {
    release();
}

Texture::Texture(Texture&& other) noexcept
    : textureId_(other.textureId_), width_(other.width_), height_(other.height_) {
    other.textureId_ = 0;
    other.width_ = 0;
    other.height_ = 0;
}

Texture& Texture::operator=(Texture&& other) noexcept {
    if (this != &other) {
        release();

        textureId_ = other.textureId_;
        width_ = other.width_;
        height_ = other.height_;

        other.textureId_ = 0;
        other.width_ = 0;
        other.height_ = 0;
    }

    return *this;
}

void Texture::bind(unsigned int slot) const {
    glActiveTexture(GL_TEXTURE0 + slot);
    glBindTexture(GL_TEXTURE_2D, textureId_);
}

unsigned int Texture::id() const noexcept {
    return textureId_;
}

int Texture::width() const noexcept {
    return width_;
}

int Texture::height() const noexcept {
    return height_;
}

void Texture::create(
    const unsigned char* pixels,
    int mipLevel,
    Filtering filtering,
    bool requireSquarePowerOfTwo) {
    if (mipLevel < 0) {
        throw std::invalid_argument("Mipmap level cannot be negative");
    }
    if (requireSquarePowerOfTwo
        && (width_ != height_ || !isPowerOfTwo(width_) || !isPowerOfTwo(height_))) {
        throw std::invalid_argument("Texture must be square with power-of-two dimensions");
    }

    int maximumMipLevel = 0;
    for (int size = width_; size > 1; size /= 2) {
        ++maximumMipLevel;
    }
    if (mipLevel > maximumMipLevel) {
        throw std::invalid_argument("Mipmap level exceeds the texture size");
    }

    glGenTextures(1, &textureId_);
    if (textureId_ == 0) {
        throw std::runtime_error("Could not create OpenGL texture");
    }

    try {
        glBindTexture(GL_TEXTURE_2D, textureId_);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(
            GL_TEXTURE_2D,
            0,
            GL_RGBA8,
            width_,
            height_,
            0,
            GL_RGBA,
            GL_UNSIGNED_BYTE,
            pixels);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, mipLevel);

        if (mipLevel > 0) {
            glGenerateMipmap(GL_TEXTURE_2D);
        }

        const GLint magnificationFilter = filtering == Filtering::Linear ? GL_LINEAR : GL_NEAREST;
        GLint minificationFilter = magnificationFilter;
        if (mipLevel > 0) {
            minificationFilter = filtering == Filtering::Linear
                ? GL_LINEAR_MIPMAP_LINEAR
                : GL_NEAREST_MIPMAP_NEAREST;
        }

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, magnificationFilter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, minificationFilter);
        glBindTexture(GL_TEXTURE_2D, 0);
    } catch (...) {
        release();
        throw;
    }
}

void Texture::release() noexcept {
    if (textureId_ != 0) {
        glDeleteTextures(1, &textureId_);
        textureId_ = 0;
    }
}
