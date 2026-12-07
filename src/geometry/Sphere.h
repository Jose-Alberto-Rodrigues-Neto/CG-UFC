#pragma once

#include "geometry/Shape.h"

namespace cg {

/// Sphere `|P - C|^2 = R^2`.
class Sphere final : public Shape {
public:
    /// Throws std::invalid_argument when the radius is not positive.
    Sphere(const Point3f& center, float radius);

    [[nodiscard]] std::optional<SurfaceHit> intersect(const Ray& ray,
                                                      Interval range) const override;
    [[nodiscard]] std::optional<Aabb> bounds() const override;
    void transform(const Matrix4& m) override;
    [[nodiscard]] std::string_view kindName() const override { return "sphere"; }

    [[nodiscard]] const Point3f& center() const { return center_; }
    [[nodiscard]] float radius() const { return radius_; }

private:
    Point3f center_;
    float radius_;
};

} // namespace cg
