#include "geometry/Cylinder.h"

#include "geometry/detail/QuadricSupport.h"
#include "math/Quadratic.h"

namespace cg {

using detail::NearestCandidate;
using detail::RayD;

Cylinder::Cylinder(const Point3f& base, const Vec3f& axis, float radius, float height, bool capped)
    : body_(base, axis, radius, height, capped, "cylinder") {}

std::optional<SurfaceHit> Cylinder::intersect(const Ray& ray, Interval range) const {
    const RayD r(ray);
    const Point3d base(body_.base);
    const Vec3d d(body_.axis);
    const double radius = body_.radius;
    const double height = body_.height;
    NearestCandidate nearest(range);

    // Lateral surface. With w = O - C, substituting P(t) gives a t^2 + 2 b t + c = 0:
    //   a = dr.dr - (dr.d)^2,  b = w.dr - (w.d)(dr.d),  c = w.w - (w.d)^2 - R^2.
    const Vec3d w = r.origin - base;
    const double directionAlongAxis = r.direction.dot(d);
    const double offsetAlongAxis = w.dot(d);
    const double a = r.direction.dot(r.direction) - directionAlongAxis * directionAlongAxis;
    const double b = w.dot(r.direction) - offsetAlongAxis * directionAlongAxis;
    const double c = w.dot(w) - offsetAlongAxis * offsetAlongAxis - radius * radius;
    if (std::fabs(a) > detail::kNegligibleCoefficient) {
        if (const auto roots = solveQuadraticHalfB(a, b, c)) {
            for (const double t : *roots) {
                const Vec3d fromBase = r.at(t) - base;
                const double h = fromBase.dot(d);
                if (h >= 0.0 && h <= height) {
                    nearest.offer(t, (fromBase - d * fromBase.dot(d)).normalized());
                }
            }
        }
    }

    if (body_.capped) {
        const Point3d top = base + d * height;
        if (const auto t = detail::intersectDisk(r, base, d, radius)) {
            nearest.offer(*t, -d);
        }
        if (const auto t = detail::intersectDisk(r, top, d, radius)) {
            nearest.offer(*t, d);
        }
    }
    return nearest.toHit(ray);
}

std::optional<Aabb> Cylinder::bounds() const {
    return Aabb::ofDisk(body_.base, body_.axis, body_.radius)
        .merged(Aabb::ofDisk(body_.top(), body_.axis, body_.radius));
}

} // namespace cg
