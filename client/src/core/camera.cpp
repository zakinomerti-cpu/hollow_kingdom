#include "camera.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstring>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/trigonometric.hpp>

namespace {
struct CameraBasis {
	glm::vec3 forward;
	glm::vec3 right;
	glm::vec3 up;
};

glm::vec3 normalize(const glm::vec3& value) noexcept {
	const float length = std::sqrt(glm::dot(value, value));
	return length > 0.0F
		? glm::vec3(value.x / length, value.y / length, value.z / length)
		: glm::vec3();
}

CameraBasis cameraBasis(float yaw, float pitch) noexcept {
	const float cosPitch = std::cos(pitch);
	CameraBasis basis;
	basis.forward = normalize(glm::vec3(
		cosPitch * std::sin(yaw),
		std::sin(pitch),
		-cosPitch * std::cos(yaw)));
	basis.right = normalize(glm::cross(basis.forward, glm::vec3(0.0F, 1.0F, 0.0F)));
	basis.up = normalize(glm::cross(basis.right, basis.forward));
	return basis;
}

void addMovement(glm::vec3& destination, const glm::vec3& direction, float amount) noexcept {
	destination.x += direction.x * amount;
	destination.y += direction.y * amount;
	destination.z += direction.z * amount;
}
}

Camera::Camera()
	: position(0.0F, 0.0F, 4.0F) {
	updateViewMatrix();
}

void Camera::update(float deltaTime) {
	deltaTime = std::max(0.0F, std::min(deltaTime, 0.1F));

	POINT mouse{};
	const bool mousePressed = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
	if (mousePressed && GetCursorPos(&mouse)) {
		if (mouseLooking_) {
			yaw += static_cast<float>(mouse.x - lastMouseX_) * mouseSensitivity;
			pitch -= static_cast<float>(mouse.y - lastMouseY_) * mouseSensitivity;
			pitch = std::max(-1.55F, std::min(pitch, 1.55F));
		}

		lastMouseX_ = mouse.x;
		lastMouseY_ = mouse.y;
		mouseLooking_ = true;
	} else {
		mouseLooking_ = false;
	}

	const CameraBasis basis = cameraBasis(yaw, pitch);
	glm::vec3 movement(0.0F);
	if (GetAsyncKeyState('W') & 0x8000) {
		addMovement(movement, basis.forward, 1.0F);
	}
	if (GetAsyncKeyState('S') & 0x8000) {
		addMovement(movement, basis.forward, -1.0F);
	}
	if (GetAsyncKeyState('D') & 0x8000) {
		addMovement(movement, basis.right, 1.0F);
	}
	if (GetAsyncKeyState('A') & 0x8000) {
		addMovement(movement, basis.right, -1.0F);
	}
	if (GetAsyncKeyState(VK_SPACE) & 0x8000) {
		movement.y += 1.0F;
	}
	if (GetAsyncKeyState(VK_LCONTROL) & 0x8000) {
		movement.y -= 1.0F;
	}

	movement = normalize(movement);
	const float speed = (GetAsyncKeyState(VK_LSHIFT) & 0x8000) != 0 ? boostSpeed : moveSpeed;
	addMovement(position, movement, speed * deltaTime);
	updateViewMatrix();
}

const glm::mat4 Camera::viewMatrix() const noexcept {
	return view_;
}

const glm::mat4 Camera::projectionMatrix(float aspect) noexcept {
	if (aspect <= 0.0F) {
		aspect = 1.0F;
	}

	projection_ = glm::perspective(
		glm::radians(fovDegrees),
		aspect,
		nearPlane,
		farPlane
	);
	return projection_;
}

void Camera::updateViewMatrix() noexcept {
	const CameraBasis basis = cameraBasis(yaw, pitch);
	view_ = glm::lookAt(position, position + basis.forward, basis.up);
}
