#pragma once

#include <cmath>
#include <cstdio>

#include "image/Color.h"
#include "math/Matrix4.h"
#include "math/Vec3.h"

/// Approximate comparisons for the test programs. Each test file names its own tolerances; on a
/// mismatch the obtained value is printed to help diagnose the failure.
namespace cg::test {

inline constexpr int kMatrixSize = 4;

inline bool isNear(float a, float b, float tolerance) {
    return std::fabs(a - b) <= tolerance;
}

inline bool isNear(double a, double b, double tolerance) {
    return std::fabs(a - b) <= tolerance;
}

template <typename Triple>
bool isNearTriple(const Triple& a, const Triple& b, float tolerance) {
    const bool near =
        isNear(a.x, b.x, tolerance) && isNear(a.y, b.y, tolerance) && isNear(a.z, b.z, tolerance);
    if (!near) {
        std::printf("        got (%.6f, %.6f, %.6f), expected (%.6f, %.6f, %.6f)\n", a.x, a.y, a.z,
                    b.x, b.y, b.z);
    }
    return near;
}

inline bool isNear(const Vec3f& a, const Vec3f& b, float tolerance) {
    return isNearTriple(a, b, tolerance);
}

inline bool isNear(const Point3f& a, const Point3f& b, float tolerance) {
    return isNearTriple(a, b, tolerance);
}

inline bool isNear(const Color& a, const Color& b, float tolerance) {
    const bool near =
        isNear(a.r, b.r, tolerance) && isNear(a.g, b.g, tolerance) && isNear(a.b, b.b, tolerance);
    if (!near) {
        std::printf("        got color (%.4f, %.4f, %.4f)\n", a.r, a.g, a.b);
    }
    return near;
}

inline bool isNear(const Matrix4& a, const Matrix4& b, double tolerance) {
    for (int row = 0; row < kMatrixSize; ++row) {
        for (int col = 0; col < kMatrixSize; ++col) {
            if (!isNear(a(row, col), b(row, col), tolerance)) {
                return false;
            }
        }
    }
    return true;
}

} // namespace cg::test
