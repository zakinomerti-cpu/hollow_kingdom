#include "q3map.h"

#include "glinit.h"
#include "material.h"
#include "mesh.h"
#include "path_utils.h"
#include "primitives.h"
#include "shader.h"
#include "texture.h"
#include "window/window.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <nlohmann/json.hpp>
#include <stb_image.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {
const std::size_t lumpCount = 17;
const std::size_t lightmapSize = 128;
const std::size_t lightmapBytes = lightmapSize * lightmapSize * 3;
const float quakeUnitsToMeters = 0.0254F;
const int patchTessellation = 8;

struct Lump {
    std::int32_t offset = 0;
    std::int32_t length = 0;
};

std::uint32_t readU32(const std::vector<unsigned char>& data, std::size_t offset) {
    return static_cast<std::uint32_t>(data[offset])
        | (static_cast<std::uint32_t>(data[offset + 1]) << 8)
        | (static_cast<std::uint32_t>(data[offset + 2]) << 16)
        | (static_cast<std::uint32_t>(data[offset + 3]) << 24);
}

std::int32_t readI32(const std::vector<unsigned char>& data, std::size_t offset) {
    return static_cast<std::int32_t>(readU32(data, offset));
}

float readFloat(const std::vector<unsigned char>& data, std::size_t offset) {
    const std::uint32_t bits = readU32(data, offset);
    float value = 0.0F;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

std::string readName(const std::vector<unsigned char>& data, std::size_t offset, std::size_t length) {
    std::size_t end = offset;
    while (end < offset + length && data[end] != 0) {
        ++end;
    }
    return std::string(reinterpret_cast<const char*>(data.data() + offset), end - offset);
}

glm::vec3 convertPosition(float x, float y, float z) {
    return glm::vec3(x, z, -y) * quakeUnitsToMeters;
}

glm::vec3 convertNormal(float x, float y, float z) {
    return glm::vec3(x, z, -y);
}

struct SourceVertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 textureCoordinates;
    glm::vec2 lightmapCoordinates;
    glm::vec4 color;
};

struct Face {
    int shader = 0;
    int type = 0;
    int firstVertex = 0;
    int vertexCount = 0;
    int firstIndex = 0;
    int indexCount = 0;
    int lightmap = -1;
    int patchWidth = 0;
    int patchHeight = 0;
};

struct MaterialInfo {
    bool skip = true;
    bool sky = false;
    std::string texture;
};

std::string entityValue(const std::string& entity, const std::string& key) {
    const std::string quotedKey = "\"" + key + "\"";
    const std::size_t keyPosition = entity.find(quotedKey);
    if (keyPosition == std::string::npos) {
        return {};
    }

    const std::size_t valueBegin = entity.find('"', keyPosition + quotedKey.size());
    if (valueBegin == std::string::npos) {
        return {};
    }
    const std::size_t valueEnd = entity.find('"', valueBegin + 1);
    if (valueEnd == std::string::npos) {
        return {};
    }
    return entity.substr(valueBegin + 1, valueEnd - valueBegin - 1);
}
}

struct Q3Map::Impl {
    struct Batch {
        Batch(const std::string& materialPath, const std::string& texturePath, const Texture& lightmap)
            : material(materialPath) {
            material.loadTexture("u_albedoMap", texturePath, 4, Texture::Filtering::Linear, false);
            material.setTexture("u_lightmapAtlas", lightmap);
        }

        Material material;
        Mesh mesh;
    };

    explicit Impl(const std::string& directory)
        : assetDirectory(directory) {
        const std::string bspPath = path_utils::join(directory, "wrackdm17.bsp");
        const std::string contents = path_utils::readTextFile(bspPath);
        bytes.assign(contents.begin(), contents.end());
        if (bytes.size() < 8 + lumpCount * sizeof(Lump)
            || readName(bytes, 0, 4) != "IBSP"
            || readI32(bytes, 4) != 46) {
            throw std::runtime_error("Invalid Quake 3 BSP: " + bspPath);
        }

        for (std::size_t index = 0; index < lumpCount; ++index) {
            lumps[index].offset = readI32(bytes, 8 + index * 8);
            lumps[index].length = readI32(bytes, 12 + index * 8);
            checkRange(lumps[index].offset, lumps[index].length);
        }

        loadShaders();
        loadVertices();
        loadIndices();
        loadFaces();
        loadLightmaps();
        loadSkybox();
        loadSpawn();
        buildMeshes();
    }

