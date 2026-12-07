#pragma once

#include <array>
#include <optional>

#include "math/Vec3.h"

namespace cg {

/// 4x4 matrix in homogeneous coordinates, stored in double precision.
///
/// Convention: points are column vectors, `P' = M P`, so `A * B` applies B first and then A.
/// Only affine matrices (last row 0 0 0 1) are produced by this project, which lets points keep
/// w = 1 and vectors keep w = 0 without a perspective division.
class Matrix4 {
public:
    using Rows = std::array<std::array<double, 4>, 4>;

    /// The identity.
    constexpr Matrix4() : rows_{{{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}}} {}
    constexpr explicit Matrix4(const Rows& rows) : rows_(rows) {}

    [[nodiscard]] constexpr double operator()(int row, int col) const { return rows_[row][col]; }
    [[nodiscard]] constexpr double& operator()(int row, int col) { return rows_[row][col]; }

    [[nodiscard]] Matrix4 operator*(const Matrix4& other) const;

    /// Applies the full affine map (rotation, scale, shear and translation).
    [[nodiscard]] Point3f transform(const Point3f& p) const;
    /// Applies only the linear part: directions are not translated.
    [[nodiscard]] Vec3f transform(const Vec3f& v) const;
    /// Normals transform with the inverse transpose of the linear part, `(L^-1)^T n`, so they stay
    /// perpendicular to the surface after non-uniform scale or shear. The result is unit length.
    [[nodiscard]] Vec3f transformNormal(const Vec3f& n) const;

    /// Determinant of the 3x3 linear part.
    [[nodiscard]] double linearDeterminant() const;

    /// Inverse of an affine matrix `[L t; 0 1]`, i.e. `[L^-1  -L^-1 t; 0 1]`.
    /// Throws std::domain_error when L is singular (for example a zero scale factor).
    [[nodiscard]] Matrix4 inverseAffine() const;

    /// If the linear part is `s Q` with Q orthogonal (rotations, reflections and uniform scale),
    /// returns the scale factor s. Similarities map spheres, cylinders and cones onto shapes of
    /// the same kind; any other affine map does not.
    [[nodiscard]] std::optional<double> similarityScale() const;

private:
    Rows rows_;
};

} // namespace cg
