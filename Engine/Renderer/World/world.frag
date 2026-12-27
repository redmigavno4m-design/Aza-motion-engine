#version 300 es
precision highp float;

in vec2 vUV;
out vec4 fragColor;

uniform vec2 uResolution;
uniform float uTime;
uniform vec3 uSunDirection;

#define PI 3.14159265359

// =====================================================
// 1. PROCEDURAL NOISE
// =====================================================

float hash(vec2 p) {
    p = fract(p * vec2(127.1, 311.7));
    p += dot(p, p + 19.19);
    return fract(p.x * p.y);
}

float noise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f*f*(3.0-2.0*f);

    float a = hash(i);
    float b = hash(i+vec2(1.0,0.0));
    float c = hash(i+vec2(0.0,1.0));
    float d = hash(i+vec2(1.0,1.0));

    return mix(mix(a,b,f.x),mix(c,d,f.x),f.y);
}

float fbm(vec2 p) {
    float value = 0.0;
    float amplitude = 0.5;

    for(int i=0;i<5;i++) {
        value += amplitude*noise(p);
        p = mat2(1.6,-1.2,1.2,1.6)*p;
        amplitude *= 0.5;
    }

    return value;
}

// =====================================================
// 2. ATMOSPHERIC SCATTERING
// =====================================================

vec3 atmosphere(vec3 rd,vec3 sun) {

    float mu = max(dot(rd,sun),0.0);
    float h = max(rd.y,0.0);

    float rayleighPhase =
        0.75*(1.0+mu*mu);

    float g = 0.76;

    float miePhase =
        (1.0-g*g)/
        pow(max(1.0+g*g-2.0*g*mu,0.001),1.5);

    vec3 betaR = vec3(5.8,13.5,33.1)*0.00001;
    vec3 betaM = vec3(7.0)*0.000001;

    float opticalDepth =
        1.0/max(h+0.025,0.025);

    vec3 extinction =
        exp(-(betaR*opticalDepth*1800.0
        +betaM*opticalDepth*900.0));

    vec3 rayleigh =
        betaR*rayleighPhase*opticalDepth*18000.0;

    vec3 mie =
        betaM*miePhase*opticalDepth*18000.0;

    vec3 night = vec3(0.009,0.014,0.035);

    vec3 sky =
        night +
        (rayleigh+mie)*extinction*
        max(sun.y+0.12,0.0);

    float horizon =
        exp(-abs(rd.y)*9.0);

    vec3 horizonColor =
        vec3(0.95,0.48,0.25);

    sky += horizonColor*horizon*
        max(sun.y,0.0)*0.17;

    float disk = smoothstep(
        cos(0.30*PI/180.0),
        cos(0.22*PI/180.0),
        mu
    );

    float glow = pow(mu,18.0);

    sky += vec3(1.0,0.66,0.35)*glow*0.5;
    sky += vec3(1.0,0.91,0.73)*disk*2.0;

    return max(sky,vec3(0.0));
}

// =====================================================
// 3. CLOUD SYSTEM - CIRRUS + CUMULUS
// =====================================================

float cloudShape(vec2 p,float scale) {

    vec2 q = p*scale;

    q.x += fbm(q*0.3)*0.6;
    q.y += fbm(q*0.3+12.0)*0.4;

    float base = fbm(q);

    float detail = fbm(q*2.4+4.0);

    return base*0.72+detail*0.28;
}

vec4 clouds(vec3 rd,vec3 sun) {

    if(rd.y<=0.015)
        return vec4(0.0);

    float t1 = 1.9/max(rd.y,0.04);
    float t2 = 7.5/max(rd.y,0.04);

    vec2 wind = vec2(uTime*0.016,uTime*0.005);

    vec2 p1 = rd.xz*t1*0.34+wind;
    vec2 p2 = rd.xz*t2*0.13+wind*0.55;

    // High cirrus layer
    float cirrusNoise = cloudShape(p2,2.2);

    float cirrus = smoothstep(
        0.57,0.77,cirrusNoise
    );

    // Lower cumulus layer
    float cumulusNoise = cloudShape(p1,2.8);

    float cumulus = smoothstep(
        0.53,0.74,cumulusNoise
    );

    float edge = smoothstep(0.015,0.16,rd.y);

    float density =
        (cirrus*0.32+cumulus*0.88)*edge;

    float sunlight =
        max(dot(normalize(vec3(0.3,0.8,0.4)),sun),0.0);

    vec3 shadowColor =
        vec3(0.19,0.23,0.32);

    vec3 litColor =
        vec3(1.0,0.91,0.77);

    vec3 cloudColor =
        mix(shadowColor,litColor,sunlight);

    cloudColor +=
        vec3(0.95,0.53,0.28)*
        pow(max(dot(rd,sun),0.0),5.0)*0.2;

    return vec4(cloudColor,clamp(density,0.0,0.95));
}

// =====================================================
// 4. OCEAN - MULTI DIRECTIONAL WAVES
// =====================================================

