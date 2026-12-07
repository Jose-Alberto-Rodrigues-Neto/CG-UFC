#pragma once

#include <stdexcept>

#include "lighting/Light.h"

namespace cg {

/// Distant (directional) light, section 6.2.5: only the direction the light travels and its
/// intensity matter. `l = -D` everywhere, there is no attenuation, and shadow rays go to infinity.
class DirectionalLight final : public Light {
public:
    /// Throws std::invalid_argument for a zero direction.
    DirectionalLight(const Vec3f& travelDirection, const Color& intensity) : intensity_(intensity) {
        const auto unit = travelDirection.tryNormalized();
        if (!unit) {
            throw std::invalid_argument("directional light: direction is zero");
        }
        travelDirection_ = *unit;
    }

    [[nodiscard]] std::optional<LightSample> illuminate(const Point3f& /*p*/) const override {
        return LightSample{-travelDirection_, std::numeric_limits<float>::infinity(), intensity_};
    }
    [[nodiscard]] std::string_view kindName() const override { return "directional"; }

    [[nodiscard]] const Vec3f& travelDirection() const { return travelDirection_; }

private:
    Vec3f travelDirection_;
    Color intensity_;
};

} // namespace cg
