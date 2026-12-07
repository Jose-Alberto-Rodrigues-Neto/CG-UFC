#include "camera/CameraFrame.h"

#include <stdexcept>

namespace cg {
namespace {
/// Eye and At closer than this do not define a view direction.
constexpr float kMinEyeToAtDistance = 1e-6f;
} // namespace

CameraFrame::CameraFrame(const Point3f& eye, const Point3f& at, const Point3f& upPoint)
    : eye_(eye), at_(at), upPoint_(upPoint) {
    if ((eye - at).length() < kMinEyeToAtDistance) {
        throw std::invalid_argument("camera: Eye and At coincide");
    }
    k_ = (eye - at).normalized();
    const auto i = (upPoint - eye).cross(k_).tryNormalized();
    if (!i) {
        throw std::invalid_argument("camera: Up - Eye is parallel to the view direction");
    }
    i_ = *i;
    j_ = k_.cross(i_).normalized();
}

} // namespace cg
