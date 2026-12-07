#include "math/Matrix4.h"

#include <cmath>
#include <stdexcept>

namespace cg {
namespace {

/// Below this |det(L)| the linear part is treated as singular.
constexpr double kSingularDeterminant = 1e-14;
/// Smallest squared scale accepted as a similarity (a zero scale collapses the object).
constexpr double kMinSquaredScale = 1e-14;
/// Relative tolerance when checking that `L^T L` equals `s^2 I`.
constexpr double kSimilarityRelativeTolerance = 1e-6;

constexpr int kLinearSize = 3;
constexpr int kTranslationColumn = 3;

} // namespace

Matrix4 Matrix4::operator*(const Matrix4& other) const {
    Matrix4 result;
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            double sum = 0;
            for (int k = 0; k < 4; ++k) {
                sum += rows_[i][k] * other.rows_[k][j];
            }
            result.rows_[i][j] = sum;
        }
    }
    return result;
}

Point3f Matrix4::transform(const Point3f& p) const {
    const auto& m = rows_;
    const double x = m[0][0] * p.x + m[0][1] * p.y + m[0][2] * p.z + m[0][3];
    const double y = m[1][0] * p.x + m[1][1] * p.y + m[1][2] * p.z + m[1][3];
    const double z = m[2][0] * p.x + m[2][1] * p.y + m[2][2] * p.z + m[2][3];
    return Point3f(Point3d{x, y, z});
}

Vec3f Matrix4::transform(const Vec3f& v) const {
    const auto& m = rows_;
    const double x = m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z;
    const double y = m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z;
    const double z = m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z;
    return Vec3f(Vec3d{x, y, z});
}

Vec3f Matrix4::transformNormal(const Vec3f& n) const {
    const Matrix4 inverse = inverseAffine();
    const auto& inv = inverse.rows_;
    // Multiplication by the transpose: column j of the inverse dotted with n.
    const double x = inv[0][0] * n.x + inv[1][0] * n.y + inv[2][0] * n.z;
    const double y = inv[0][1] * n.x + inv[1][1] * n.y + inv[2][1] * n.z;
    const double z = inv[0][2] * n.x + inv[1][2] * n.y + inv[2][2] * n.z;
    return Vec3f(Vec3d{x, y, z}.normalized());
}

double Matrix4::linearDeterminant() const {
    const auto& m = rows_;
    return m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) -
           m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0]) +
           m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
}

Matrix4 Matrix4::inverseAffine() const {
    const double det = linearDeterminant();
    if (std::fabs(det) < kSingularDeterminant) {
        throw std::domain_error("singular matrix (zero scale factor?)");
    }
    const auto& m = rows_;
    Matrix4 result;
    auto& r = result.rows_;
    // Inverse of the linear part through the adjugate.
    r[0][0] = (m[1][1] * m[2][2] - m[1][2] * m[2][1]) / det;
    r[0][1] = -(m[0][1] * m[2][2] - m[0][2] * m[2][1]) / det;
    r[0][2] = (m[0][1] * m[1][2] - m[0][2] * m[1][1]) / det;
    r[1][0] = -(m[1][0] * m[2][2] - m[1][2] * m[2][0]) / det;
    r[1][1] = (m[0][0] * m[2][2] - m[0][2] * m[2][0]) / det;
    r[1][2] = -(m[0][0] * m[1][2] - m[0][2] * m[1][0]) / det;
    r[2][0] = (m[1][0] * m[2][1] - m[1][1] * m[2][0]) / det;
    r[2][1] = -(m[0][0] * m[2][1] - m[0][1] * m[2][0]) / det;
    r[2][2] = (m[0][0] * m[1][1] - m[0][1] * m[1][0]) / det;
    // Translation: -L^-1 t.
    for (int i = 0; i < kLinearSize; ++i) {
        r[i][kTranslationColumn] =
            -(r[i][0] * m[0][kTranslationColumn] + r[i][1] * m[1][kTranslationColumn] +
              r[i][2] * m[2][kTranslationColumn]);
    }
    return result;
}

std::optional<double> Matrix4::similarityScale() const {
    // Gram matrix G = L^T L; a similarity has G = s^2 I.
    double gram[kLinearSize][kLinearSize];
    for (int i = 0; i < kLinearSize; ++i) {
        for (int j = 0; j < kLinearSize; ++j) {
            gram[i][j] = 0;
            for (int k = 0; k < kLinearSize; ++k) {
                gram[i][j] += rows_[k][i] * rows_[k][j];
            }
        }
    }
    const double squaredScale = (gram[0][0] + gram[1][1] + gram[2][2]) / 3.0;
    if (squaredScale < kMinSquaredScale) {
        return std::nullopt;
    }
    for (int i = 0; i < kLinearSize; ++i) {
        for (int j = 0; j < kLinearSize; ++j) {
            const double expected = (i == j) ? squaredScale : 0.0;
            if (std::fabs(gram[i][j] - expected) > kSimilarityRelativeTolerance * squaredScale) {
                return std::nullopt;
            }
        }
    }
    return std::sqrt(squaredScale);
}

} // namespace cg
