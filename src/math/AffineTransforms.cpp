#include "math/AffineTransforms.h"

#include <cmath>
#include <stdexcept>

namespace cg::transform {
namespace {

/// When the rotation axis has |w.x| below this, the world x axis is far enough from it to serve
/// as the helper vector that completes the orthonormal frame; otherwise the y axis is used.
constexpr double kHelperAxisThreshold = 0.9;

/// Linear matrix whose columns are the given vectors (the frame-to-world change of basis).
Matrix4 fromColumns(const Vec3d& u, const Vec3d& v, const Vec3d& w) {
    return Matrix4{{{{u.x, v.x, w.x, 0}, {u.y, v.y, w.y, 0}, {u.z, v.z, w.z, 0}, {0, 0, 0, 1}}}};
}

/// Linear matrix whose rows are the given vectors (the world-to-frame change of basis).
Matrix4 fromRows(const Vec3d& u, const Vec3d& v, const Vec3d& w) {
    return Matrix4{{{{u.x, u.y, u.z, 0}, {v.x, v.y, v.z, 0}, {w.x, w.y, w.z, 0}, {0, 0, 0, 1}}}};
}

/// Conjugates `linear` so that it acts around `pivot` instead of the origin.
Matrix4 aroundPivot(const Matrix4& linear, const Point3f& pivot) {
    return translation(pivot.toVector()) * linear * translation(-pivot.toVector());
}

} // namespace

Matrix4 translation(const Vec3f& offset) {
    Matrix4 m;
    m(0, 3) = offset.x;
    m(1, 3) = offset.y;
    m(2, 3) = offset.z;
    return m;
}

Matrix4 scaling(const Vec3d& factors) {
    Matrix4 m;
    m(0, 0) = factors.x;
    m(1, 1) = factors.y;
    m(2, 2) = factors.z;
    return m;
}

Matrix4 scaling(const Vec3d& factors, const Point3f& fixedPoint) {
    return aroundPivot(scaling(factors), fixedPoint);
}

Matrix4 rotation(Axis axis, Degrees angle) {
    const double radians = angle.radians<double>();
    const double c = std::cos(radians);
    const double s = std::sin(radians);
    Matrix4 m;
    switch (axis) {
    case Axis::X: // y' = y c - z s ; z' = y s + z c
        m(1, 1) = c;
        m(1, 2) = -s;
        m(2, 1) = s;
        m(2, 2) = c;
        break;
    case Axis::Y: // z' = z c - x s ; x' = z s + x c
        m(0, 0) = c;
        m(0, 2) = s;
        m(2, 0) = -s;
        m(2, 2) = c;
        break;
    case Axis::Z: // x' = x c - y s ; y' = x s + y c
        m(0, 0) = c;
        m(0, 1) = -s;
        m(1, 0) = s;
        m(1, 1) = c;
        break;
    }
    return m;
}

Matrix4 rotation(Axis axis, Degrees angle, const Point3f& pivot) {
    return aroundPivot(rotation(axis, angle), pivot);
}

Matrix4 rotationAboutLine(const Point3f& p1, const Point3f& p2, Degrees angle) {
    const auto direction = Vec3d(p2 - p1).tryNormalized();
    if (!direction) {
        throw std::invalid_argument("rotation axis is degenerate (P1 = P2)");
    }
    const Vec3d w = *direction;
    const Vec3d helper = std::fabs(w.x) < kHelperAxisThreshold ? Vec3d{1, 0, 0} : Vec3d{0, 1, 0};
    const Vec3d u = helper.cross(w).normalized();
    const Vec3d v = w.cross(u);
    // Steps 1..5 of the slides: move P1 to the origin, align the line with z, rotate around z,
    // undo the alignment, move back.
    return translation(p1.toVector()) * fromColumns(u, v, w) * rotation(Axis::Z, angle) *
           fromRows(u, v, w) * translation(-p1.toVector());
}

Matrix4 shear(Axis displaced, Axis source, Degrees angle, const Point3f& pivot) {
    if (displaced == source) {
        throw std::invalid_argument("shear needs two different axes");
    }
    Matrix4 m;
    m(index(displaced), index(source)) = std::tan(angle.radians<double>());
    return aroundPivot(m, pivot);
}

Matrix4 reflection(const Point3f& pointOnPlane, const Vec3f& normal) {
    const auto unit = Vec3d(normal).tryNormalized();
    if (!unit) {
        throw std::invalid_argument("mirror plane normal is zero");
    }
    const Vec3d n = *unit;
    const double components[3] = {n.x, n.y, n.z};
    Matrix4 m;
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            m(i, j) = (i == j ? 1.0 : 0.0) - 2.0 * components[i] * components[j];
        }
    }
    return aroundPivot(m, pointOnPlane);
}

} // namespace cg::transform
