#include "material.h"

#include "glinit.h"
#include "path_utils.h"
#include "shader.h"
#include "texture.h"
#include "window/window.h"

#include <nlohmann/json.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <stdexcept>
#include <utility>
#include <vector>

using Json = nlohmann::json;

namespace {
std::string resolveAssetPath(
	const std::string& descriptionPath,
	const std::string& assetName);
}

struct Material::Impl {
	enum class UniformType {
		Float,
		Int,
		Bool,
		Vec2,
		Vec3,
		Vec4,
		Mat4,
		Sampler2D
	};

	struct Uniform {
		std::string name;
		UniformType type = UniformType::Float;
		std::vector<float> values;
		int integerValue = 0;
		int textureSlot = 0;
		std::string texturePath;
		std::unique_ptr<Texture> ownedTexture;
		const Texture* texture = nullptr;
	};

	static Uniform parseUniform(
		const std::string& name,
		const Json& jsonUniform,
		const std::string& descriptionPath) {
		Uniform uniform;
		uniform.name = name;

		const std::string type = jsonUniform.at("type").get<std::string>();
		if (type == "float") {
			uniform.type = UniformType::Float;
			uniform.values = {jsonUniform.at("value").get<float>()};
		} else if (type == "int") {
			uniform.type = UniformType::Int;
			uniform.integerValue = jsonUniform.at("value").get<int>();
		} else if (type == "bool") {
			uniform.type = UniformType::Bool;
			uniform.integerValue = jsonUniform.at("value").get<bool>() ? 1 : 0;
		} else if (type == "vec2" || type == "vec3" || type == "vec4") {
			uniform.type = type == "vec2"
				? UniformType::Vec2
				: type == "vec3" ? UniformType::Vec3 : UniformType::Vec4;

			const std::size_t expectedSize = type == "vec2" ? 2 : type == "vec3" ? 3 : 4;
			uniform.values = jsonUniform.at("value").get<std::vector<float>>();
			if (uniform.values.size() != expectedSize) {
				throw std::runtime_error("Uniform '" + name + "' has an invalid vector size");
			}
		} else if (type == "mat4") {
			uniform.type = UniformType::Mat4;
			uniform.values = jsonUniform.at("value").get<std::vector<float>>();
			if (uniform.values.size() != 16) {
				throw std::runtime_error("Uniform '" + name + "' must contain 16 values");
			}
		} else if (type == "sampler2D") {
			uniform.type = UniformType::Sampler2D;
			uniform.texturePath = resolveAssetPath(
				descriptionPath, jsonUniform.at("value").get<std::string>());
			uniform.textureSlot = jsonUniform.at("slot").get<int>();
			if (uniform.textureSlot < 0) {
				throw std::runtime_error("Uniform '" + name + "' has a negative texture slot");
			}
		} else {
			throw std::runtime_error("Uniform '" + name + "' has an unsupported type: " + type);
		}

		return uniform;
	}

	Impl(
		std::string materialName,
		const std::string& vertexSource,
		const std::string& fragmentSource,
		RenderState state,
		std::vector<Uniform> materialUniforms)
		: name(std::move(materialName)),
		  shader(vertexSource.c_str(), fragmentSource.c_str()),
		  renderState(state),
		  uniforms(std::move(materialUniforms)) {
	}

	std::string name;
	Shader shader;
	RenderState renderState;
	std::vector<Uniform> uniforms;
};

namespace {
std::string resolveAssetPath(
	const std::string& descriptionPath,
	const std::string& assetName) {
	if (path_utils::isAbsolute(assetName)) {
		return assetName;
	}

	const std::string nearbyPath = path_utils::join(
		path_utils::parentPath(descriptionPath), assetName);
	if (path_utils::isRegularFile(nearbyPath)) {
		return nearbyPath;
	}

	return assetName;
}

Material::RenderState parseRenderState(const Json& document) {
	Material::RenderState state;
	if (!document.contains("render_state")) {
		return state;
	}

	const Json& jsonState = document.at("render_state");
	state.blend = jsonState.value("blend", state.blend);
	state.depthTest = jsonState.value("depth_test", state.depthTest);

	const std::string cullFace = jsonState.value("cull_face", std::string("back"));
	if (cullFace == "none") {
		state.cullFace = Material::CullFace::None;
	} else if (cullFace == "back") {
		state.cullFace = Material::CullFace::Back;
	} else if (cullFace == "front") {
		state.cullFace = Material::CullFace::Front;
	} else if (cullFace == "front_and_back") {
		state.cullFace = Material::CullFace::FrontAndBack;
	} else {
		throw std::runtime_error("Unknown cull_face mode: " + cullFace);
	}

	return state;
}
}

