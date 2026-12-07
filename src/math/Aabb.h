#pragma once

#include <span>

#include "math/Ray.h"
#include "math/Vec3.h"

namespace cg {

/// Axis-aligned bounding box `[min, max]`.
struct Aabb {
    Point3f min;
    Point3f max;

    /// Smallest box containing all the points (at least one point is required).
    [[nodiscard]] static Aabb enclosing(std::span<const Point3f> points);

    /// Exact box of a disk with the given center, unit normal and radius: along axis i the disk
    /// extends `radius * sqrt(1 - n_i^2)` to each side of the center.
    [[nodiscard]] static Aabb ofDisk(const Point3f& center, const Vec3f& unitNormal, float radius);

    [[nodiscard]] Aabb merged(const Aabb& other) const;
    [[nodiscard]] Aabb including(const Point3f& p) const;
    [[nodiscard]] Point3f center() const { return midpoint(min, max); }

    /// Slab test, in double precision, for the ray `origin + t direction` with t in `range`.
    /// The box is padded by a tiny relative margin so that rays grazing a face still reach the
    /// exact per-primitive test.
    [[nodiscard]] bool isHitBy(const Point3d& origin, const Vec3d& direction, Interval range) const;
};

} // namespace cg
