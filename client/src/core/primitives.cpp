#include "primitives.h"

#include <cstdint>
#include <stdexcept>

namespace {
void requireEmpty(const Mesh& mesh) {
    if (mesh.state() != Mesh::State::Empty) {
        throw std::logic_error("Primitive requires an empty mesh");
    }
}

void addFace(
    Mesh& mesh,
    const float positions[4][3],
    float normalX,
    float normalY,
    float normalZ) {
    const std::uint32_t first = static_cast<std::uint32_t>(mesh.vertexCount());
    const float textureCoordinates[4][2] = {
        {0.0F, 0.0F},
        {1.0F, 0.0F},
        {1.0F, 1.0F},
        {0.0F, 1.0F}
    };

    for (int index = 0; index < 4; ++index) {
        mesh.addVertex(
            positions[index][0], positions[index][1], positions[index][2],
            normalX, normalY, normalZ,
            textureCoordinates[index][0], textureCoordinates[index][1]);
    }

    mesh.addTriangle(first, first + 1, first + 2);
    mesh.addTriangle(first, first + 2, first + 3);
}
}

namespace primitives {
void createTriangle(Mesh& mesh) {
    requireEmpty(mesh);

    mesh.addVertex(
        -0.6F, -0.5F, 0.0F,
        0.0F, 0.0F, 1.0F,
        0.0F, 0.0F);
    mesh.addVertex(
        0.6F, -0.5F, 0.0F,
        0.0F, 0.0F, 1.0F,
        1.0F, 0.0F);
    mesh.addVertex(
        0.0F, 0.6F, 0.0F,
        0.0F, 0.0F, 1.0F,
        0.5F, 1.0F);
    mesh.addTriangle(0, 1, 2);
    mesh.finish();
}

void createQuad(Mesh& mesh) {
    requireEmpty(mesh);

    const float positions[4][3] = {
        {-0.5F, -0.5F, 0.0F},
        {0.5F, -0.5F, 0.0F},
        {0.5F, 0.5F, 0.0F},
        {-0.5F, 0.5F, 0.0F}
    };
    addFace(mesh, positions, 0.0F, 0.0F, 1.0F);
    mesh.finish();
}

void createCube(Mesh& mesh) {
    requireEmpty(mesh);

    const float front[4][3] = {
        {-0.5F, -0.5F, 0.5F}, {0.5F, -0.5F, 0.5F},
        {0.5F, 0.5F, 0.5F}, {-0.5F, 0.5F, 0.5F}
    };
    const float back[4][3] = {
        {0.5F, -0.5F, -0.5F}, {-0.5F, -0.5F, -0.5F},
        {-0.5F, 0.5F, -0.5F}, {0.5F, 0.5F, -0.5F}
    };
    const float right[4][3] = {
        {0.5F, -0.5F, 0.5F}, {0.5F, -0.5F, -0.5F},
        {0.5F, 0.5F, -0.5F}, {0.5F, 0.5F, 0.5F}
    };
    const float left[4][3] = {
        {-0.5F, -0.5F, -0.5F}, {-0.5F, -0.5F, 0.5F},
        {-0.5F, 0.5F, 0.5F}, {-0.5F, 0.5F, -0.5F}
    };
    const float top[4][3] = {
        {-0.5F, 0.5F, 0.5F}, {0.5F, 0.5F, 0.5F},
        {0.5F, 0.5F, -0.5F}, {-0.5F, 0.5F, -0.5F}
    };
    const float bottom[4][3] = {
        {-0.5F, -0.5F, -0.5F}, {0.5F, -0.5F, -0.5F},
        {0.5F, -0.5F, 0.5F}, {-0.5F, -0.5F, 0.5F}
    };

    addFace(mesh, front, 0.0F, 0.0F, 1.0F);
    addFace(mesh, back, 0.0F, 0.0F, -1.0F);
    addFace(mesh, right, 1.0F, 0.0F, 0.0F);
    addFace(mesh, left, -1.0F, 0.0F, 0.0F);
    addFace(mesh, top, 0.0F, 1.0F, 0.0F);
    addFace(mesh, bottom, 0.0F, -1.0F, 0.0F);
    mesh.finish();
}
}
