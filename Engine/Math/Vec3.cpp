#include "Engine/Math/Vec3.h"
#include <cmath>

namespace aza {
Vec3 Vec3::operator+(const Vec3& rhs) const noexcept {
    return {x + rhs.x, y + rhs.y, z + rhs.z};
}
Vec3 Vec3::operator-(const Vec3& rhs) const noexcept {
    return {x - rhs.x, y - rhs.y, z - rhs.z};
}
Vec3 Vec3::operator*(float scalar) const noexcept {
    return {x * scalar, y * scalar, z * scalar};
}
float Vec3::Length() const noexcept {
    return std::sqrt(x*x + y*y + z*z);
}
Vec3 Vec3::Normalized() const noexcept {
    const float length = Length();
    return length > 0.000001f ? (*this) * (1.0f / length) : Vec3{};
}
}
