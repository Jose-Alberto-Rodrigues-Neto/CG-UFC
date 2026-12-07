#pragma once

#include "geometry/AxialBody.h"
#include "geometry/Shape.h"

namespace cg {

/// Right circular cone with an arbitrary axis; the apex is V = C + H d and
/// cos^2(theta) = H^2 / (H^2 + R^2).
///   Lateral surface: ((V - P).d)^2 = |V - P|^2 cos^2(theta), with 0 <= (P - C).d <= H.
///   Base (optional): disk at C with normal -d.
class Cone final : public Shape {
public:
    Cone(const Point3f& base, const Vec3f& axis, float radius, float height, bool capped);

    [[nodiscard]] std::optional<SurfaceHit> intersect(const Ray& ray,
                                                      Interval range) const override;
    [[nodiscard]] std::optional<Aabb> bounds() const override;
    void transform(const Matrix4& m) override { body_.transform(m, kindName()); }
    [[nodiscard]] std::string_view kindName() const override { return "cone"; }

    [[nodiscard]] Point3f apex() const { return body_.top(); }
    [[nodiscard]] const AxialBody& body() const { return body_; }

private:
    AxialBody body_;
};

} // namespace cg
