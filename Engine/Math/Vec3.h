#pragma once

namespace aza {
struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;

    Vec3 operator+(const Vec3& rhs) const noexcept;
    Vec3 operator-(const Vec3& rhs) const noexcept;
    Vec3 operator*(float scalar) const noexcept;
    float Length() const noexcept;
    Vec3 Normalized() const noexcept;
};
}
