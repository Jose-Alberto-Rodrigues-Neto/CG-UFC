#include "render/PhongShader.h"

#include <algorithm>
#include <cmath>

namespace cg {

Color shadePhong(const RayCaster& caster, const Ray& ray, const Intersection& intersection) {
    const Scene& scene = caster.scene();
    const SurfaceHit& hit = intersection.hit;
    const Material& material = scene.objects[intersection.objectIndex].material;

    const Color ka = material.ambientAt(hit.point);
    const Color kd = material.diffuseAt(hit.point);
    Color result = ka * scene.ambientLight + material.ke;

    const Vec3f n = hit.normal.normalized();
    const Vec3f v = (-ray.direction).normalized();

    for (const auto& light : scene.lights) {
        if (!light->enabled) {
            continue;
        }
        const auto sample = light->illuminate(hit.point);
        if (!sample) {
            continue;
        }
        const Vec3f& l = sample->toLight;
        const float nDotL = n.dot(l);
        if (nDotL <= 0.0f) {
            continue; // the light is behind the surface: neither diffuse nor specular
        }
        if (caster.isOccluded(hit.point, n, *sample)) {
            continue;
        }
        const Color diffuse = (kd * sample->intensity) * nDotL;
        const Vec3f r = (2.0f * nDotL * n - l).normalized();
        const float rDotV = std::max(0.0f, r.dot(v));
        const Color specular =
            (material.ks * sample->intensity) * std::pow(rDotV, material.shininess);
        result += diffuse + specular;
    }
    return result.clamped();
}

} // namespace cg
