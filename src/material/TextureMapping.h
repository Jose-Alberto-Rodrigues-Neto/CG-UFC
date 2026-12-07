#pragma once

#include <variant>

#include "material/Texture.h"
#include "math/Matrix4.h"
#include "math/Vec3.h"

namespace cg {

/// Projects the texture along a plane: `u = (P - O).U / sizeU`, `v = (P - O).V / sizeV`,
/// with U and V unit vectors. One texture tile covers `sizeU x sizeV` world units.
struct PlanarMapping {
    Point3f origin;
    Vec3f uAxis{1, 0, 0};
    Vec3f vAxis{0, 0, 1};
    float uSize = 1.0f;
    float vSize = 1.0f;
};

/// Latitude/longitude mapping around `center`. With n = (P - C)/|P - C|:
/// `x = n.reference`, `y = n.pole`, `z = n.(reference x pole)`,
/// `u = 0.5 + atan2(z, x) / (2 pi)`, `v = 0.5 + asin(y) / pi`.
/// The pole is the north direction and the reference marks the zero meridian.
struct SphericalMapping {
    Point3f center;
    Vec3f pole{0, 1, 0};
    Vec3f reference{1, 0, 0};
};

/// How a world point becomes texture coordinates. The mapping is expressed in world coordinates
/// and is transformed together with its object, so the texture sticks to the surface.
class TextureMapping {
public:
    using Kind = std::variant<PlanarMapping, SphericalMapping>;

    TextureMapping() = default;
    TextureMapping(PlanarMapping planar) : kind_(planar) {}
    TextureMapping(SphericalMapping spherical) : kind_(spherical) {}

    [[nodiscard]] TexCoord map(const Point3f& p) const;
    void transform(const Matrix4& m);

    [[nodiscard]] const Kind& kind() const { return kind_; }

private:
    Kind kind_;
};

} // namespace cg
