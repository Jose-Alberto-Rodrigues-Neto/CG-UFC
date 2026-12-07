// Assignment 3 - A sphere and two planes, a point light, ambient light and shadows.
//
// Evolution of assignment 2: the scene has three objects (the sphere, the floor and the back
// wall). Each ray sees the object with the SMALLEST positive t. Points on the planes receive the
// diffuse and specular terms only if the segment to the light is not blocked by the sphere:
//
//   color(P_I) = I_A @ Ka  +  [if not blocked] (I_d + I_s)
//   I_d = (I_F @ Kd) * max(0, l.n)
//   I_s = (I_F @ Ks) * max(0, v.r)^m
//
//   n = normal of the object at P_I,  l = normalize(P_F - P_I),  v = -d_r,  r = 2 (l.n) n - l
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <optional>
#include <vector>

#include "common/ExampleRunner.h"
#include "common/PainterWindow.h"
#include "geometry/Plane.h"
#include "geometry/Sphere.h"
#include "image/Image.h"
#include "math/Ray.h"
#include "render/RayCaster.h"
#include "scene/SceneObject.h"

namespace {

using namespace cg;

// Window and canvas (centimeters, as in the assignment).
constexpr double kWindowWidth = 60.0;
constexpr double kWindowHeight = 60.0;
constexpr double kWindowDistance = 30.0; // the window lies at z = -d
constexpr ImageSize kCanvas{500, 500};

// Sphere: Ka = Kd = Ks.
constexpr float kSphereRadius = 40.0f;
constexpr Point3f kSphereCenter{0, 0, -100.0f};
constexpr Color kSphereReflectivity{0.7f, 0.2f, 0.2f};
constexpr float kSphereShininess = 10.0f;

// Floor: passes through (0, -R, 0), normal +y, Ka = Kd, no specular.
constexpr Point3f kFloorPoint{0, -kSphereRadius, 0};
constexpr Vec3f kFloorNormal{0, 1, 0};
constexpr Color kFloorReflectivity{0.2f, 0.7f, 0.2f};

// Back wall: passes through (0, 0, -200), normal +z, Ka = Kd, no specular.
constexpr Point3f kBackPoint{0, 0, -200.0f};
constexpr Vec3f kBackNormal{0, 0, 1};
constexpr Color kBackReflectivity{0.3f, 0.3f, 0.7f};

constexpr float kPlaneShininess = 1.0f;

// Point light and ambient light.
constexpr Color kLightIntensity{0.7f, 0.7f, 0.7f};
constexpr Point3f kLightPosition{0.0f, 60.0f, -30.0f};
constexpr Color kAmbientLight{0.3f, 0.3f, 0.3f};

/// Only seen if a ray misses every object (the back wall covers the whole window).
constexpr Color kBackgroundColor = Color::black();

/// A hit is valid only for t > kMinDistance; shadow rays also start this far off the surface.
constexpr float kMinDistance = 1e-3f;

/// Index of the sphere in the object list: the only object that can cast a shadow here.
constexpr std::size_t kSphereIndex = 0;

Material material(const Color& ambientAndDiffuse, const Color& specular, float shininess) {
    Material m;
    m.ka = ambientAndDiffuse;
    m.kd = ambientAndDiffuse;
    m.ks = specular;
    m.shininess = shininess;
    return m;
}

std::vector<SceneObject> buildObjects() {
    std::vector<SceneObject> objects;
    objects.emplace_back(std::make_unique<Sphere>(kSphereCenter, kSphereRadius),
                         material(kSphereReflectivity, kSphereReflectivity, kSphereShininess));
    objects.emplace_back(std::make_unique<Plane>(kFloorPoint, kFloorNormal),
                         material(kFloorReflectivity, Color::black(), kPlaneShininess));
    objects.emplace_back(std::make_unique<Plane>(kBackPoint, kBackNormal),
                         material(kBackReflectivity, Color::black(), kPlaneShininess));
    return objects;
}

/// The object with the smallest t > kMinDistance: shrinking the interval after every hit keeps
/// only nearer objects.
std::optional<Intersection> closestHit(const Ray& ray, const std::vector<SceneObject>& objects) {
    std::optional<Intersection> nearest;
    Interval range{kMinDistance, std::numeric_limits<float>::infinity()};
    for (std::size_t index = 0; index < objects.size(); ++index) {
        if (const auto hit = objects[index].shape().intersect(ray, range)) {
            nearest = Intersection{*hit, index};
            range.max = hit->t;
        }
    }
    return nearest;
}

Color shade(const Ray& ray, const Intersection& intersection,
            const std::vector<SceneObject>& objects) {
    const SurfaceHit& hit = intersection.hit;
    const Material& m = objects[intersection.objectIndex].material;
    const Vec3f& n = hit.normal;

    // The ambient term is always present: it is never in shadow.
    const Color ambient = kAmbientLight * m.ka;

    const Vec3f toLight = kLightPosition - hit.point;
    const float lightDistance = toLight.length();
    const Vec3f l = toLight / lightDistance;

    // Points on the planes check whether the sphere blocks the segment P_I -> P_F; the shadow
    // ray starts slightly off the surface to avoid hitting the plane it leaves.
    bool blocked = false;
    if (intersection.objectIndex != kSphereIndex) {
        const Ray shadowRay(hit.point + n * kMinDistance, l);
        blocked = objects[kSphereIndex]
                      .shape()
                      .intersect(shadowRay, Interval{kMinDistance, lightDistance - kMinDistance})
                      .has_value();
    }

    Color direct = Color::black();
    if (!blocked) {
        const Vec3f v = -ray.direction;
        const Vec3f r = n * (2.0f * l.dot(n)) - l;
        const float lDotN = std::max(0.0f, l.dot(n));
        const float vDotR = std::max(0.0f, v.dot(r));
        const Color diffuse = (kLightIntensity * m.kd) * lDotN;
        const Color specular = (kLightIntensity * m.ks) * std::pow(vDotR, m.shininess);
        direct = diffuse + specular;
    }
    return (ambient + direct).clamped();
}

Image render() {
    const examples::PainterWindow window{kWindowWidth, kWindowHeight, kWindowDistance, kCanvas};
    const Point3f eye = Point3f::origin();
    const std::vector<SceneObject> objects = buildObjects();

    Image canvas(kCanvas);
    for (int row = 0; row < kCanvas.height; ++row) {
        for (int column = 0; column < kCanvas.width; ++column) {
            const Ray ray(eye, window.pixelCenter(column, row) - eye);
            const auto intersection = closestHit(ray, objects);
            canvas.setPixel(column, row,
                            intersection ? shade(ray, *intersection, objects) : kBackgroundColor);
        }
    }
    return canvas;
}

} // namespace

int main(int argc, char** argv) {
    return examples::runExample(
        argc, argv, {"Tarefa3-Output/canvas.ppm", "Assignment 3 - Sphere and planes"}, render);
}
