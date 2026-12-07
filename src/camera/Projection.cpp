#include "camera/Projection.h"

#include <cmath>
#include <stdexcept>

namespace cg {
namespace {

constexpr Degrees kRightAngle{90.0};
constexpr Degrees kCavalierBeta{45.0};
/// tan(beta) of the cabinet projection: receding lines are drawn at half length.
constexpr double kCabinetTangent = 2.0;

} // namespace

ObliqueProjection::ObliqueProjection(Degrees beta, Degrees alpha) : beta_(beta), alpha_(alpha) {
    if (beta <= Degrees{0.0} || beta >= kRightAngle) {
        throw std::invalid_argument("oblique projection: beta must be in (0, 90) degrees");
    }
    const float depthShift = 1.0f / std::tan(beta.radians<float>()); // L
    const float a = alpha.radians<float>();
    direction_ = Vec3f{-depthShift * std::cos(a), -depthShift * std::sin(a), -1.0f};
}

Degrees ObliqueProjection::cavalierBeta() {
    return kCavalierBeta;
}

Degrees ObliqueProjection::cabinetBeta() {
    return Degrees{std::atan(kCabinetTangent) * 180.0 / kPi<double>};
}

ObliqueProjection ObliqueProjection::cavalier(Degrees alpha) {
    return ObliqueProjection(cavalierBeta(), alpha);
}

ObliqueProjection ObliqueProjection::cabinet(Degrees alpha) {
    return ObliqueProjection(cabinetBeta(), alpha);
}

} // namespace cg
