#pragma once

#include <memory>

#include "image/Color.h"
#include "material/Texture.h"
#include "material/TextureMapping.h"
#include "math/Vec3.h"

namespace cg {

/// Phong material, in the notation of the slides:
///   ka - ambient reflectivity, kd - diffuse reflectivity, ks - specular reflectivity,
///   shininess - specular exponent m, ke - emitted color (added regardless of lights).
///
/// An optional texture modulates ka and kd: at point P they become `ka * texel(P)` and
/// `kd * texel(P)`; ks is not affected.
struct Material {
    Color ka{0.1f, 0.1f, 0.1f};
    Color kd{0.7f, 0.7f, 0.7f};
    Color ks{1.0f, 1.0f, 1.0f};
    float shininess = 32.0f;
    Color ke{};

    std::shared_ptr<const Texture> texture;
    TextureMapping mapping;

    [[nodiscard]] Color ambientAt(const Point3f& p) const { return texture ? ka * texelAt(p) : ka; }
    [[nodiscard]] Color diffuseAt(const Point3f& p) const { return texture ? kd * texelAt(p) : kd; }

private:
    [[nodiscard]] Color texelAt(const Point3f& p) const { return texture->sample(mapping.map(p)); }
};

} // namespace cg
