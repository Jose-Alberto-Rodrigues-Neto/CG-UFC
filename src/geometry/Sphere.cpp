#include "geometry/Sphere.h"

#include "geometry/detail/QuadricSupport.h"
#include "math/Quadratic.h"

namespace cg {

Sphere::Sphere(const Point3f& center, float radius) : center_(center), radius_(radius) {
    if (!(radius > 0.0f)) {
        throw std::invalid_argument("sphere: radius must be positive");
    }
}

std::optional<SurfaceHit> Sphere::intersect(const Ray& ray, Interval range) const {
    // |O + t d - C|^2 = R^2  ->  a t^2 + 2 b t + c = 0 with
    // a = d.d, b = (O - C).d, c = |O - C|^2 - R^2.
    const Vec3f oc = ray.origin - center_;
    const float a = ray.direction.dot(ray.direction);
    const float halfB = oc.dot(ray.direction);
    const float c = oc.dot(oc) - radius_ * radius_;
    const auto roots = solveQuadraticHalfB(a, halfB, c);
    if (!roots) {
        return std::nullopt;
    }
    // a > 0, so the first root is the nearer one.
    for (const float t : *roots) {
        if (range.contains(t)) {
            const Point3f point = ray.at(t);
            return SurfaceHit{t, point, (point - center_) / radius_};
        }
    }
    return std::nullopt;
}

std::optional<Aabb> Sphere::bounds() const {
    const Vec3f extent{radius_, radius_, radius_};
    return Aabb{center_ - extent, center_ + extent};
}

void Sphere::transform(const Matrix4& m) {
    const double scale = detail::requireSimilarity(m, kindName());
    center_ = m.transform(center_);
    radius_ = static_cast<float>(radius_ * scale);
}

} // namespace cg
