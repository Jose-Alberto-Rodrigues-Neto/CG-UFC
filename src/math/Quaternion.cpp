#include "math/Quaternion.h"

#include <cmath>
#include <stdexcept>

#include "math/AffineTransforms.h"

namespace cg {

Quaternion Quaternion::fromAxisAngle(const Vec3f& axis, Degrees angle) {
    const auto unit = Vec3d(axis).tryNormalized();
    if (!unit) {
        throw std::invalid_argument("quaternion rotation axis is zero");
    }
    const double halfAngle = angle.radians<double>() / 2.0;
    const double s = std::sin(halfAngle);
    return {std::cos(halfAngle), unit->x * s, unit->y * s, unit->z * s};
}

Quaternion Quaternion::operator*(const Quaternion& q) const {
    // (w1 + v1)(w2 + v2) = w1 w2 - v1.v2 + w1 v2 + w2 v1 + v1 x v2
    return {w * q.w - x * q.x - y * q.y - z * q.z, w * q.x + x * q.w + y * q.z - z * q.y,
            w * q.y - x * q.z + y * q.w + z * q.x, w * q.z + x * q.y - y * q.x + z * q.w};
}

double Quaternion::norm() const {
    return std::sqrt(w * w + x * x + y * y + z * z);
}

Vec3f Quaternion::rotate(const Vec3f& v) const {
    const Quaternion pure(0, v.x, v.y, v.z);
    const Quaternion rotated = (*this) * pure * conjugate();
    return Vec3f(Vec3d{rotated.x, rotated.y, rotated.z});
}

Matrix4 Quaternion::toMatrix() const {
    Matrix4 m;
    m(0, 0) = 1 - 2 * (y * y + z * z);
    m(0, 1) = 2 * (x * y - w * z);
    m(0, 2) = 2 * (x * z + w * y);
    m(1, 0) = 2 * (x * y + w * z);
    m(1, 1) = 1 - 2 * (x * x + z * z);
    m(1, 2) = 2 * (y * z - w * x);
    m(2, 0) = 2 * (x * z - w * y);
    m(2, 1) = 2 * (y * z + w * x);
    m(2, 2) = 1 - 2 * (x * x + y * y);
    return m;
}

namespace transform {
Matrix4 rotationAboutLineQuaternion(const Point3f& p1, const Point3f& p2, Degrees angle) {
    const Quaternion q = Quaternion::fromAxisAngle(p2 - p1, angle);
    return translation(p1.toVector()) * q.toMatrix() * translation(-p1.toVector());
}
} // namespace transform

} // namespace cg
