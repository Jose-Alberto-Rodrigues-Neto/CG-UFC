#pragma once

#include <compare>
#include <concepts>

#include "math/Constants.h"

namespace cg {

/// An angle measured in degrees, the unit used by scene files and the user interface.
/// Keeping it as a distinct type makes every degree-to-radian conversion explicit.
struct Degrees {
    double value = 0.0;

    constexpr Degrees() = default;
    constexpr explicit Degrees(double degrees) : value(degrees) {}

    /// Radians in the requested precision, computed as `degrees * pi / 180` in that precision.
    template <std::floating_point T>
    [[nodiscard]] constexpr T radians() const {
        return static_cast<T>(value) * kPi<T> / T(180);
    }

    constexpr auto operator<=>(const Degrees&) const = default;
};

namespace literals {
constexpr Degrees operator""_deg(long double degrees) {
    return Degrees{static_cast<double>(degrees)};
}
constexpr Degrees operator""_deg(unsigned long long degrees) {
    return Degrees{static_cast<double>(degrees)};
}
} // namespace literals

} // namespace cg
