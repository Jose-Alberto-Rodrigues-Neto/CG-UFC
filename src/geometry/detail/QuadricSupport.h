#pragma once

#include <cmath>
#include <limits>
#include <optional>
#include <string_view>

#include "geometry/Shape.h"

/// Building blocks shared by the cylinder, the cone and the triangle mesh. Their intersection
/// math runs in double precision: with coordinates of the order of 100, float loses too many
/// digits in the discriminant.
namespace cg::detail {

/// Coefficients (quadratic `a`, ray-axis cosine) below this are treated as zero: the ray is
/// parallel to the surface or to the cap plane.
inline constexpr double kNegligibleCoefficient = 1e-12;

/// The ray converted to double precision once.
struct RayD {
    Point3d origin;
    Vec3d direction;

    explicit RayD(const Ray& ray) : origin(ray.origin), direction(ray.direction) {}
    [[nodiscard]] Point3d at(double t) const { return origin + direction * t; }
};

/// Keeps the nearest candidate root accepted by the interval, with its normal.
class NearestCandidate {
public:
    explicit NearestCandidate(Interval range) : range_(range) {}

    void offer(double t, const Vec3d& normal) {
        if (range_.contains(t) && t < t_) {
            t_ = t;
            normal_ = normal;
        }
    }

    /// The accepted hit in float precision, with the normal turned against the ray.
    [[nodiscard]] std::optional<SurfaceHit> toHit(const Ray& ray) const {
        if (!std::isfinite(t_)) {
            return std::nullopt;
        }
        const auto t = static_cast<float>(t_);
        const Vec3d normal = facingAgainst(normal_, Vec3d(ray.direction));
        return SurfaceHit{t, ray.at(t), Vec3f(normal)};
    }

private:
    Interval range_;
    double t_ = std::numeric_limits<double>::infinity();
    Vec3d normal_;
};

/// Parameter where the ray meets the disk of radius `radius` centered at `center`, lying in the
/// plane perpendicular to the unit `axis`; nullopt when it misses or runs parallel to the plane.
[[nodiscard]] inline std::optional<double> intersectDisk(const RayD& ray, const Point3d& center,
                                                         const Vec3d& axis, double radius) {
    const double cosine = ray.direction.dot(axis);
    if (std::fabs(cosine) <= kNegligibleCoefficient) {
        return std::nullopt;
    }
    const double t = (center - ray.origin).dot(axis) / cosine;
    const Vec3d offset = ray.at(t) - center;
    if (offset.dot(offset) > radius * radius) {
        return std::nullopt;
    }
    return t;
}

/// Scale factor of a similarity; throws UnsupportedTransform naming the shape otherwise.
[[nodiscard]] inline double requireSimilarity(const Matrix4& m, std::string_view kind) {
    const auto scale = m.similarityScale();
    if (!scale) {
        throw UnsupportedTransform(std::string(kind) +
                                   ": shear or non-uniform scale would change its kind "
                                   "(use a mesh instead)");
    }
    return *scale;
}

} // namespace cg::detail