    ~Impl() {
        if (skyboxTexture != 0) {
            glDeleteTextures(1, &skyboxTexture);
        }
    }

    void checkRange(std::int32_t offset, std::int32_t length) const {
        if (offset < 0 || length < 0
            || static_cast<std::size_t>(offset) > bytes.size()
            || static_cast<std::size_t>(length) > bytes.size() - static_cast<std::size_t>(offset)) {
            throw std::runtime_error("BSP lump points outside the file");
        }
    }

    const Lump& lump(std::size_t index) const {
        return lumps[index];
    }

    void loadShaders() {
        const Lump& source = lump(1);
        if (source.length % 72 != 0) {
            throw std::runtime_error("Invalid BSP shader lump");
        }

        const nlohmann::json descriptions = nlohmann::json::parse(path_utils::readTextFile(
            path_utils::join(assetDirectory, "materials.json")));
        const std::size_t count = static_cast<std::size_t>(source.length / 72);
        shaderNames.reserve(count);
        materials.reserve(count);
        for (std::size_t index = 0; index < count; ++index) {
            const std::size_t offset = static_cast<std::size_t>(source.offset) + index * 72;
            const std::string name = readName(bytes, offset, 64);
            shaderNames.push_back(name);
            if (!descriptions.contains(name)) {
                throw std::runtime_error("Missing imported BSP material: " + name);
            }

            const nlohmann::json& description = descriptions.at(name);
            MaterialInfo info;
            info.skip = description.value("skip", false);
            info.sky = description.value("sky", false);
            info.texture = description.value("texture", std::string());
            materials.push_back(info);
        }
    }

    void loadVertices() {
        const Lump& source = lump(10);
        if (source.length % 44 != 0) {
            throw std::runtime_error("Invalid BSP vertex lump");
        }

        const std::size_t count = static_cast<std::size_t>(source.length / 44);
        vertices.reserve(count);
        for (std::size_t index = 0; index < count; ++index) {
            const std::size_t offset = static_cast<std::size_t>(source.offset) + index * 44;
            SourceVertex vertex;
            vertex.position = convertPosition(
                readFloat(bytes, offset), readFloat(bytes, offset + 4), readFloat(bytes, offset + 8));
            vertex.textureCoordinates = glm::vec2(
                readFloat(bytes, offset + 12), readFloat(bytes, offset + 16));
            vertex.lightmapCoordinates = glm::vec2(
                readFloat(bytes, offset + 20), readFloat(bytes, offset + 24));
            vertex.normal = convertNormal(
                readFloat(bytes, offset + 28), readFloat(bytes, offset + 32), readFloat(bytes, offset + 36));
            vertex.color = glm::vec4(
                bytes[offset + 40] / 255.0F,
                bytes[offset + 41] / 255.0F,
                bytes[offset + 42] / 255.0F,
                bytes[offset + 43] / 255.0F);
            vertices.push_back(vertex);
        }
    }

    void loadIndices() {
        const Lump& source = lump(11);
        if (source.length % 4 != 0) {
            throw std::runtime_error("Invalid BSP index lump");
        }

        const std::size_t count = static_cast<std::size_t>(source.length / 4);
        indices.reserve(count);
        for (std::size_t index = 0; index < count; ++index) {
            indices.push_back(readI32(bytes, static_cast<std::size_t>(source.offset) + index * 4));
        }
    }

    void loadFaces() {
        const Lump& source = lump(13);
        if (source.length % 104 != 0) {
            throw std::runtime_error("Invalid BSP face lump");
        }

        const std::size_t count = static_cast<std::size_t>(source.length / 104);
        faces.reserve(count);
        for (std::size_t index = 0; index < count; ++index) {
            const std::size_t offset = static_cast<std::size_t>(source.offset) + index * 104;
            Face face;
            face.shader = readI32(bytes, offset);
            face.type = readI32(bytes, offset + 8);
            face.firstVertex = readI32(bytes, offset + 12);
            face.vertexCount = readI32(bytes, offset + 16);
            face.firstIndex = readI32(bytes, offset + 20);
            face.indexCount = readI32(bytes, offset + 24);
            face.lightmap = readI32(bytes, offset + 28);
            face.patchWidth = readI32(bytes, offset + 96);
            face.patchHeight = readI32(bytes, offset + 100);
            faces.push_back(face);
        }
    }

