#pragma once

#include "lighting/PointLight.h"
#include "math/Angle.h"

namespace cg {

/// Spotlight (section 6.2.4). In the slide's figure `l` is the spot axis and `s` the direction
/// from the light to the point; phi is the angle between them and theta the cutoff:
///   phi >  theta  ->  I = 0
///   phi <= theta  ->  I = I0 (cos phi)^e = I0 (l.s)^e
/// e = 0 gives a uniform spot; larger e concentrates the light around the axis.
class SpotLight final : public PositionalLight {
public:
    /// Throws std::invalid_argument for a zero axis, a cutoff outside (0, 90) degrees or a
    /// negative exponent.
    SpotLight(const Point3f& position, const Vec3f& axis, Degrees cutoff, float exponent,
              const Color& intensity);

    [[nodiscard]] std::optional<LightSample> illuminate(const Point3f& p) const override;
    [[nodiscard]] std::string_view kindName() const override { return "spot"; }

    [[nodiscard]] const Vec3f& axis() const { return axis_; }

private:
    Vec3f axis_;
    float cosCutoff_;
    float exponent_;
};

} // namespace cg
