#pragma once

#include "geometry/AxialBody.h"
#include "geometry/Shape.h"

namespace cg {

/// Right circular cylinder with an arbitrary axis.
///   Lateral surface: |(P - C) - ((P - C).d) d|^2 = R^2, with 0 <= (P - C).d <= H.
///   Caps (optional): disks at C (normal -d) and at C + H d (normal +d).
class Cylinder final : public Shape {
public:
    Cylinder(const Point3f& base, const Vec3f& axis, float radius, float height, bool capped);

    [[nodiscard]] std::optional<SurfaceHit> intersect(const Ray& ray,
                                                      Interval range) const override;
    [[nodiscard]] std::optional<Aabb> bounds() const override;
    void transform(const Matrix4& m) override { body_.transform(m, kindName()); }
    [[nodiscard]] std::string_view kindName() const override { return "cylinder"; }

    [[nodiscard]] const AxialBody& body() const { return body_; }

private:
    AxialBody body_;
};

} // namespace cg
