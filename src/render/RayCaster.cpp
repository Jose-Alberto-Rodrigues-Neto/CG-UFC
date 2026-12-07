#include "render/RayCaster.h"

#include <cmath>
#include <limits>

namespace cg {

std::optional<Intersection> RayCaster::closestHit(const Ray& ray) const {
    std::optional<Intersection> nearest;
    Interval range{epsilon_, std::numeric_limits<float>::infinity()};
    for (std::size_t index = 0; index < scene_.objects.size(); ++index) {
        if (const auto hit = scene_.objects[index].shape().intersect(ray, range)) {
            nearest = Intersection{*hit, index};
            range.max = hit->t;
        }
    }
    return nearest;
}

bool RayCaster::isOccluded(const Point3f& point, const Vec3f& normal,
                           const LightSample& light) const {
    const Ray shadowRay(point + normal * epsilon_, light.toLight);
    const float maxT = std::isfinite(light.distance) ? light.distance - epsilon_
                                                     : std::numeric_limits<float>::infinity();
    const Interval range{epsilon_, maxT};
    for (const SceneObject& object : scene_.objects) {
        if (object.castsShadow && object.shape().intersect(shadowRay, range)) {
            return true;
        }
    }
    return false;
}

} // namespace cg
