#include "mesh.h"

#include "glinit.h"

#include <stdexcept>
#include <utility>

Mesh::~Mesh() {
    release();
}

Mesh::Mesh(Mesh&& other) noexcept
    : vertices_(std::move(other.vertices_)),
      indices_(std::move(other.indices_)),
      state_(other.state_),
      vao_(other.vao_),
      vertexBuffer_(other.vertexBuffer_),
      indexBuffer_(other.indexBuffer_) {
    other.state_ = State::Empty;
    other.vao_ = 0;
    other.vertexBuffer_ = 0;
    other.indexBuffer_ = 0;
}

Mesh& Mesh::operator=(Mesh&& other) noexcept {
    if (this != &other) {
        release();

        vertices_ = std::move(other.vertices_);
        indices_ = std::move(other.indices_);
        state_ = other.state_;
        vao_ = other.vao_;
        vertexBuffer_ = other.vertexBuffer_;
        indexBuffer_ = other.indexBuffer_;

        other.state_ = State::Empty;
        other.vao_ = 0;
        other.vertexBuffer_ = 0;
        other.indexBuffer_ = 0;
    }

    return *this;
}

void Mesh::addVertex(const Vertex& vertex) {
    ensureBuilding();
    vertices_.push_back(vertex);
}

void Mesh::addVertex(
    float positionX, float positionY, float positionZ,
    float normalX, float normalY, float normalZ,
    float textureU, float textureV,
    float lightmapU, float lightmapV,
    float colorR, float colorG, float colorB, float colorA) {
    addVertex(Vertex(
        positionX, positionY, positionZ,
        normalX, normalY, normalZ,
        textureU, textureV,
        lightmapU, lightmapV,
        colorR, colorG, colorB, colorA));
}

void Mesh::addIndex(std::uint32_t index) {
    ensureBuilding();
    indices_.push_back(index);
}

void Mesh::addTriangle(std::uint32_t first, std::uint32_t second, std::uint32_t third) {
    ensureBuilding();
    indices_.insert(indices_.end(), {first, second, third});
}

void Mesh::finish() {
    if (state_ == State::Ready) {
        throw std::logic_error("Mesh geometry cannot be changed after finish");
    }
    if (vertices_.empty() || indices_.empty()) {
        throw std::logic_error("Mesh requires vertices and indices");
    }
    if (indices_.size() % 3 != 0) {
        throw std::logic_error("Mesh indices must form triangles");
    }

    for (const std::uint32_t index : indices_) {
        if (index >= vertices_.size()) {
            throw std::out_of_range("Mesh index refers to a missing vertex");
        }
    }

    try {
        glGenVertexArrays(1, &vao_);
        glGenBuffers(1, &vertexBuffer_);
        glGenBuffers(1, &indexBuffer_);
        if (vao_ == 0 || vertexBuffer_ == 0 || indexBuffer_ == 0) {
            throw std::runtime_error("Could not create mesh buffers");
        }

        glBindVertexArray(vao_);

        glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer_);
        glBufferData(
            GL_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(vertices_.size() * sizeof(Vertex)),
            vertices_.data(),
            GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBuffer_);
        glBufferData(
            GL_ELEMENT_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(indices_.size() * sizeof(std::uint32_t)),
            indices_.data(),
            GL_STATIC_DRAW);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(
            0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
            reinterpret_cast<void*>(offsetof(Vertex, position)));

        glEnableVertexAttribArray(1);
        glVertexAttribPointer(
            1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
            reinterpret_cast<void*>(offsetof(Vertex, normal)));

        glEnableVertexAttribArray(2);
        glVertexAttribPointer(
            2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
            reinterpret_cast<void*>(offsetof(Vertex, textureCoordinates)));

        glEnableVertexAttribArray(3);
        glVertexAttribPointer(
            3, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
            reinterpret_cast<void*>(offsetof(Vertex, lightmapCoordinates)));

        glEnableVertexAttribArray(4);
        glVertexAttribPointer(
            4, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex),
            reinterpret_cast<void*>(offsetof(Vertex, color)));

        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    } catch (...) {
        release();
        throw;
    }

    state_ = State::Ready;
}

void Mesh::draw() const {
    if (state_ != State::Ready) {
        throw std::logic_error("Mesh is not ready for rendering");
    }

    glBindVertexArray(vao_);
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices_.size()), GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}

Mesh::State Mesh::state() const noexcept {
    return state_;
}

std::size_t Mesh::vertexCount() const noexcept {
    return vertices_.size();
}

std::size_t Mesh::indexCount() const noexcept {
    return indices_.size();
}

void Mesh::ensureBuilding() {
    if (state_ == State::Ready) {
        throw std::logic_error("Mesh geometry cannot be changed after finish");
    }

    state_ = State::Building;
}

void Mesh::release() noexcept {
    if (indexBuffer_ != 0) {
        glDeleteBuffers(1, &indexBuffer_);
        indexBuffer_ = 0;
    }
    if (vertexBuffer_ != 0) {
        glDeleteBuffers(1, &vertexBuffer_);
        vertexBuffer_ = 0;
    }
    if (vao_ != 0) {
        glDeleteVertexArrays(1, &vao_);
        vao_ = 0;
    }
}
