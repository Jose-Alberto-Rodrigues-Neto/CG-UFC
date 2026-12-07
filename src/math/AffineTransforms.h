#pragma once

#include "math/Angle.h"
#include "math/Axis.h"
#include "math/Matrix4.h"
#include "math/Vec3.h"

/// Factories for the affine transformations of the course (chapter 4 of the slides). Each one
/// returns a Matrix4; composition is matrix multiplication (`A * B` applies B first).
namespace cg::transform {

[[nodiscard]] Matrix4 translation(const Vec3f& offset);

[[nodiscard]] Matrix4 scaling(const Vec3d& factors);
/// Scaling that keeps `fixedPoint` in place: `T(f) S T(-f)`.
[[nodiscard]] Matrix4 scaling(const Vec3d& factors, const Point3f& fixedPoint);

/// Rotation by `angle` around a world axis through the origin (right-hand rule).
[[nodiscard]] Matrix4 rotation(Axis axis, Degrees angle);
/// Rotation around the line parallel to `axis` that passes through `pivot`.
[[nodiscard]] Matrix4 rotation(Axis axis, Degrees angle, const Point3f& pivot);

/// Rotation around the arbitrary line P1 -> P2 by change of coordinate system (section 4.8.4):
/// `T(P1) B Rz(angle) B^T T(-P1)`, where B = [u v w] is an orthonormal frame with w along the line.
/// Throws std::invalid_argument when P1 == P2.
[[nodiscard]] Matrix4 rotationAboutLine(const Point3f& p1, const Point3f& p2, Degrees angle);

/// Shear (section 4.7.4) around `pivot`: coordinate `displaced` moves by `tan(angle)` times
/// coordinate `source`. Example: displaced = x, source = y gives x' = x + tan(angle) y
/// (the "xy plane, x direction" shear). Throws std::invalid_argument when the axes coincide.
[[nodiscard]] Matrix4 shear(Axis displaced, Axis source, Degrees angle, const Point3f& pivot);

/// Reflection across the plane through `pointOnPlane` with normal `normal` (section 4.7.5):
/// `T(P0) (I - 2 n n^T) T(-P0)`. Throws std::invalid_argument for a zero normal.
[[nodiscard]] Matrix4 reflection(const Point3f& pointOnPlane, const Vec3f& normal);

} // namespace cg::transform