Material::Material(const std::string& descriptionPath) {
	try {
		const std::string fullDescriptionPath = path_utils::absolutePath(descriptionPath);
		const Json document = Json::parse(path_utils::readTextFile(fullDescriptionPath));

		const Json& shaders = document.at("shaders");
		const std::string vertexPath = resolveAssetPath(
			fullDescriptionPath, shaders.at("vertex").get<std::string>());
		const std::string fragmentPath = resolveAssetPath(
			fullDescriptionPath, shaders.at("fragment").get<std::string>());

		const std::string vertexSource = path_utils::readTextFile(vertexPath);
		const std::string fragmentSource = path_utils::readTextFile(fragmentPath);
		const RenderState state = parseRenderState(document);

		std::vector<Impl::Uniform> uniforms;
		if (document.contains("uniforms")) {
			for (auto iterator = document.at("uniforms").begin();
				 iterator != document.at("uniforms").end();
				 ++iterator) {
				uniforms.push_back(Impl::parseUniform(
					iterator.key(), iterator.value(), fullDescriptionPath));
			}
		}

		impl_ = std::unique_ptr<Impl>(new Impl(
			document.value("name", path_utils::stem(descriptionPath)),
			vertexSource,
			fragmentSource,
			state,
			std::move(uniforms)));
	} catch (const Json::exception& error) {
		throw std::runtime_error(
			"Invalid shader material '" + descriptionPath + "': " + error.what());
	}
}

Material::~Material() = default;

const std::string& Material::name() const noexcept {
	return impl_->name;
}

const Material::RenderState& Material::renderState() const noexcept {
	return impl_->renderState;
}

bool Material::setUniformValue(const std::string& name, const std::string& value) {
	for (Impl::Uniform& uniform : impl_->uniforms) {
		if (uniform.name != name) {
			continue;
		}

		const Json newValue = Json::parse(value);
		switch (uniform.type) {
			case Impl::UniformType::Float:
				uniform.values[0] = newValue.get<float>();
				break;
			case Impl::UniformType::Int:
				uniform.integerValue = newValue.get<int>();
				break;
			case Impl::UniformType::Bool:
				uniform.integerValue = newValue.get<bool>() ? 1 : 0;
				break;
			case Impl::UniformType::Vec2:
			case Impl::UniformType::Vec3:
			case Impl::UniformType::Vec4: {
				const std::size_t expectedSize = uniform.values.size();
				uniform.values = newValue.get<std::vector<float>>();
				if (uniform.values.size() != expectedSize) {
					throw std::runtime_error("Uniform '" + name + "' has an invalid vector size");
				}
				break;
			}
			case Impl::UniformType::Mat4:
				uniform.values = newValue.get<std::vector<float>>();
				if (uniform.values.size() != 16) {
					throw std::runtime_error("Uniform '" + name + "' must contain 16 values");
				}
				break;
			case Impl::UniformType::Sampler2D:
				uniform.texturePath = newValue.get<std::string>();
				break;
		}
		return true;
	}

	return false;
}

bool Material::setMat4(const std::string& name, const glm::mat4& m) {
	for (Impl::Uniform& uniform : impl_->uniforms) {
		if (uniform.name == name && uniform.type == Impl::UniformType::Mat4) {
			const float* values = glm::value_ptr(m);
			uniform.values.assign(values, values + 16);
			return true;
		}
	}

	return false;
}

bool Material::setTexture(const std::string& name, const Texture& texture) {
	for (Impl::Uniform& uniform : impl_->uniforms) {
		if (uniform.name == name && uniform.type == Impl::UniformType::Sampler2D) {
			uniform.ownedTexture.reset();
			uniform.texture = &texture;
			return true;
		}
	}

	return false;
}

