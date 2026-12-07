#pragma once

#include "math/Angle.h"
#include "math/Matrix4.h"
#include "math/Vec3.h"

namespace cg {

/// Quaternion `w + x i + y j + z k` (section 4.11 of the slides).
///
/// A rotation by angle theta around the unit axis u is `q = cos(theta/2) + u sin(theta/2)`,
/// applied as `v' = q v q*`. (The slides write `Q = cos(phi) + u sin(phi)`, which rotates 2 phi.)
class Quaternion {
public:
    double w = 1, x = 0, y = 0, z = 0;

    constexpr Quaternion() = default;
    constexpr Quaternion(double w_, double x_, double y_, double z_) : w(w_), x(x_), y(y_), z(z_) {}

    /// Unit quaternion of the rotation by `angle` around `axis`.
    /// Throws std::invalid_argument for a zero axis.
    [[nodiscard]] static Quaternion fromAxisAngle(const Vec3f& axis, Degrees angle);

    /// Hamilton product.
    [[nodiscard]] Quaternion operator*(const Quaternion& q) const;
    [[nodiscard]] constexpr Quaternion conjugate() const { return {w, -x, -y, -z}; }
    [[nodiscard]] double norm() const;

    /// `q v q*` for a unit quaternion.
    [[nodiscard]] Vec3f rotate(const Vec3f& v) const;
    /// The 3x3 rotation matrix equivalent to `q v q*` (unit quaternion).
    [[nodiscard]] Matrix4 toMatrix() const;
};

namespace transform {
/// Rotation around the arbitrary line P1 -> P2 using a quaternion: `T(P1) R(q) T(-P1)`.
[[nodiscard]] Matrix4 rotationAboutLineQuaternion(const Point3f& p1, const Point3f& p2,
                                                  Degrees angle);
} // namespace transform

} // namespace cg
