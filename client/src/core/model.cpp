#include "model.h"

#include "path_utils.h"
#include "transform.h"
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <nlohmann/json.hpp>
#include <windows.h>

#include <iostream>
#include <algorithm>
#include <limits>
#include <stdexcept>
#include <utility>
#include <fstream>

namespace {
void loadTextures(
	Material& material,
	const std::string& materialPath,
	int mipLevel,
	Texture::Filtering filtering,
	bool requireSquarePowerOfTwo) {
	const nlohmann::json document = nlohmann::json::parse(
		path_utils::readTextFile(materialPath));
	if (!document.contains("uniforms")) {
		return;
	}

	const nlohmann::json& uniforms = document.at("uniforms");
	for (auto iterator = uniforms.begin(); iterator != uniforms.end(); ++iterator) {
		const nlohmann::json& uniform = iterator.value();
		if (uniform.at("type").get<std::string>() != "sampler2D") {
			continue;
		}

		const std::string value = uniform.at("value").get<std::string>();
		const std::string path = path_utils::isAbsolute(value)
			? value
			: path_utils::join(path_utils::parentPath(materialPath), value);
		material.loadTexture(iterator.key(), path, mipLevel, filtering, requireSquarePowerOfTwo);
	}
}

const aiScene* loadScene(Assimp::Importer& importer, const std::string& modelPath) {
	const aiScene* scene = importer.ReadFile(
		modelPath,
		aiProcess_Triangulate
			| aiProcess_GenSmoothNormals
			| aiProcess_FlipUVs
			| aiProcess_JoinIdenticalVertices);

	if (scene == nullptr) {
		throw std::runtime_error("Could not load model " + modelPath + ": " + importer.GetErrorString());
	}
	if (scene->mNumMeshes == 0) {
		throw std::runtime_error("Model has no meshes: " + modelPath);
	}
	return scene;
}

struct Normalization {
	aiVector3D center;
	float scale;
};

Normalization calculateNormalization(const aiScene* scene) {
	aiVector3D minimum(
		std::numeric_limits<float>::max(),
		std::numeric_limits<float>::max(),
		std::numeric_limits<float>::max());
	aiVector3D maximum(
		-std::numeric_limits<float>::max(),
		-std::numeric_limits<float>::max(),
		-std::numeric_limits<float>::max());

	for (unsigned int meshIndex = 0; meshIndex < scene->mNumMeshes; ++meshIndex) {
		const aiMesh* mesh = scene->mMeshes[meshIndex];
		for (unsigned int index = 0; index < mesh->mNumVertices; ++index) {
			const aiVector3D& position = mesh->mVertices[index];
			minimum.x = std::min(minimum.x, position.x);
			minimum.y = std::min(minimum.y, position.y);
			minimum.z = std::min(minimum.z, position.z);
			maximum.x = std::max(maximum.x, position.x);
			maximum.y = std::max(maximum.y, position.y);
			maximum.z = std::max(maximum.z, position.z);
		}
	}

	const aiVector3D size = maximum - minimum;
	const float largestSide = std::max(size.x, std::max(size.y, size.z));
	if (largestSide <= 0.0F) {
		throw std::runtime_error("Model has invalid bounds");
	}

	Normalization result = {(minimum + maximum) * 0.5F, 2.0F / largestSide};
	return result;
}

Mesh createMesh(const aiMesh* source, const Normalization& normalization) {
	Mesh mesh;
	for (unsigned int index = 0; index < source->mNumVertices; ++index) {
		const aiVector3D position = (source->mVertices[index] - normalization.center)
			* normalization.scale;
		const aiVector3D normal = source->HasNormals()
			? source->mNormals[index]
			: aiVector3D(0.0F, 0.0F, 1.0F);
		const aiVector3D uv = source->HasTextureCoords(0)
			? source->mTextureCoords[0][index]
			: aiVector3D(0.0F, 0.0F, 0.0F);

		mesh.addVertex(
			position.x, position.y, position.z,
			normal.x, normal.y, normal.z,
			uv.x, uv.y);
	}

	for (unsigned int faceIndex = 0; faceIndex < source->mNumFaces; ++faceIndex) {
		const aiFace& face = source->mFaces[faceIndex];
		for (unsigned int index = 0; index < face.mNumIndices; ++index) {
			mesh.addIndex(face.mIndices[index]);
		}
	}

	mesh.finish();
	return mesh;
}

std::string vectorToJson(const glm::vec3& value) {
	return "[" + std::to_string(value.x) + ","
		+ std::to_string(value.y) + "," + std::to_string(value.z) + "]";
}
}

Model::Model(
	const std::string& directory,
	int mipLevel,
	Texture::Filtering filtering,
	bool requireSquarePowerOfTwo)
	: material_(directory) {

	loadTextures(material_, directory, mipLevel, filtering, requireSquarePowerOfTwo);

	std::string s = path_utils::parentPath(directory);
	try {
		nlohmann::json j = nlohmann::json::parse(std::ifstream(directory));
		s += "/" + j.value("model", std::string{});
	}
	catch (const std::exception& error) {
		std::cerr << error.what() << std::endl;
		MessageBoxA(nullptr, error.what(), "Startup error", MB_OK | MB_ICONERROR);
		return;
	}

	const std::string modelPath = s;
	Assimp::Importer importer;
	const aiScene* scene = loadScene(importer, modelPath);
	const Normalization normalization = calculateNormalization(scene);

	meshes_.reserve(scene->mNumMeshes);
	for (unsigned int index = 0; index < scene->mNumMeshes; ++index) {
		meshes_.push_back(createMesh(scene->mMeshes[index], normalization));
	}
}

void Model::update(const Window& window) {
	material_.update(window);
}

void Model::draw() {
	material_.use();
	for (const Mesh& mesh : meshes_) {
		mesh.draw();
	}
}

Material* Model::material() noexcept {
	return &material_;
}

Mesh* Model::mesh(std::size_t index) noexcept {
	return index < meshes_.size() ? &meshes_[index] : nullptr;
}

Texture* Model::texture(std::size_t index) noexcept {
	return material_.texture(index);
}

std::size_t Model::meshCount() const noexcept {
	return meshes_.size();
}

std::size_t Model::textureCount() const noexcept {
	return material_.textureCount();
}

void Model::updateTransform(Transform* tr) {
	material_.setUniformValue("u_modelPosition", vectorToJson(tr->position));
	material_.setUniformValue("u_modelRotation", vectorToJson(tr->rotation));
	material_.setUniformValue("u_modelScale", vectorToJson(tr->scale));
}
