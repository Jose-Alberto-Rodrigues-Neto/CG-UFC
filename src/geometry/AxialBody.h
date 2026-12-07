#pragma once

#include <string_view>

#include "math/Matrix4.h"
#include "math/Vec3.h"

namespace cg {

/// Parameters shared by right circular cylinders and cones (notation of the course):
/// C = center of the base, d = unit axis direction, R = base radius, H = height, and whether the
/// flat ends are closed by disks.
struct AxialBody {
    Point3f base;
    Vec3f axis;
    float radius;
    float height;
    bool capped;

    /// Normalizes the axis and validates the dimensions; `kind` names the shape in errors.
    /// Throws std::invalid_argument for a zero axis or a non-positive radius or height.
    AxialBody(const Point3f& baseCenter, const Vec3f& axisDirection, float baseRadius, float length,
              bool closed, std::string_view kind);

    /// Center of the far end, `C + H d`.
    [[nodiscard]] Point3f top() const { return base + axis * height; }

    /// Applies a similarity; throws UnsupportedTransform for any other affine map.
    void transform(const Matrix4& m, std::string_view kind);
};

} // namespace cg
