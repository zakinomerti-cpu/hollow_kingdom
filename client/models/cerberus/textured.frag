#version 330 core

in vec3 vertexNormal;
in vec2 vertexTextureCoordinates;

out vec4 fragmentColor;

uniform vec4 materialColor;
uniform float u_exposure;
uniform sampler2D u_albedoMap;

void main() {
    vec3 lightDirection = normalize(vec3(0.3, 0.5, 1.0));
    float diffuse = max(dot(normalize(vertexNormal), lightDirection), 0.0);
    float lighting = 0.35 + 0.65 * diffuse;
    vec4 albedo = texture(u_albedoMap, vertexTextureCoordinates);
    fragmentColor = albedo * lighting * materialColor * u_exposure;
}