Texture* Material::loadTexture(
	const std::string& name,
	const std::string& filePath,
	int mipLevel,
	Texture::Filtering filtering,
	bool requireSquarePowerOfTwo) {
	for (Impl::Uniform& uniform : impl_->uniforms) {
		if (uniform.name == name && uniform.type == Impl::UniformType::Sampler2D) {
			uniform.ownedTexture.reset(new Texture(
				filePath, mipLevel, filtering, requireSquarePowerOfTwo));
			uniform.texture = uniform.ownedTexture.get();
			return uniform.ownedTexture.get();
		}
	}

	return nullptr;
}

Texture* Material::texture(std::size_t index) noexcept {
	for (Impl::Uniform& uniform : impl_->uniforms) {
		if (uniform.texture == nullptr) {
			continue;
		}
		if (index == 0) {
			return const_cast<Texture*>(uniform.texture);
		}
		--index;
	}

	return nullptr;
}

std::size_t Material::textureCount() const noexcept {
	std::size_t count = 0;
	for (const Impl::Uniform& uniform : impl_->uniforms) {
		if (uniform.texture != nullptr) {
			++count;
		}
	}
	return count;
}

void Material::update(const Window& window) {
	const Window::Resolution resolution = window.resolution();
	const Window::MousePosition mouse = window.mousePosition();

	setUniformValue(
		"resolution",
		"[" + std::to_string(resolution.width) + "," + std::to_string(resolution.height) + "]");
	setUniformValue("time", std::to_string(window.elapsedTime()));
	setUniformValue("frame", std::to_string(window.currentFrame()));
	setUniformValue("averageFps", std::to_string(window.averageFps()));
	setUniformValue(
		"mousePosition",
		"[" + std::to_string(mouse.x) + "," + std::to_string(mouse.y) + "]");
}

void Material::use() const {
	if (impl_->renderState.blend) {
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	} else {
		glDisable(GL_BLEND);
	}

	if (impl_->renderState.depthTest) {
		glEnable(GL_DEPTH_TEST);
	} else {
		glDisable(GL_DEPTH_TEST);
	}

	if (impl_->renderState.cullFace == CullFace::None) {
		glDisable(GL_CULL_FACE);
	} else {
		glEnable(GL_CULL_FACE);
		switch (impl_->renderState.cullFace) {
			case CullFace::Back:
				glCullFace(GL_BACK);
				break;
			case CullFace::Front:
				glCullFace(GL_FRONT);
				break;
			case CullFace::FrontAndBack:
				glCullFace(GL_FRONT_AND_BACK);
				break;
			case CullFace::None:
				break;
		}
	}

	impl_->shader.use();
	for (const Impl::Uniform& uniform : impl_->uniforms) {
		switch (uniform.type) {
			case Impl::UniformType::Float:
				impl_->shader.setFloat(uniform.name.c_str(), uniform.values[0]);
				break;
			case Impl::UniformType::Int:
			case Impl::UniformType::Bool:
				impl_->shader.setInt(uniform.name.c_str(), uniform.integerValue);
				break;
			case Impl::UniformType::Vec2:
				impl_->shader.setVec2(uniform.name.c_str(), uniform.values[0], uniform.values[1]);
				break;
			case Impl::UniformType::Vec3:
				impl_->shader.setVec3(
					uniform.name.c_str(), uniform.values[0], uniform.values[1], uniform.values[2]);
				break;
			case Impl::UniformType::Vec4:
				impl_->shader.setVec4(
					uniform.name.c_str(),
					uniform.values[0], uniform.values[1], uniform.values[2], uniform.values[3]);
				break;
			case Impl::UniformType::Mat4:
				impl_->shader.setMat4(uniform.name.c_str(), uniform.values.data());
				break;
			case Impl::UniformType::Sampler2D:
				if (uniform.texture != nullptr) {
					uniform.texture->bind(static_cast<unsigned int>(uniform.textureSlot));
				}
				impl_->shader.setInt(uniform.name.c_str(), uniform.textureSlot);
				break;
		}
	}
	glActiveTexture(GL_TEXTURE0);
}