    void loadLightmaps() {
        const Lump& source = lump(14);
        if (source.length % static_cast<std::int32_t>(lightmapBytes) != 0) {
            throw std::runtime_error("Invalid BSP lightmap lump");
        }

        lightmapCount = static_cast<std::size_t>(source.length / static_cast<std::int32_t>(lightmapBytes));
        const std::size_t tileCount = lightmapCount + 1;
        atlasColumns = static_cast<std::size_t>(std::ceil(std::sqrt(static_cast<double>(tileCount))));
        atlasRows = (tileCount + atlasColumns - 1) / atlasColumns;
        atlasWidth = atlasColumns * lightmapSize;
        atlasHeight = atlasRows * lightmapSize;
        std::vector<unsigned char> pixels(atlasWidth * atlasHeight * 4, 255);
        for (std::size_t index = 0; index < pixels.size(); index += 4) {
            pixels[index] = 40;
            pixels[index + 1] = 40;
            pixels[index + 2] = 40;
        }

        for (std::size_t index = 0; index < lightmapCount; ++index) {
            const std::size_t tileX = index % atlasColumns;
            const std::size_t tileY = index / atlasColumns;
            const std::size_t sourceOffset = static_cast<std::size_t>(source.offset) + index * lightmapBytes;
            for (std::size_t y = 0; y < lightmapSize; ++y) {
                for (std::size_t x = 0; x < lightmapSize; ++x) {
                    const std::size_t sourcePixel = sourceOffset + (y * lightmapSize + x) * 3;
                    const std::size_t destinationPixel =
                        ((tileY * lightmapSize + y) * atlasWidth + tileX * lightmapSize + x) * 4;
                    pixels[destinationPixel] = bytes[sourcePixel];
                    pixels[destinationPixel + 1] = bytes[sourcePixel + 1];
                    pixels[destinationPixel + 2] = bytes[sourcePixel + 2];
                    pixels[destinationPixel + 3] = 255;
                }
            }
        }

        lightmapAtlas.reset(new Texture(
            pixels.data(), static_cast<int>(atlasWidth), static_cast<int>(atlasHeight),
            0, Texture::Filtering::Linear, false));
    }

    void loadSkybox() {
        const char* const faceNames[6] = {"rt", "lf", "up", "dn", "bk", "ft"};
        glGenTextures(1, &skyboxTexture);
        if (skyboxTexture == 0) {
            throw std::runtime_error("Could not create the skybox texture");
        }

        try {
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_CUBE_MAP, skyboxTexture);
            glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            for (unsigned int index = 0; index < 6; ++index) {
                const std::string path = path_utils::join(
                    assetDirectory, "env/nebulae/nebulae_" + std::string(faceNames[index]) + ".jpg");
                int width = 0;
                int height = 0;
                int channels = 0;
                stbi_uc* pixels = stbi_load(path.c_str(), &width, &height, &channels, 4);
                if (pixels == nullptr) {
                    const char* const reason = stbi_failure_reason();
                    throw std::runtime_error(
                        "Could not load skybox face " + path + ": "
                        + (reason != nullptr ? reason : "unknown error"));
                }
                glTexImage2D(
                    GL_TEXTURE_CUBE_MAP_POSITIVE_X + index,
                    0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
                stbi_image_free(pixels);
            }

            glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
            glBindTexture(GL_TEXTURE_CUBE_MAP, 0);

            const std::string vertexSource = path_utils::readTextFile(
                path_utils::join(assetDirectory, "skybox.vert"));
            const std::string fragmentSource = path_utils::readTextFile(
                path_utils::join(assetDirectory, "skybox.frag"));
            skyboxShader.reset(new Shader(vertexSource.c_str(), fragmentSource.c_str()));
            skyboxMesh.reset(new Mesh);
            primitives::createCube(*skyboxMesh);
        } catch (...) {
            glDeleteTextures(1, &skyboxTexture);
            skyboxTexture = 0;
            throw;
        }
    }

