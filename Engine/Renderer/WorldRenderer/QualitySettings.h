#pragma once

#include "../RHI/RenderTypes.h"

namespace aza {

enum class QualityPreset {
    Low,
    Medium,
    High,
    Ultra
};

class QualitySettings {
public:
    static RenderQuality get(QualityPreset preset) {
        RenderQuality q;

        switch (preset) {
        case QualityPreset::Low:
            q.atmosphereSamples = 8;
            q.cloudSamples = 12;
            q.shadowSamples = 2;
            q.renderScale = 0.65f;
            q.atmosphereScale = 0.35f;
            q.reflectionScale = 0.25f;
            q.volumetricClouds = false;
            q.oceanReflections = false;
            q.bloom = false;
            break;

        case QualityPreset::Medium:
            q.atmosphereSamples = 12;
            q.cloudSamples = 24;
            q.shadowSamples = 4;
            q.renderScale = 0.8f;
            q.atmosphereScale = 0.5f;
            q.reflectionScale = 0.5f;
            break;

        case QualityPreset::High:
            q.atmosphereSamples = 24;
            q.cloudSamples = 48;
            q.shadowSamples = 8;
            q.renderScale = 1.0f;
            q.atmosphereScale = 0.75f;
            q.reflectionScale = 0.75f;
            break;

        case QualityPreset::Ultra:
            q.atmosphereSamples = 48;
            q.cloudSamples = 96;
            q.shadowSamples = 16;
            q.renderScale = 1.0f;
            q.atmosphereScale = 1.0f;
            q.reflectionScale = 1.0f;
            q.temporalAA = true;
            break;
        }

        return q;
    }
};

}
