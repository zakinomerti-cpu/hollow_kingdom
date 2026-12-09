#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

struct Vertex {
    Vertex()
        : position{0.0F, 0.0F, 0.0F},
          normal{0.0F, 0.0F, 0.0F},
          textureCoordinates{0.0F, 0.0F},
          lightmapCoordinates{0.0F, 0.0F},
          color{1.0F, 1.0F, 1.0F, 1.0F} {
    }

    Vertex(
        float positionX, float positionY, float positionZ,
        float normalX, float normalY, float normalZ,
        float textureU, float textureV,
        float lightmapU = 0.0F, float lightmapV = 0.0F,
        float colorR = 1.0F, float colorG = 1.0F,
        float colorB = 1.0F, float colorA = 1.0F)
        : position{positionX, positionY, positionZ},
          normal{normalX, normalY, normalZ},
          textureCoordinates{textureU, textureV},
          lightmapCoordinates{lightmapU, lightmapV},
          color{colorR, colorG, colorB, colorA} {
    }

    float position[3];
    float normal[3];
    float textureCoordinates[2];
    float lightmapCoordinates[2];
    float color[4];
};

class Mesh {
public:
    enum class State : std::uint8_t {
        Empty,
        Building,
        Ready
    };

    Mesh() = default;
    ~Mesh();

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&& other) noexcept;

    void addVertex(const Vertex& vertex);
    void addVertex(
        float positionX, float positionY, float positionZ,
        float normalX, float normalY, float normalZ,
        float textureU, float textureV,
        float lightmapU = 0.0F, float lightmapV = 0.0F,
        float colorR = 1.0F, float colorG = 1.0F,
        float colorB = 1.0F, float colorA = 1.0F);
    void addIndex(std::uint32_t index);
    void addTriangle(std::uint32_t first, std::uint32_t second, std::uint32_t third);

    void finish();
    void draw() const;

    State state() const noexcept;
    std::size_t vertexCount() const noexcept;
    std::size_t indexCount() const noexcept;

private:
    void ensureBuilding();
    void release() noexcept;

    std::vector<Vertex> vertices_;
    std::vector<std::uint32_t> indices_;
    State state_ = State::Empty;

    unsigned int vao_ = 0;
    unsigned int vertexBuffer_ = 0;
    unsigned int indexBuffer_ = 0;
};
