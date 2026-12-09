#pragma once

#include "glm/glm.hpp"

class Camera {
public:
	Camera();

	void update(float deltaTime);

	const glm::mat4 viewMatrix() const noexcept;
	const glm::mat4 projectionMatrix(float aspect) noexcept;

	glm::vec3 position;
	float yaw = 0.0F;
	float pitch = 0.0F;
	float moveSpeed = 4.0F;
	float boostSpeed = 10.0F;
	float mouseSensitivity = 0.002F;
	float fovDegrees = 70.0F;
	float nearPlane = 0.05F;
	float farPlane = 100.0F;

private:
	void updateViewMatrix() noexcept;

	glm::mat4 view_;
	glm::mat4 projection_;
	bool mouseLooking_ = false;
	int lastMouseX_ = 0;
	int lastMouseY_ = 0;
};
