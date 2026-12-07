#pragma once

#include <limits>
#include <optional>
#include <string_view>

#include "image/Color.h"
#include "math/Vec3.h"

namespace cg {

/// What a light source delivers at a surface point P.
struct LightSample {
    /// Unit vector from P towards the light (the `l` of the Phong model).
    Vec3f toLight;
    /// Distance from P to the light; infinite for directional lights.
    float distance = std::numeric_limits<float>::infinity();
    /// Intensity reaching P, attenuation and spot falloff already applied.
    Color intensity;
};

/// A light source (section 6.2 of the slides). Lights can be switched off from the interface.
class Light {
public:
    virtual ~Light() = default;

    /// The light's contribution at `p`, or nullopt when it does not reach `p` (outside a spot
    /// cone). Occlusion (shadows) is the renderer's job.
    [[nodiscard]] virtual std::optional<LightSample> illuminate(const Point3f& p) const = 0;

    [[nodiscard]] virtual std::string_view kindName() const = 0;

    bool enabled = true;

protected:
    Light() = default;
    Light(const Light&) = default;
    Light& operator=(const Light&) = default;
};

/// Distance attenuation `1 / (a + b d + c d^2)` (section 6.2.3). The default (1, 0, 0) means no
/// attenuation.
struct Attenuation {
    float constant = 1.0f;
    float linear = 0.0f;
    float quadratic = 0.0f;

    [[nodiscard]] constexpr float factor(float d) const {
        return 1.0f / (constant + linear * d + quadratic * d * d);
    }
};

} // namespace cg
