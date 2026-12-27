#version 300 es
precision highp float;

in vec2 vUV;
out vec4 FragColor;

uniform vec3 uSunDirection;
uniform float uTime;
uniform float uExposure;

const float PI = 3.14159265359;

vec3 rayleighPhase(float mu) {
    return vec3(0.0596831 * (1.0 + mu * mu));
}

float miePhase(float mu) {
    const float g = 0.76;
    float g2 = g * g;
    return (1.0 - g2) /
        (4.0 * PI * pow(1.0 + g2 - 2.0*g*mu, 1.5));
}

vec3 atmosphere(vec3 rd, vec3 sun) {
    float mu = dot(rd, sun);
    float height = max(rd.y, 0.0);

    vec3 betaR = vec3(5.8, 13.5, 33.1) * 0.000001;
    vec3 betaM = vec3(7.0) * 0.000001;

    float rayleighDensity = exp(-height * 8.0);
    float mieDensity = exp(-height * 1.2);

    vec3 rayleigh = betaR * rayleighDensity
                  * rayleighPhase(mu);

    vec3 mie = betaM * mieDensity * miePhase(mu);

    vec3 extinction = exp(
        -(betaR * rayleighDensity +
          betaM * mieDensity) * 18000.0
    );

    vec3 sky = (rayleigh + mie) * 18000.0;

    return sky * extinction * 22.0;
}

void main() {
    vec2 uv = vUV;

    vec3 rd = normalize(vec3(
        (uv.x - 0.5) * 1.6,
        uv.y * 1.2,
        1.0
    ));

    vec3 sun = normalize(uSunDirection);

    vec3 color = atmosphere(rd, sun);

    float sunDisk = smoothstep(
        cos(0.0052),
        cos(0.0035),
        dot(rd, sun)
    );

    color += vec3(22.0, 19.0, 14.0) * sunDisk;

    color *= max(uExposure, 0.0);

    color = color / (color + vec3(1.0));
    color = pow(max(color, 0.0), vec3(1.0 / 2.2));

    FragColor = vec4(color, 1.0);
}
