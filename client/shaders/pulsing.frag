#version 330 core

in vec3 vertexNormal;
in vec2 vertexTextureCoordinates;

out vec4 fragmentColor;

uniform vec4 materialColor;
uniform float u_exposure;
uniform vec2 resolution;
uniform float time;
uniform int frame;
uniform float averageFps;
uniform vec2 mousePosition;
uniform sampler2D u_albedoMap;

void main() {
    float lighting = max(dot(normalize(vertexNormal), vec3(0.0, 0.0, 1.0)), 0.0);
    float pulse = 0.75 + 0.25 * sin(time * 6.0);
    vec4 albedo = texture(u_albedoMap, vertexTextureCoordinates);
    fragmentColor = albedo * lighting * materialColor * u_exposure * pulse;
}
