#include "material/TextureMapping.h"

#include <algorithm>
#include <cmath>

#include "math/Constants.h"
#include "util/Overloaded.h"

namespace cg {
namespace {

constexpr float kHalf = 0.5f;

TexCoord mapPlanar(const PlanarMapping& m, const Point3f& p) {
    const Vec3f d = p - m.origin;
    return {d.dot(m.uAxis) / m.uSize, d.dot(m.vAxis) / m.vSize};
}

TexCoord mapSpherical(const SphericalMapping& m, const Point3f& p) {
    const Vec3f n = (p - m.center).normalized();
    const float x = n.dot(m.reference);
    const float y = n.dot(m.pole);
    const float z = n.dot(m.reference.cross(m.pole));
    return {kHalf + std::atan2(z, x) / (2.0f * kPi<float>),
            kHalf + std::asin(std::clamp(y, -1.0f, 1.0f)) / kPi<float>};
}

void transformPlanar(PlanarMapping& m, const Matrix4& t) {
    m.origin = t.transform(m.origin);
    const Vec3f u = t.transform(m.uAxis);
    const Vec3f v = t.transform(m.vAxis);
    // Scaling the object stretches the texture with it.
    m.uSize *= u.length();
    m.vSize *= v.length();
    m.uAxis = u.normalized();
    m.vAxis = v.normalized();
}

void transformSpherical(SphericalMapping& m, const Matrix4& t) {
    m.center = t.transform(m.center);
    m.pole = t.transform(m.pole).normalized();
    m.reference = t.transform(m.reference).normalized();
}

} // namespace

TexCoord TextureMapping::map(const Point3f& p) const {
    return std::visit(Overloaded{[&p](const PlanarMapping& m) { return mapPlanar(m, p); },
                                 [&p](const SphericalMapping& m) { return mapSpherical(m, p); }},
                      kind_);
}

void TextureMapping::transform(const Matrix4& t) {
    std::visit(Overloaded{[&t](PlanarMapping& m) { transformPlanar(m, t); },
                          [&t](SphericalMapping& m) { transformSpherical(m, t); }},
               kind_);
}

} // namespace cg
