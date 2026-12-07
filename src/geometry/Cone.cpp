#include "geometry/Cone.h"

#include "geometry/detail/QuadricSupport.h"
#include "math/Quadratic.h"

namespace cg {

using detail::NearestCandidate;
using detail::RayD;

Cone::Cone(const Point3f& base, const Vec3f& axis, float radius, float height, bool capped)
    : body_(base, axis, radius, height, capped, "cone") {}

std::optional<SurfaceHit> Cone::intersect(const Ray& ray, Interval range) const {
    const RayD r(ray);
    const Point3d base(body_.base);
    const Vec3d d(body_.axis);
    const double radius = body_.radius;
    const double height = body_.height;
    const Point3d apex = base + d * height;
    const double cos2 = height * height / (height * height + radius * radius);
    NearestCandidate nearest(range);

    // Accepts a root of the infinite double cone if it lies on the finite nappe.
    const auto offerLateral = [&](double t) {
        const Point3d p = r.at(t);
        const double h = (p - base).dot(d); // rejects the mirrored "shadow" nappe
        if (h < 0.0 || h > height) {
            return;
        }
        const Vec3d fromApex = p - apex;
        // Gradient of the implicit equation; at the apex itself it vanishes and the axis is used.
        nearest.offer(t, (fromApex * cos2 - d * fromApex.dot(d)).normalizedOr(d));
    };

    // Lateral surface. With v = V - O, substituting P(t) gives a t^2 + 2 b t + c = 0:
    //   a = (dr.d)^2 - cos2 (dr.dr),  b = (v.dr) cos2 - (v.d)(dr.d),  c = (v.d)^2 - (v.v) cos2.
    const Vec3d v = apex - r.origin;
    const double directionAlongAxis = r.direction.dot(d);
    const double apexAlongAxis = v.dot(d);
    const double a = directionAlongAxis * directionAlongAxis - cos2 * r.direction.dot(r.direction);
    const double b = v.dot(r.direction) * cos2 - apexAlongAxis * directionAlongAxis;
    const double c = apexAlongAxis * apexAlongAxis - v.dot(v) * cos2;
    if (std::fabs(a) > detail::kNegligibleCoefficient) {
        if (const auto roots = solveQuadraticHalfB(a, b, c)) {
            offerLateral((*roots)[0]);
            offerLateral((*roots)[1]);
        }
    } else if (std::fabs(b) > detail::kNegligibleCoefficient) {
        offerLateral(-c / (2.0 * b)); // ray parallel to a generatrix: the equation is linear
    }

    if (body_.capped) {
        if (const auto t = detail::intersectDisk(r, base, d, radius)) {
            nearest.offer(*t, -d);
        }
    }
    return nearest.toHit(ray);
}

std::optional<Aabb> Cone::bounds() const {
    return Aabb::ofDisk(body_.base, body_.axis, body_.radius).including(apex());
}

} // namespace cg
