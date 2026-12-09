#pragma once

#include "camera.h"
#include "model.h"
#include "window/window.h"
#include "transform.h"
#include <cstdint>

class ClientEntity {
public:
	explicit ClientEntity(Window* wnd, Model* mdl, Camera* camera);
	~ClientEntity();

	void setModel(Model* m) noexcept;
	Transform* transform() noexcept;

	void draw(double tick);
private:
	std::uint32_t id;
	Transform transform_;
	Model* model_;
	Camera* camera_;
	Window* window_;
};