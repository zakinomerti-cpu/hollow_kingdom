#version 330 core

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 textureCoordinates;

uniform mat4 u_view;
uniform mat4 u_projection;
uniform vec3 u_modelPosition;
uniform vec3 u_modelRotation;
uniform vec3 u_modelScale;

out vec3 vertexNormal;
out vec2 vertexTextureCoordinates;

void main() {
    float angleX = u_modelRotation.x;
    float angleY = u_modelRotation.y;
    float cosX = cos(angleX);
    float sinX = sin(angleX);
    float cosY = cos(angleY);
    float sinY = sin(angleY);

    mat4 rotationY = mat4(
        cosY, 0.0, sinY, 0.0,
        0.0, 1.0, 0.0, 0.0,
        -sinY, 0.0, cosY, 0.0,
        0.0, 0.0, 0.0, 1.0);
    mat4 rotationX = mat4(
        1.0, 0.0, 0.0, 0.0,
        0.0, cosX, -sinX, 0.0,
        0.0, sinX, cosX, 0.0,
        0.0, 0.0, 0.0, 1.0);
    mat4 rotation = rotationY * rotationX;

    vec4 worldPosition = rotation * vec4(position * u_modelScale, 1.0);
    worldPosition.xyz += u_modelPosition;

    gl_Position = u_projection * u_view * worldPosition;
    vertexNormal = mat3(rotation) * normal;
    vertexTextureCoordinates = textureCoordinates;
}
