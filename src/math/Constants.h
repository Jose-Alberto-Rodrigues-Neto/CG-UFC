#pragma once

#include <concepts>
#include <numbers>

namespace cg {

template <std::floating_point T>
inline constexpr T kPi = std::numbers::pi_v<T>;

/// Numeric tolerances, named after what they protect against. Values are tuned for scenes whose
/// coordinates are of the order of 100 units (the museum is 400 x 300 x 400).
template <std::floating_point T>
struct Tolerance;

template <>
struct Tolerance<float> {
    /// Vectors shorter than this have no direction (normalization yields the zero vector).
    static constexpr float kDegenerateLength = 1e-8f;
};

template <>
struct Tolerance<double> {
    static constexpr double kDegenerateLength = 1e-12;
};

} // namespace cg
