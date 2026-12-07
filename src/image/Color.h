#pragma once

#include <algorithm>

namespace cg {

/// Linear RGB color (or light intensity) with float channels, nominally in [0, 1].
/// The three channels are contiguous so `&color.r` can be handed to UI color pickers.
struct Color {
    float r = 0.0f, g = 0.0f, b = 0.0f;

    constexpr Color() = default;
    constexpr Color(float r_, float g_, float b_) : r(r_), g(g_), b(b_) {}

    [[nodiscard]] static constexpr Color black() { return {}; }
    [[nodiscard]] static constexpr Color gray(float level) { return {level, level, level}; }

    [[nodiscard]] constexpr Color clamped() const {
        return {std::clamp(r, 0.0f, 1.0f), std::clamp(g, 0.0f, 1.0f), std::clamp(b, 0.0f, 1.0f)};
    }

    constexpr Color operator+(const Color& o) const { return {r + o.r, g + o.g, b + o.b}; }
    constexpr Color operator*(float s) const { return {r * s, g * s, b * s}; }
    /// Channel-wise (Hadamard) product, e.g. `kd * I` in the Phong model.
    constexpr Color operator*(const Color& o) const { return {r * o.r, g * o.g, b * o.b}; }

    constexpr Color& operator+=(const Color& o) {
        r += o.r;
        g += o.g;
        b += o.b;
        return *this;
    }

    constexpr bool operator==(const Color&) const = default;
};

} // namespace cg