    void loadSpawn() {
        const Lump& source = lump(0);
        const std::string entities = readName(bytes, source.offset, source.length);
        const std::size_t classPosition = entities.find("info_player_start");
        if (classPosition == std::string::npos) {
            spawn = glm::vec3(0.0F, 2.0F, 0.0F);
            spawnAngle = 90.0F;
            return;
        }

        const std::size_t begin = entities.rfind('{', classPosition);
        const std::size_t end = entities.find('}', classPosition);
        if (begin == std::string::npos || end == std::string::npos) {
            throw std::runtime_error("Invalid info_player_start entity");
        }
        const std::string entity = entities.substr(begin, end - begin + 1);
        float x = 0.0F;
        float y = 0.0F;
        float z = 0.0F;
        if (std::sscanf(entityValue(entity, "origin").c_str(), "%f %f %f", &x, &y, &z) != 3) {
            throw std::runtime_error("Invalid info_player_start origin");
        }
        spawn = convertPosition(x, y, z) + glm::vec3(0.0F, 1.4F, 0.0F);
        spawnAngle = 90.0F - std::atof(entityValue(entity, "angle").c_str());
    }

    glm::vec2 atlasCoordinates(int lightmap, const glm::vec2& coordinates) const {
        const std::size_t index = lightmap >= 0 && static_cast<std::size_t>(lightmap) < lightmapCount
            ? static_cast<std::size_t>(lightmap)
            : lightmapCount;
        const std::size_t tileX = index % atlasColumns;
        const std::size_t tileY = index / atlasColumns;
        return glm::vec2(
            (static_cast<float>(tileX * lightmapSize) + 0.5F + coordinates.x * 127.0F)
                / static_cast<float>(atlasWidth),
            (static_cast<float>(tileY * lightmapSize) + 0.5F + coordinates.y * 127.0F)
                / static_cast<float>(atlasHeight));
    }

    Batch* batchFor(const Face& face) {
        if (face.shader < 0 || static_cast<std::size_t>(face.shader) >= materials.size()) {
            throw std::runtime_error("BSP face refers to a missing shader");
        }
        const MaterialInfo& info = materials[face.shader];
        if (info.skip || info.sky || info.texture.empty()) {
            return nullptr;
        }

        std::unique_ptr<Batch>& batch = batches[face.shader];
        if (!batch) {
            batch.reset(new Batch(
                path_utils::join(assetDirectory, "q3map_material.json"),
                path_utils::join(assetDirectory, info.texture),
                *lightmapAtlas));
        }
        return batch.get();
    }

    void checkVertexRange(const Face& face) const {
        if (face.firstVertex < 0 || face.vertexCount < 0
            || static_cast<std::size_t>(face.firstVertex) > vertices.size()
            || static_cast<std::size_t>(face.vertexCount)
                > vertices.size() - static_cast<std::size_t>(face.firstVertex)) {
            throw std::runtime_error("BSP face refers to missing vertices");
        }
    }

    void appendVertex(Mesh& mesh, const SourceVertex& source, int lightmap) const {
        const glm::vec2 lightmapCoordinates = atlasCoordinates(lightmap, source.lightmapCoordinates);
        mesh.addVertex(
            source.position.x, source.position.y, source.position.z,
            source.normal.x, source.normal.y, source.normal.z,
            source.textureCoordinates.x, source.textureCoordinates.y,
            lightmapCoordinates.x, lightmapCoordinates.y,
            source.color.r, source.color.g, source.color.b, source.color.a);
    }

