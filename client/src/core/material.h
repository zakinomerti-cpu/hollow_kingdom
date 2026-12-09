#pragma once

#include "texture.h"

#include <cstddef>
#include <memory>
#include <string>
#include "glm/glm.hpp"

class Texture;
class Window;

class Material {
public:
	enum class CullFace {
		None,
		Back,
		Front,
		FrontAndBack
	};

	struct RenderState {
		bool blend = false;
		bool depthTest = true;
		CullFace cullFace = CullFace::Back;
	};

	Material(const std::string& descriptionPath);
	~Material();

	Material(const Material&) = delete;
	Material& operator=(const Material&) = delete;

	const std::string& name() const noexcept;
	const RenderState& renderState() const noexcept;

	bool setUniformValue(const std::string& name, const std::string& value);
	bool setMat4(const std::string& name, const glm::mat4& m);
	bool setTexture(const std::string& name, const Texture& texture);
	Texture* loadTexture(
		const std::string& name,
		const std::string& filePath,
		int mipLevel = 1,
		Texture::Filtering filtering = Texture::Filtering::Linear,
		bool requireSquarePowerOfTwo = true);
	Texture* texture(std::size_t index) noexcept;
	std::size_t textureCount() const noexcept;
	void update(const Window& window);
	void use() const;

private:
	struct Impl;
	std::unique_ptr<Impl> impl_;
};
