#pragma once

#include "math/Vec3.h"

namespace cg {

/// Orthonormal camera frame built by the look-at construction of section 5.3.3:
///   k = (Eye - At) / |Eye - At|      (the camera looks along -k)
///   v_up = Up - Eye                  (Up is a POINT the camera's "up" passes through)
///   i = (v_up x k) / |v_up x k|
///   j = k x i
class CameraFrame {
public:
    /// Throws std::invalid_argument when Eye == At or when Up - Eye is parallel to the view
    /// direction.
    CameraFrame(const Point3f& eye, const Point3f& at, const Point3f& upPoint);

    [[nodiscard]] const Point3f& eye() const { return eye_; }
    [[nodiscard]] const Point3f& at() const { return at_; }
    [[nodiscard]] const Point3f& upPoint() const { return upPoint_; }

    [[nodiscard]] const Vec3f& i() const { return i_; }
    [[nodiscard]] const Vec3f& j() const { return j_; }
    [[nodiscard]] const Vec3f& k() const { return k_; }

    /// Distance from Eye to At.
    [[nodiscard]] float focusDistance() const { return (eye_ - at_).length(); }

    /// World point with camera coordinates (x, y, z).
    [[nodiscard]] Point3f toWorld(float x, float y, float z) const {
        return eye_ + i_ * x + j_ * y + k_ * z;
    }
    /// World vector with camera components (x, y, z).
    [[nodiscard]] Vec3f toWorld(const Vec3f& v) const { return i_ * v.x + j_ * v.y + k_ * v.z; }

private:
    Point3f eye_;
    Point3f at_;
    Point3f upPoint_;
    Vec3f i_;
    Vec3f j_;
    Vec3f k_;
};

} // namespace cg
