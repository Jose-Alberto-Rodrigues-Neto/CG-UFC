#pragma once

#include <cstddef>
#include <optional>

#include "geometry/Shape.h"
#include "lighting/Light.h"
#include "scene/Scene.h"

namespace cg {

/// A ray's nearest hit in the scene: the surface data and which object was hit.
struct Intersection {
    SurfaceHit hit;
    std::size_t objectIndex = 0;
};

/// Ray queries against a scene: nearest hit for primary rays and occlusion for shadow rays.
class RayCaster {
public:
    RayCaster(const Scene& scene, float epsilon) : scene_(scene), epsilon_(epsilon) {}

    /// Nearest object hit with t > epsilon.
    [[nodiscard]] std::optional<Intersection> closestHit(const Ray& ray) const;

    /// Whether something blocks the light between `point` and the source. The shadow ray starts
    /// at `point + epsilon * normal` to avoid hitting the surface it leaves; objects flagged
    /// `noshadow` are ignored. Directional lights are tested up to infinity.
    [[nodiscard]] bool isOccluded(const Point3f& point, const Vec3f& normal,
                                  const LightSample& light) const;

    [[nodiscard]] const Scene& scene() const { return scene_; }

private:
    const Scene& scene_;
    float epsilon_;
};

} // namespace cg
