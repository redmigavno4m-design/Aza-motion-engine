#pragma once
#include <cstdint>

namespace aza {

enum class WeatherType : uint8_t {
    Clear, Cloudy, Rain, Storm, Fog, Snow
};

enum class TimeOfDay : uint8_t {
    Morning, GoldenHour, Sunset, Night
};

struct WorldState {
    double time = 0.0;
    float deltaTime = 0.016f;

    float sunElevation = 0.12f;
    float sunAzimuth = 0.0f;

    float windSpeed = 5.0f;
    float windDirection = 0.0f;

    float cloudCoverage = 0.45f;
    float cloudDensity = 0.5f;

    float humidity = 0.55f;
    float temperature = 18.0f;

    float rainIntensity = 0.0f;
    float fogDensity = 0.0f;

    float oceanWindInfluence = 1.0f;

    WeatherType weather = WeatherType::Clear;
    TimeOfDay timeOfDay = TimeOfDay::GoldenHour;
};

}
