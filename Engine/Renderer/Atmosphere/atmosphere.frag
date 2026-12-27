#version 300 es
precision highp float;

in vec2 vUV;
out vec4 FragColor;

const float PI = 3.14159265359;
const float PLANET_RADIUS = 6360.0;
const float ATMOSPHERE_RADIUS = 6420.0;

const vec3 BETA_R = vec3(0.0058, 0.0135, 0.0331);
const vec3 BETA_M = vec3(0.0070);
const vec3 BETA_O = vec3(0.00065, 0.00188, 0.000085);

uniform vec2 uResolution;
uniform vec3 uSunDirection;

float raySphere(vec3 ro, vec3 rd, float radius) {
    float b = dot(ro, rd);
    float c = dot(ro, ro) - radius * radius;
    float h = b * b - c;

    if (h < 0.0) return -1.0;

    return -b + sqrt(h);
}

float rayleighPhase(float mu) {
    return 3.0 / (16.0 * PI) * (1.0 + mu * mu);
}

float miePhase(float mu) {
    const float g = 0.76;
    float g2 = g * g;
    float d = max(1.0 + g2 - 2.0 * g * mu, 0.001);
    return 3.0 / (8.0 * PI) *
           ((1.0 - g2) * (1.0 + mu * mu)) /
           ((2.0 + g2) * pow(d, 1.5));
}

float ozoneDensity(float h) {
    float x = (h - 25.0) / 15.0;
    return exp(-x * x);
}

vec3 transmittance(vec3 opticalR, float opticalM, float opticalO) {
    vec3 opticalDepth =
        BETA_R * opticalR +
        BETA_M * opticalM +
        BETA_O * opticalO;

    return exp(-opticalDepth);
}

void main() {
    vec2 uv = gl_FragCoord.xy / uResolution;

    vec3 camera = vec3(0.0, PLANET_RADIUS + 0.0023, 0.0);

    vec2 screen = uv * 2.0 - 1.0;
    screen.x *= uResolution.x / uResolution.y;

    vec3 ray = normalize(vec3(
        screen.x * 1.35,
        screen.y * 1.15,
        -1.0
    ));

    vec3 sunDir = normalize(uSunDirection);

    float atmosphereDistance =
        raySphere(camera, ray, ATMOSPHERE_RADIUS);

    if (atmosphereDistance <= 0.0) {
        FragColor = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }

    float endDistance = atmosphereDistance;

    float groundDistance = raySphere(camera, ray, PLANET_RADIUS);

    if (groundDistance > 0.0) {
        float nearGround = groundDistance -
            2.0 * sqrt(max(
                dot(camera, ray) * dot(camera, ray) -
                (dot(camera, camera) - PLANET_RADIUS * PLANET_RADIUS),
                0.0
            ));

        if (nearGround > 0.0) {
            endDistance = min(endDistance, nearGround);
        }
    }

    const int VIEW_STEPS = 32;
    const int SUN_STEPS = 8;

    float stepLength = endDistance / float(VIEW_STEPS);

    vec3 opticalR = vec3(0.0);
    float opticalM = 0.0;
    float opticalO = 0.0;

    vec3 result = vec3(0.0);

    float mu = dot(-ray, sunDir);

    float phaseR = rayleighPhase(mu);
    float phaseM = miePhase(mu);

    for (int i = 0; i < VIEW_STEPS; ++i) {
        float t = (float(i) + 0.5) * stepLength;
        vec3 p = camera + ray * t;

        float altitude = max(length(p) - PLANET_RADIUS, 0.0);

        float densityR = exp(-altitude / 8.0);
        float densityM = exp(-altitude / 1.2);
        float densityO = ozoneDensity(altitude);

        opticalR += vec3(densityR * stepLength);
        opticalM += densityM * stepLength;
        opticalO += densityO * stepLength;

        float sunDistance =
            raySphere(p, sunDir, ATMOSPHERE_RADIUS);

        vec3 sunOpticalR = vec3(0.0);
        float sunOpticalM = 0.0;
        float sunOpticalO = 0.0;

        float sunStep = max(sunDistance, 0.0) /
                        float(SUN_STEPS);

        for (int j = 0; j < SUN_STEPS; ++j) {
            vec3 sp = p + sunDir *
                ((float(j) + 0.5) * sunStep);

            float sh = max(length(sp) - PLANET_RADIUS, 0.0);

            sunOpticalR += vec3(exp(-sh / 8.0) * sunStep);
            sunOpticalM += exp(-sh / 1.2) * sunStep;
            sunOpticalO += ozoneDensity(sh) * sunStep;
        }

        vec3 viewT = transmittance(
            opticalR, opticalM, opticalO
        );

        vec3 sunT = transmittance(
            sunOpticalR, sunOpticalM, sunOpticalO
        );

        vec3 scattering =
            BETA_R * densityR * phaseR +
            BETA_M * densityM * phaseM;

        result += viewT * sunT * scattering *
                  stepLength * 22.0;
    }

    // Солнечный диск с мягким ореолом.
    float sunAngle = acos(clamp(mu, -1.0, 1.0));
    float sunRadius = radians(0.30);

    float sunDisc = 1.0 - smoothstep(
        sunRadius * 0.75,
        sunRadius,
        sunAngle
    );

    float halo = exp(-sunAngle * 18.0) * 0.12;

    result += vec3(1.0, 0.78, 0.48) *
              (sunDisc * 8.0 + halo);

    // Мягкое тональное отображение.
    result = max(result, vec3(0.0));
    result = result / (vec3(1.0) + result);
    result = pow(result, vec3(1.0 / 2.2));

    FragColor = vec4(result, 1.0);
}
