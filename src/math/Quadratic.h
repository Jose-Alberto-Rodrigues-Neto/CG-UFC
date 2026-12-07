#pragma once

#include <array>
#include <cmath>
#include <concepts>
#include <optional>

namespace cg {

/// Real roots of `a t^2 + 2 b t + c = 0` (the "half b" form that ray-quadric intersections
/// produce naturally). The roots are returned as `{(-b - sqrt(disc)) / a, (-b + sqrt(disc)) / a}`
/// with `disc = b^2 - a c`; they are in ascending order only when `a > 0`.
/// Returns nullopt when the discriminant is negative. The caller handles `a == 0`.
template <std::floating_point T>
[[nodiscard]] std::optional<std::array<T, 2>> solveQuadraticHalfB(T a, T halfB, T c) {
    const T discriminant = halfB * halfB - a * c;
    if (discriminant < T(0)) {
        return std::nullopt;
    }
    const T root = std::sqrt(discriminant);
    return std::array<T, 2>{(-halfB - root) / a, (-halfB + root) / a};
}

} // namespace cg