float waveHeight(vec2 p) {

    float h = 0.0;
    float amplitude = 0.045;
    float frequency = 2.0;

    for(int i=0;i<12;i++) {

        float angle =
            float(i)*2.39996;

        vec2 direction =
            vec2(cos(angle),sin(angle));

        float k = frequency;

        float omega = sqrt(9.81*k);

        float phase =
            dot(p,direction)*k
            -omega*uTime*0.12;

        h += amplitude*exp(sin(phase)-1.0);

        frequency *= 1.19;
        amplitude *= 0.79;
    }

    return h;
}

vec3 waterNormal(vec2 p) {

    float e = 0.002;

    float dx =
        waveHeight(p+vec2(e,0.0))-
        waveHeight(p-vec2(e,0.0));

    float dz =
        waveHeight(p+vec2(0.0,e))-
        waveHeight(p-vec2(0.0,e));

    return normalize(vec3(-dx,2.0*e,-dz));
}

vec3 ocean(vec3 rd,vec3 sun,vec3 sky) {

    float distanceToWater =
        2.3/max(-rd.y,0.025);

    vec2 p = vec2(
        rd.x*distanceToWater,
        distanceToWater
    );

    p *= 0.35;

    vec2 wind =
        vec2(uTime*0.035,uTime*0.018);

    p += wind;

    vec3 normal = waterNormal(p);

    vec3 viewDir = normalize(-rd);

    float fresnel =
        0.02+0.98*pow(
        1.0-max(dot(normal,viewDir),0.0),5.0);

    vec3 reflected =
        reflect(rd,normal);

    vec3 reflection =
        atmosphere(reflected,sun);

    vec3 waterDeep =
        vec3(0.004,0.035,0.065);

    vec3 waterSurface =
        vec3(0.018,0.16,0.20);

    float crest =
        clamp(waveHeight(p)*14.0,0.0,1.0);

    vec3 water =
        mix(waterDeep,waterSurface,crest);

    water = mix(water,reflection,fresnel);

    float sunSpecular =
        pow(max(dot(
        reflect(-sun,normal),viewDir),0.0),100.0);

    float sunPath =
        pow(max(dot(
        reflect(-sun,normal),viewDir),0.0),12.0);

    water += vec3(1.0,0.76,0.46)*
        (sunSpecular*1.2+sunPath*0.08);

    float distanceFog =
        exp(-distanceToWater*0.006);

    water = mix(
        vec3(0.16,0.24,0.29),
        water,
        distanceFog
    );

    return water;
}

// =====================================================
// 5. WEATHER SYSTEM
// =====================================================

vec3 weather(vec3 color,vec2 uv,vec3 rd) {

    // Atmospheric fog
    float fogDensity =
        exp(-abs(rd.y)*5.0);

    color = mix(
        color,
        vec3(0.48,0.57,0.67),
        fogDensity*0.15
    );

    // Multi-layer rain
    float rain = 0.0;

    for(int i=0;i<3;i++) {

        float layer = float(i);

        vec2 p =
            uv*vec2(120.0+layer*45.0,55.0);

        p.x += p.y*0.30;
        p.y += uTime*(7.0+layer*3.0);

        float r = hash(floor(p));

        rain +=
            step(0.991-layer*0.001,r)*0.12;
    }

    color +=
        vec3(0.55,0.68,0.82)*
        rain*smoothstep(0.1,0.9,uv.y);

    return color;
}

// =====================================================
// 6. POST PROCESSING
// =====================================================

vec3 aces(vec3 x) {

    const float a=2.51;
    const float b=0.03;
    const float c=2.43;
    const float d=0.59;
    const float e=0.14;

    return clamp(
        (x*(a*x+b))/(x*(c*x+d)+e),
        0.0,1.0
    );
}

vec3 postProcess(vec3 color,vec2 uv) {

    // Subtle bloom approximation
    float brightness =
        max(max(color.r,color.g),color.b);

    color += color*
        smoothstep(1.0,3.0,brightness)*0.08;

    // Vignette
    vec2 centered = uv-0.5;

    float vignette =
        1.0-0.30*dot(centered,centered);

    color *= vignette;

    // Tone mapping
    color = aces(color);

    // Fine grain
    float grain =
        hash(uv*uResolution+uTime)*0.01;

    color += grain-0.005;

    return pow(max(color,vec3(0.0)),vec3(1.0/2.2));
}

// =====================================================
// 7. UNIFIED WORLD
// =====================================================

void main() {

    vec2 uv =
        gl_FragCoord.xy/uResolution;

    vec2 screen =
        uv*2.0-1.0;

    screen.x *=
        uResolution.x/uResolution.y;

    // Camera
    vec3 rd = normalize(
        vec3(screen.x,screen.y,1.35)
    );

    vec3 sun = normalize(uSunDirection);

    vec3 color;

    // Sky
    if(rd.y>=0.0) {

        color = atmosphere(rd,sun);

        vec4 cloud = clouds(rd,sun);

        color = mix(
            color,
            cloud.rgb,
            cloud.a
        );

    }
    // Ocean
    else {

        vec3 skyReflection =
            atmosphere(reflect(rd,vec3(0.0,1.0,0.0)),sun);

        color = ocean(rd,sun,skyReflection);
    }

    // Weather
    color = weather(color,uv,rd);

    // Final image
    color = postProcess(color,uv);

    fragColor = vec4(color,1.0);
}
