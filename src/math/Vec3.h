#pragma once

#include <algorithm>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <optional>

#include "math/Constants.h"

namespace cg {

/// A displacement in 3D space (direction and magnitude). Points are a separate type, `Point3`:
/// the affine rules (point - point = vector, point + vector = point) are enforced by the compiler,
/// and a matrix knows from the argument type whether translation applies.
template <std::floating_point T>
struct Vec3 {
    T x{}, y{}, z{};

    constexpr Vec3() = default;
    constexpr Vec3(T x_, T y_, T z_) : x(x_), y(y_), z(z_) {}

    /// Explicit precision change (float <-> double).
    template <std::floating_point U>
    constexpr explicit Vec3(const Vec3<U>& other)
        : x(static_cast<T>(other.x)), y(static_cast<T>(other.y)), z(static_cast<T>(other.z)) {}

    [[nodiscard]] constexpr T operator[](std::size_t axis) const {
        return axis == 0 ? x : (axis == 1 ? y : z);
    }

    [[nodiscard]] constexpr T dot(const Vec3& o) const { return x * o.x + y * o.y + z * o.z; }

    [[nodiscard]] constexpr Vec3 cross(const Vec3& o) const {
        return {y * o.z - z * o.y, z * o.x - x * o.z, x * o.y - y * o.x};
    }

    [[nodiscard]] T length() const { return std::sqrt(dot(*this)); }

    /// Unit vector with the same direction, or nullopt when the vector is (numerically) zero.
    [[nodiscard]] std::optional<Vec3> tryNormalized() const {
        const T len = length();
        if (len < Tolerance<T>::kDegenerateLength) {
            return std::nullopt;
        }
        return *this / len;
    }

    /// Unit vector with the same direction; the zero vector stays zero.
    [[nodiscard]] Vec3 normalized() const { return tryNormalized().value_or(Vec3{}); }

    /// Unit vector with the same direction, or `fallback` when the vector is zero.
    [[nodiscard]] Vec3 normalizedOr(const Vec3& fallback) const {
        return tryNormalized().value_or(fallback);
    }

    constexpr Vec3 operator-() const { return {-x, -y, -z}; }
    constexpr Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    constexpr Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    constexpr Vec3 operator*(T s) const { return {x * s, y * s, z * s}; }
    constexpr Vec3 operator/(T s) const { return {x / s, y / s, z / s}; }

    constexpr bool operator==(const Vec3&) const = default;
};

template <std::floating_point T>
constexpr Vec3<T> operator*(T s, const Vec3<T>& v) {
    return v * s;
}

/// Flips `normal` so that it faces against `direction` (towards where the ray came from).
template <std::floating_point T>
constexpr Vec3<T> facingAgainst(const Vec3<T>& normal, const Vec3<T>& direction) {
    return normal.dot(direction) > T(0) ? -normal : normal;
}

/// A position in 3D space.
template <std::floating_point T>
struct Point3 {
    T x{}, y{}, z{};

    constexpr Point3() = default;
    constexpr Point3(T x_, T y_, T z_) : x(x_), y(y_), z(z_) {}

    template <std::floating_point U>
    constexpr explicit Point3(const Point3<U>& other)
        : x(static_cast<T>(other.x)), y(static_cast<T>(other.y)), z(static_cast<T>(other.z)) {}

    [[nodiscard]] static constexpr Point3 origin() { return {}; }

    /// The vector from the origin to this point.
    [[nodiscard]] constexpr Vec3<T> toVector() const { return {x, y, z}; }

    [[nodiscard]] constexpr T operator[](std::size_t axis) const {
        return axis == 0 ? x : (axis == 1 ? y : z);
    }

    constexpr Point3 operator+(const Vec3<T>& v) const { return {x + v.x, y + v.y, z + v.z}; }
    constexpr Point3 operator-(const Vec3<T>& v) const { return {x - v.x, y - v.y, z - v.z}; }
    constexpr Vec3<T> operator-(const Point3& o) const { return {x - o.x, y - o.y, z - o.z}; }

    constexpr bool operator==(const Point3&) const = default;
};

template <std::floating_point T>
constexpr Point3<T> componentMin(const Point3<T>& a, const Point3<T>& b) {
    return {std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)};
}

template <std::floating_point T>
constexpr Point3<T> componentMax(const Point3<T>& a, const Point3<T>& b) {
    return {std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)};
}

template <std::floating_point T>
constexpr Point3<T> midpoint(const Point3<T>& a, const Point3<T>& b) {
    return a + (b - a) * T(0.5);
}

using Vec3f = Vec3<float>;
using Vec3d = Vec3<double>;
using Point3f = Point3<float>;
using Point3d = Point3<double>;

} // namespace cg
