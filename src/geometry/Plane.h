#pragma once

#include "geometry/Shape.h"

namespace cg {

/// Infinite plane through `point` with normal `normal`, visible from both sides.
class Plane final : public Shape {
public:
    /// Throws std::invalid_argument for a zero normal.
    Plane(const Point3f& point, const Vec3f& normal);

    [[nodiscard]] std::optional<SurfaceHit> intersect(const Ray& ray,
                                                      Interval range) const override;
    /// Unbounded: always nullopt.
    [[nodiscard]] std::optional<Aabb> bounds() const override { return std::nullopt; }
    /// Any affine map: the point moves and the normal follows the inverse transpose.
    void transform(const Matrix4& m) override;
    [[nodiscard]] std::string_view kindName() const override { return "plane"; }

private:
    Point3f point_;
    Vec3f normal_;
};

} // namespace cg