    void appendPolygon(Mesh& mesh, const Face& face) const {
        checkVertexRange(face);
        if (face.firstIndex < 0 || face.indexCount < 0
            || static_cast<std::size_t>(face.firstIndex) > indices.size()
            || static_cast<std::size_t>(face.indexCount)
                > indices.size() - static_cast<std::size_t>(face.firstIndex)) {
            throw std::runtime_error("BSP face refers to missing indices");
        }

        const std::uint32_t base = static_cast<std::uint32_t>(mesh.vertexCount());
        for (int index = 0; index < face.vertexCount; ++index) {
            appendVertex(mesh, vertices[face.firstVertex + index], face.lightmap);
        }
        for (int index = 0; index < face.indexCount; ++index) {
            const int sourceIndex = indices[face.firstIndex + index];
            if (sourceIndex < 0 || sourceIndex >= face.vertexCount) {
                throw std::runtime_error("BSP mesh index is outside its face");
            }
            mesh.addIndex(base + static_cast<std::uint32_t>(sourceIndex));
        }
    }

    Vertex evaluatePatch(const std::array<SourceVertex, 9>& controls, float u, float v, int lightmap) const {
        const float uWeights[3] = {(1.0F - u) * (1.0F - u), 2.0F * u * (1.0F - u), u * u};
        const float vWeights[3] = {(1.0F - v) * (1.0F - v), 2.0F * v * (1.0F - v), v * v};
        SourceVertex result;
        result.position = glm::vec3(0.0F);
        result.normal = glm::vec3(0.0F);
        result.textureCoordinates = glm::vec2(0.0F);
        result.lightmapCoordinates = glm::vec2(0.0F);
        result.color = glm::vec4(0.0F);
        for (std::size_t y = 0; y < 3; ++y) {
            for (std::size_t x = 0; x < 3; ++x) {
                const SourceVertex& control = controls[y * 3 + x];
                const float weight = uWeights[x] * vWeights[y];
                result.position += control.position * weight;
                result.normal += control.normal * weight;
                result.textureCoordinates += control.textureCoordinates * weight;
                result.lightmapCoordinates += control.lightmapCoordinates * weight;
                result.color += control.color * weight;
            }
        }
        if (glm::dot(result.normal, result.normal) > 0.000001F) {
            result.normal = glm::normalize(result.normal);
        }

        Vertex vertex(
            result.position.x, result.position.y, result.position.z,
            result.normal.x, result.normal.y, result.normal.z,
            result.textureCoordinates.x, result.textureCoordinates.y);
        const glm::vec2 lightmapCoordinates = atlasCoordinates(lightmap, result.lightmapCoordinates);
        vertex.lightmapCoordinates[0] = lightmapCoordinates.x;
        vertex.lightmapCoordinates[1] = lightmapCoordinates.y;
        vertex.color[0] = result.color.r;
        vertex.color[1] = result.color.g;
        vertex.color[2] = result.color.b;
        vertex.color[3] = result.color.a;
        return vertex;
    }

    void appendPatch(Mesh& mesh, const Face& face) const {
        checkVertexRange(face);
        if (face.patchWidth < 3 || face.patchHeight < 3
            || face.patchWidth % 2 == 0 || face.patchHeight % 2 == 0
            || face.vertexCount < face.patchWidth * face.patchHeight) {
            throw std::runtime_error("Invalid BSP Bezier patch");
        }

        for (int patchY = 0; patchY + 2 < face.patchHeight; patchY += 2) {
            for (int patchX = 0; patchX + 2 < face.patchWidth; patchX += 2) {
                std::array<SourceVertex, 9> controls;
                for (int y = 0; y < 3; ++y) {
                    for (int x = 0; x < 3; ++x) {
                        controls[y * 3 + x] = vertices[
                            face.firstVertex + (patchY + y) * face.patchWidth + patchX + x];
                    }
                }

                const std::uint32_t base = static_cast<std::uint32_t>(mesh.vertexCount());
                const int stride = patchTessellation + 1;
                for (int y = 0; y <= patchTessellation; ++y) {
                    for (int x = 0; x <= patchTessellation; ++x) {
                        mesh.addVertex(evaluatePatch(
                            controls,
                            static_cast<float>(x) / patchTessellation,
                            static_cast<float>(y) / patchTessellation,
                            face.lightmap));
                    }
                }
                for (int y = 0; y < patchTessellation; ++y) {
                    for (int x = 0; x < patchTessellation; ++x) {
                        const std::uint32_t a = base + static_cast<std::uint32_t>(y * stride + x);
                        const std::uint32_t b = a + 1;
                        const std::uint32_t c = a + static_cast<std::uint32_t>(stride);
                        const std::uint32_t d = c + 1;
                        mesh.addTriangle(a, c, b);
                        mesh.addTriangle(b, c, d);
                    }
                }
            }
        }
    }

