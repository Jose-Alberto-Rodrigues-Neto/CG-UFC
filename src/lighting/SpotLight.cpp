#include "lighting/SpotLight.h"

#include <cmath>
#include <stdexcept>

namespace cg {
namespace {
constexpr Degrees kMaxCutoff{90.0};
}

SpotLight::SpotLight(const Point3f& position, const Vec3f& axis, Degrees cutoff, float exponent,
                     const Color& intensity)
    : PositionalLight(position, intensity), exponent_(exponent) {
    const auto unitAxis = axis.tryNormalized();
    if (!unitAxis) {
        throw std::invalid_argument("spotlight: axis is zero");
    }
    if (cutoff <= Degrees{0.0} || cutoff >= kMaxCutoff) {
        throw std::invalid_argument("spotlight: cutoff must be in (0, 90) degrees");
    }
    if (exponent < 0.0f) {
        throw std::invalid_argument("spotlight: exponent must be >= 0");
    }
    axis_ = *unitAxis;
    cosCutoff_ = std::cos(cutoff.radians<float>());
}

std::optional<LightSample> SpotLight::illuminate(const Point3f& p) const {
    LightSample sample = directionFrom(p);
    const float cosPhi = axis_.dot(-sample.toLight); // l . s
    if (cosPhi < cosCutoff_) {
        return std::nullopt; // outside the cone
    }
    const float falloff = exponent_ > 0.0f ? std::pow(cosPhi, exponent_) : 1.0f;
    sample.intensity = intensity() * (falloff * attenuation.factor(sample.distance));
    return sample;
}

} // namespace cg
