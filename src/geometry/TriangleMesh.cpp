#include "geometry/TriangleMesh.h"

#include <stdexcept>

#include "geometry/detail/QuadricSupport.h"

namespace cg {
namespace {

/// |det| below this means the ray is parallel to the triangle's plane.
constexpr double kParallelDeterminant = 1e-12;
/// Barycentric slack so that rays hitting a shared edge are not lost between two triangles.
constexpr double kEdgeTolerance = 1e-9;

struct TriangleHit {
    double t;
    Vec3d normal;
};

/// Moller-Trumbore ray-triangle test.
std::optional<TriangleHit> intersectTriangle(const detail::RayD& ray, const Point3d& v0,
                                             const Point3d& v1, const Point3d& v2) {
    const Vec3d e1 = v1 - v0;
    const Vec3d e2 = v2 - v0;
    const Vec3d p = ray.direction.cross(e2);
    const double det = e1.dot(p);
    if (std::fabs(det) < kParallelDeterminant) {
        return std::nullopt;
    }
    const double inverseDet = 1.0 / det;
    const Vec3d s = ray.origin - v0;
    const double u = s.dot(p) * inverseDet;
    if (u < -kEdgeTolerance || u > 1.0 + kEdgeTolerance) {
        return std::nullopt;
    }
    const Vec3d q = s.cross(e1);
    const double v = ray.direction.dot(q) * inverseDet;
    if (v < -kEdgeTolerance || u + v > 1.0 + kEdgeTolerance) {
        return std::nullopt;
    }
    return TriangleHit{e2.dot(q) * inverseDet, e1.cross(e2).normalized()};
}

} // namespace

TriangleMesh::TriangleMesh(std::vector<Point3f> vertices, std::vector<Triangle> triangles)
    : vertices_(std::move(vertices)), triangles_(std::move(triangles)) {
    if (vertices_.empty() || triangles_.empty()) {
        throw std::invalid_argument("mesh: no vertices or no triangles");
    }
    for (const Triangle& triangle : triangles_) {
        for (const int index : triangle) {
            if (index < 0 || index >= std::ssize(vertices_)) {
                throw std::invalid_argument("mesh: vertex index out of range");
            }
        }
    }
    bounds_ = Aabb::enclosing(vertices_);
}

std::optional<SurfaceHit> TriangleMesh::intersect(const Ray& ray, Interval range) const {
    const detail::RayD r(ray);
    if (!bounds_.isHitBy(r.origin, r.direction, range)) {
        return std::nullopt;
    }
    detail::NearestCandidate nearest(range);
    for (const Triangle& triangle : triangles_) {
        const auto hit =
            intersectTriangle(r, Point3d(vertices_[triangle[0]]), Point3d(vertices_[triangle[1]]),
                              Point3d(vertices_[triangle[2]]));
        if (hit) {
            nearest.offer(hit->t, hit->normal);
        }
    }
    return nearest.toHit(ray);
}

void TriangleMesh::transform(const Matrix4& m) {
    for (Point3f& vertex : vertices_) {
        vertex = m.transform(vertex);
    }
    bounds_ = Aabb::enclosing(vertices_);
}

} // namespace cg
