#pragma once

#include <cstddef>
#include <optional>
#include <string_view>

namespace cg {

/// A coordinate axis of the world frame.
enum class Axis { X = 0, Y = 1, Z = 2 };

[[nodiscard]] constexpr int index(Axis axis) {
    return static_cast<int>(axis);
}

[[nodiscard]] constexpr char name(Axis axis) {
    constexpr std::string_view kNames = "xyz";
    return kNames[static_cast<std::size_t>(index(axis))];
}

/// Parses "x", "y" or "z".
[[nodiscard]] constexpr std::optional<Axis> parseAxis(std::string_view text) {
    if (text == "x") {
        return Axis::X;
    }
    if (text == "y") {
        return Axis::Y;
    }
    if (text == "z") {
        return Axis::Z;
    }
    return std::nullopt;
}

} // namespace cg
