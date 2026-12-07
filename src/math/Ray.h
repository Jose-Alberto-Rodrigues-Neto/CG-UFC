#pragma once

#include <limits>

#include "math/Vec3.h"

namespace cg {

/// A half-line `origin + t * direction`. The direction is normalized on construction, so `t` is
/// the Euclidean distance from the origin.
struct Ray {
    Point3f origin;
    Vec3f direction;

    Ray(const Point3f& origin_, const Vec3f& direction_)
        : origin(origin_), direction(direction_.normalized()) {}

    [[nodiscard]] Point3f at(float t) const { return origin + direction * t; }
};

/// Closed range of accepted ray parameters `[min, max]`.
struct Interval {
    float min = 0.0f;
    float max = std::numeric_limits<float>::infinity();

    /// Works for float and double parameters; the bounds are promoted, never rounded.
    template <typename T>
    [[nodiscard]] constexpr bool contains(T t) const {
        return t >= min && t <= max;
    }
};

} // namespace cg
