#pragma once

#include "material.h"
#include "mesh.h"
#include "transform.h"

#include <string>
#include <vector>

class Model {
public:
	explicit Model(
		const std::string& directory,
		int mipLevel = 1,
		Texture::Filtering filtering = Texture::Filtering::Linear,
		bool requireSquarePowerOfTwo = true);

	Model(const Model&) = delete;
	Model& operator=(const Model&) = delete;

	void update(const Window& window);
	void draw();

	Material* material() noexcept;
	Mesh* mesh(std::size_t index) noexcept;
	Texture* texture(std::size_t index) noexcept;
	void updateTransform(Transform* tr);

	std::size_t meshCount() const noexcept;
	std::size_t textureCount() const noexcept;

private:
	Material material_;
	std::vector<Mesh> meshes_;
};
