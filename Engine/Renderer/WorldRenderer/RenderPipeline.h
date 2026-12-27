#pragma once
#include <cstdint>

namespace aza {

enum class RenderPass : uint8_t {
    Shadow,
    AtmosphereLUT,
    Sky,
    CloudShadow,
    VolumetricClouds,
    OceanGeometry,
    OceanLighting,
    WeatherParticles,
    Fog,
    Reflections,
    HDRComposite,
    Bloom,
    ToneMapping,
    ColorGrading,
    FinalOutput
};

struct RenderPipelineConfig {
    bool shadows = true;
    bool atmosphere = true;
    bool clouds = true;
    bool ocean = true;
    bool weather = true;
    bool postProcessing = true;
};

}
