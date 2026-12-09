#include "entity.h"

namespace {
void updateCamera(Camera& camera, Model& model, const Window& window) {

	Material* material = model.material();
	material->setMat4("u_view", camera.viewMatrix());

	const Window::Resolution resolution = window.resolution();
	const float aspect = resolution.height > 0
		? static_cast<float>(resolution.width) / static_cast<float>(resolution.height)
		: 1.0F;
	material->setMat4("u_projection", camera.projectionMatrix(aspect));
}
}

ClientEntity::ClientEntity(Window* wnd, Model* mdl, Camera* camera) {
	camera_ = camera;
	window_ = wnd;
	model_ = mdl;
}


ClientEntity::~ClientEntity() {

}


Transform* ClientEntity::transform() noexcept {
	return &transform_;
}

void ClientEntity::setModel(Model* m) noexcept {
	model_ = m;
}

void ClientEntity::draw(double tick) {
	updateCamera(*camera_, *model_, *window_);
	model_->updateTransform(&transform_);
	model_->update(*window_);
	model_->draw();
}