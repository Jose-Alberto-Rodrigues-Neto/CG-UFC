#include "geometry/Plane.h"

#include <cmath>

namespace cg {
namespace {
/// |d.n| below this means the ray runs parallel to the plane.
constexpr float kParallelCosine = 1e-6f;
} // namespace

Plane::Plane(const Point3f& point, const Vec3f& normal) : point_(point) {
    const auto unit = normal.tryNormalized();
    if (!unit) {
        throw std::invalid_argument("plane: normal is zero");
    }
    normal_ = *unit;
}

std::optional<SurfaceHit> Plane::intersect(const Ray& ray, Interval range) const {
    // (O + t d - P0).n = 0  ->  t = (P0 - O).n / (d.n)
    const float cosine = ray.direction.dot(normal_);
    if (std::fabs(cosine) < kParallelCosine) {
        return std::nullopt;
    }
    const float t = (point_ - ray.origin).dot(normal_) / cosine;
    if (!range.contains(t)) {
        return std::nullopt;
    }
    return SurfaceHit{t, ray.at(t), cosine < 0.0f ? normal_ : -normal_};
}

void Plane::transform(const Matrix4& m) {
    point_ = m.transform(point_);
    normal_ = m.transformNormal(normal_);
}

} // namespace cg
