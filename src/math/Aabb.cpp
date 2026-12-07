#include "math/Aabb.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace cg {
namespace {

/// Relative padding of the slab test, scaled by the magnitude of the box coordinates.
constexpr double kSlabRelativePadding = 1e-6;
/// Direction components below this are treated as parallel to the slab.
constexpr double kParallelComponent = 1e-15;

constexpr std::size_t kDimensions = 3;

} // namespace

Aabb Aabb::enclosing(std::span<const Point3f> points) {
    if (points.empty()) {
        throw std::invalid_argument("bounding box of an empty point set");
    }
    Aabb box{points.front(), points.front()};
    for (const Point3f& p : points) {
        box = box.including(p);
    }
    return box;
}

Aabb Aabb::ofDisk(const Point3f& center, const Vec3f& n, float radius) {
    const auto halfExtent = [radius](float component) {
        return radius * std::sqrt(std::max(0.0f, 1.0f - component * component));
    };
    const Vec3f extent{halfExtent(n.x), halfExtent(n.y), halfExtent(n.z)};
    return {center - extent, center + extent};
}

Aabb Aabb::merged(const Aabb& other) const {
    return {componentMin(min, other.min), componentMax(max, other.max)};
}

Aabb Aabb::including(const Point3f& p) const {
    return {componentMin(min, p), componentMax(max, p)};
}

bool Aabb::isHitBy(const Point3d& origin, const Vec3d& direction, Interval range) const {
    double tMin = range.min;
    double tMax = range.max;
    for (std::size_t axis = 0; axis < kDimensions; ++axis) {
        const double lo = min[axis];
        const double hi = max[axis];
        const double o = origin[axis];
        const double d = direction[axis];
        const double pad = kSlabRelativePadding * (1.0 + std::fabs(lo) + std::fabs(hi));
        if (std::fabs(d) < kParallelComponent) {
            if (o < lo - pad || o > hi + pad) {
                return false;
            }
            continue;
        }
        double t0 = (lo - pad - o) / d;
        double t1 = (hi + pad - o) / d;
        if (t0 > t1) {
            std::swap(t0, t1);
        }
        tMin = std::max(tMin, t0);
        tMax = std::min(tMax, t1);
        if (tMin > tMax) {
            return false;
        }
    }
    return true;
}

} // namespace cg
