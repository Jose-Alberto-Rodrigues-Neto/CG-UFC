#pragma once

#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

#include "math/Aabb.h"
#include "math/Matrix4.h"
#include "math/Ray.h"
#include "math/Vec3.h"

namespace cg {

/// Where a ray meets a surface. The normal is unit length. Surfaces that can be seen from both
/// sides (plane, cylinder, cone, mesh) turn it against the ray; the sphere returns the outward
/// normal.
struct SurfaceHit {
    float t = 0.0f;
    Point3f point;
    Vec3f normal;
};

/// Thrown when a shape cannot represent the transformed geometry (for example, shearing a
/// sphere would produce an ellipsoid).
class UnsupportedTransform : public std::domain_error {
public:
    explicit UnsupportedTransform(const std::string& what) : std::domain_error(what) {}
};

/// Pure geometry: it knows how to intersect rays and how to move, but nothing about appearance.
class Shape {
public:
    virtual ~Shape() = default;

    /// Nearest intersection with t inside `range`, if any.
    [[nodiscard]] virtual std::optional<SurfaceHit> intersect(const Ray& ray,
                                                              Interval range) const = 0;

    /// Axis-aligned bounding box, or nullopt for unbounded shapes (the infinite plane).
    [[nodiscard]] virtual std::optional<Aabb> bounds() const = 0;

    /// Applies an affine transformation to the defining data (center, axis, vertices...).
    /// Quadrics accept only similarities; throws UnsupportedTransform otherwise.
    virtual void transform(const Matrix4& m) = 0;

    /// Human-readable kind ("sphere", "cylinder", ...), shown by the pick.
    [[nodiscard]] virtual std::string_view kindName() const = 0;

protected:
    Shape() = default;
    Shape(const Shape&) = default;
    Shape& operator=(const Shape&) = default;
};

} // namespace cg