    void buildMeshes() {
        batches.resize(materials.size());
        std::size_t renderedFaces = 0;
        for (const Face& face : faces) {
            Batch* batch = batchFor(face);
            if (batch == nullptr || face.type == 4) {
                continue;
            }
            if (face.type == 1 || face.type == 3) {
                appendPolygon(batch->mesh, face);
            } else if (face.type == 2) {
                appendPatch(batch->mesh, face);
            } else {
                continue;
            }
            ++renderedFaces;
        }

        std::size_t vertexCount = 0;
        std::size_t indexCount = 0;
        std::size_t batchCount = 0;
        for (std::unique_ptr<Batch>& batch : batches) {
            if (!batch || batch->mesh.vertexCount() == 0) {
                continue;
            }
            batch->mesh.finish();
            vertexCount += batch->mesh.vertexCount();
            indexCount += batch->mesh.indexCount();
            ++batchCount;
        }
        std::cout << "wrackdm17: " << renderedFaces << " faces, " << batchCount
            << " batches, " << vertexCount << " vertices, " << indexCount / 3 << " triangles" << std::endl;
    }

    void drawSkybox(const Camera& camera, const glm::mat4& projection) {
        glDepthMask(GL_FALSE);
        glDepthFunc(GL_LEQUAL);
        glDisable(GL_CULL_FACE);
        glDisable(GL_BLEND);
        glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);

        skyboxShader->use();
        skyboxShader->setMat4("u_view", glm::value_ptr(camera.viewMatrix()));
        skyboxShader->setMat4("u_projection", glm::value_ptr(projection));
        skyboxShader->setInt("u_skybox", 0);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_CUBE_MAP, skyboxTexture);
        skyboxMesh->draw();
        glBindTexture(GL_TEXTURE_CUBE_MAP, 0);

        glDepthMask(GL_TRUE);
        glDepthFunc(GL_LESS);
    }

    void draw(Camera& camera, const Window& window) {
        const Window::Resolution resolution = window.resolution();
        const float aspect = resolution.height > 0
            ? static_cast<float>(resolution.width) / static_cast<float>(resolution.height)
            : 1.0F;
        const glm::mat4 view = camera.viewMatrix();
        const glm::mat4 projection = camera.projectionMatrix(aspect);
        drawSkybox(camera, projection);
        for (const std::unique_ptr<Batch>& batch : batches) {
            if (!batch) {
                continue;
            }
            batch->material.setMat4("u_view", view);
            batch->material.setMat4("u_projection", projection);
            batch->material.update(window);
            batch->material.use();
            batch->mesh.draw();
        }
    }

    std::string assetDirectory;
    std::vector<unsigned char> bytes;
    std::array<Lump, lumpCount> lumps;
    std::vector<std::string> shaderNames;
    std::vector<MaterialInfo> materials;
    std::vector<SourceVertex> vertices;
    std::vector<std::int32_t> indices;
    std::vector<Face> faces;
    std::vector<std::unique_ptr<Batch>> batches;
    std::unique_ptr<Texture> lightmapAtlas;
    std::unique_ptr<Shader> skyboxShader;
    std::unique_ptr<Mesh> skyboxMesh;
    unsigned int skyboxTexture = 0;
    std::size_t lightmapCount = 0;
    std::size_t atlasColumns = 0;
    std::size_t atlasRows = 0;
    std::size_t atlasWidth = 0;
    std::size_t atlasHeight = 0;
    glm::vec3 spawn = glm::vec3(0.0F);
    float spawnAngle = 90.0F;
};

Q3Map::Q3Map(const std::string& assetDirectory)
    : impl_(new Impl(assetDirectory)) {
}

Q3Map::~Q3Map() = default;

void Q3Map::draw(Camera& camera, const Window& window) {
    impl_->draw(camera, window);
}

glm::vec3 Q3Map::spawnPoint() const noexcept {
    return impl_->spawn;
}

float Q3Map::spawnYaw() const noexcept {
    return glm::radians(impl_->spawnAngle);
}
