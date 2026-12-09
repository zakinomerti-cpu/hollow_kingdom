#version 330 core

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 textureCoordinates;

out vec3 vertexNormal;
out vec2 vertexTextureCoordinates;

void main() {
    gl_Position = vec4(position, 1.0);
    vertexNormal = normal;
    vertexTextureCoordinates = textureCoordinates;
}
