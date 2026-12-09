#pragma once

#include <cstddef>
#include <string>

class Texture {
public:
    enum class Filtering {
        Nearest,
        Linear
    };

    explicit Texture(
        const std::string& filePath,
        int mipLevel = 0,
        Filtering filtering = Filtering::Linear,
        bool requireSquarePowerOfTwo = true);

    Texture(
        const char* data,
        std::size_t length,
        int mipLevel = 0,
        Filtering filtering = Filtering::Linear,
        bool requireSquarePowerOfTwo = true);

    Texture(
        const unsigned char* rgba,
        int width,
        int height,
        int mipLevel = 0,
        Filtering filtering = Filtering::Linear,
        bool requireSquarePowerOfTwo = true);

    ~Texture();

    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;
    Texture(Texture&& other) noexcept;
    Texture& operator=(Texture&& other) noexcept;

    void bind(unsigned int slot = 0) const;

    unsigned int id() const noexcept;
    int width() const noexcept;
    int height() const noexcept;

private:
    void create(
        const unsigned char* pixels,
        int mipLevel,
        Filtering filtering,
        bool requireSquarePowerOfTwo);
    void release() noexcept;

    unsigned int textureId_ = 0;
    int width_ = 0;
    int height_ = 0;
};
