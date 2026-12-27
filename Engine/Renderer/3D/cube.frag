#version 300 es
precision highp float;

in vec3 vNormal;
in vec3 vPosition;

uniform vec3 uCamera;
uniform float uTime;

out vec4 FragColor;

void main() {
    vec3 N = normalize(vNormal);
    vec3 L = normalize(vec3(-0.5, 0.8, 1.0));
    vec3 V = normalize(uCamera - vPosition);
    vec3 H = normalize(L + V);

    float diffuse = max(dot(N, L), 0.0);
    float specular = pow(max(dot(N, H), 0.0), 64.0);

    vec3 baseColor = vec3(0.12, 0.48, 0.85);
    vec3 color = baseColor * (0.12 + diffuse * 0.9);
    color += vec3(1.0) * specular * 0.45;

    color = color / (color + vec3(1.0));
    color = pow(color, vec3(1.0 / 2.2));

    FragColor = vec4(color, 1.0);
}
