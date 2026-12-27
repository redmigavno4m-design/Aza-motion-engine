#pragma once
#include <cstdint>

namespace aza {

struct RenderResolution {
    uint32_t width = 720;
    uint32_t height = 1280;
};

struct RenderQuality {
    uint32_t atmosphereSamples = 16;
    uint32_t cloudSamples = 32;
    uint32_t shadowSamples = 8;

    float renderScale = 1.0f;
    float atmosphereScale = 0.5f;
    float reflectionScale = 0.5f;

    bool volumetricClouds = true;
    bool oceanReflections = true;
    bool bloom = true;
    bool temporalAA = false;
};

struct FrameStatistics {
    float frameTimeMs = 0.0f;
    float fps = 0.0f;
    uint32_t drawCalls = 0;
    uint32_t triangles = 0;
    uint64_t gpuMemoryBytes = 0;
};

}
