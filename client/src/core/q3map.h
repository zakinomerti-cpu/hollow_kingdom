#pragma once

#include "camera.h"

#include <glm/glm.hpp>
#include <memory>
#include <string>

class Window;

class Q3Map {
public:
    explicit Q3Map(const std::string& assetDirectory);
    ~Q3Map();

    Q3Map(const Q3Map&) = delete;
    Q3Map& operator=(const Q3Map&) = delete;

    void draw(Camera& camera, const Window& window);

    glm::vec3 spawnPoint() const noexcept;
    float spawnYaw() const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
