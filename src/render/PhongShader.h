#pragma once

#include "image/Color.h"
#include "render/RayCaster.h"

namespace cg {

/// Phong illumination (chapter 6 of the slides) at the point a primary ray hit:
///   I = ka Ia + ke + sum over lights reaching P of [ kd I (n.l) + ks I (r.v)^m ],
///   r = 2 (n.l) n - l,   v = -ray direction.
/// A light is skipped when it is switched off, outside its spot cone, behind the surface
/// (n.l <= 0) or occluded. The result is clamped to [0, 1].
[[nodiscard]] Color shadePhong(const RayCaster& caster, const Ray& ray,
                               const Intersection& intersection);

} // namespace cg
