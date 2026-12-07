// Lights: point light (with attenuation), spotlight (section 6.2.4) and directional light
// (section 6.2.5), plus shadows, emission and "light behind the surface" through the real
// renderer (a 1x1 image looking at a point of the floor).
#include <cmath>
#include <cstdint>
#include <memory>

#include "geometry/Plane.h"
#include "geometry/Sphere.h"
#include "lighting/DirectionalLight.h"
#include "lighting/PointLight.h"
#include "lighting/SpotLight.h"
#include "render/Renderer.h"
#include "scene/Scene.h"
#include "support/Approx.h"
#include "support/Check.h"

namespace {

using namespace cg;
using test::check;
using test::isNear;

constexpr float kTolerance = 1e-4f;
constexpr float kDirectionTolerance = 1e-5f;
constexpr float kRenderEpsilon = 1e-3f;
/// Half-size of the view window: the single pixel sees only the point the camera looks at.
constexpr float kTinyWindow = 1e-3f;
constexpr ImageSize kSinglePixel{1, 1};
constexpr int kFullIntensity = 255;
/// 255 * 0.5 = 127.5, truncated.
constexpr int kHalfIntensity = 127;
/// cos^2(20 degrees).
constexpr float kCosSquared20 = 0.883022f;
const Color kWhite{1, 1, 1};

/// Floor y = 0 with kd = 1 and ka = ks = 0, no ambient light, black background; a 1x1 camera
/// looking at (5,0,5) from `eye`. `up` is a point, as in the scene files.
Camera floorCamera(const Point3f& eye, const Point3f& up) {
    return Camera(CameraFrame(eye, {5, 0, 5}, up),
                  ViewWindow{1, -kTinyWindow, kTinyWindow, -kTinyWindow, kTinyWindow});
}

Scene floorScene() {
    Scene scene(floorCamera({5, 10, 5}, {5, 10, 6}));
    scene.resolution = kSinglePixel;
    scene.ambientLight = Color::black();
    scene.background = Color::black();
    Material floor;
    floor.ka = Color::black();
    floor.kd = kWhite;
    floor.ks = Color::black();
    floor.shininess = 1;
    scene.objects.emplace_back(std::make_unique<Plane>(Point3f{0, 0, 0}, Vec3f{0, 1, 0}), floor);
    return scene;
}

/// Red channel of the single rendered pixel.
int renderPixel(const Scene& scene) {
    Image image(kSinglePixel);
    RenderSettings settings;
    settings.epsilon = kRenderEpsilon;
    renderImage(scene, settings, image);
    return image.bytes()[0];
}

float tanDegrees(double degrees) {
    return std::tan(Degrees{degrees}.radians<float>());
}

void pointLightTests() {
    PointLight light({0, 10, 0}, kWhite);
    auto sample = light.illuminate({0, 0, 0});
    check(sample && isNear(sample->toLight, {0, 1, 0}, kDirectionTolerance) &&
              isNear(sample->distance, 10.0f, kTolerance) &&
              isNear(sample->intensity.r, 1.0f, kTolerance),
          "point: l=(0,1,0), d=10, I=1 (no attenuation)");
    light.attenuation = {1, 0, 0.01f}; // 1/(1 + 0.01*100) = 0.5
    sample = light.illuminate({0, 0, 0});
    check(sample && isNear(sample->intensity.r, 0.5f, kTolerance),
          "point: attenuation 1/(1+0.01 d^2) at d=10 = 0.5");
}

void spotLightTests() {
    // Source (0,10,0), axis -y, cutoff 30 degrees, e = 2.
    const SpotLight spot({0, 10, 0}, {0, -1, 0}, Degrees{30.0}, 2, kWhite);
    const auto onAxis = spot.illuminate({0, 0, 0});
    check(onAxis && isNear(onAxis->intensity.r, 1.0f, kTolerance),
          "spot: on the axis (phi=0), I = 1");
    const float x20 = 10 * tanDegrees(20); // phi = 20 degrees
    const auto at20 = spot.illuminate({x20, 0, 0});
    check(at20 && isNear(at20->intensity.r, kCosSquared20, kTolerance),
          "spot: phi=20, I = cos^2(20) = 0.883022");
    check(!spot.illuminate({10, 0, 0}), "spot: phi=45 > 30 is outside the cone");
    const float x29 = 10 * tanDegrees(29.9);
    const float x31 = 10 * tanDegrees(30.1);
    check(spot.illuminate({x29, 0, 0}) && !spot.illuminate({x31, 0, 0}),
          "spot: edge (29.9 inside, 30.1 outside)");
    const SpotLight uniform({0, 10, 0}, {0, -1, 0}, Degrees{30.0}, 0, kWhite);
    const auto uniformAt20 = uniform.illuminate({x20, 0, 0});
    check(uniformAt20 && isNear(uniformAt20->intensity.r, 1.0f, kTolerance),
          "uniform spot (e=0): I = 1 inside the cone");
}

void directionalLightTests() {
    const DirectionalLight light({0, -2, 0}, kWhite);
    const auto sample = light.illuminate({123, 4, 5});
    check(sample && isNear(sample->toLight, {0, 1, 0}, kDirectionTolerance) &&
              std::isinf(sample->distance),
          "directional: l = -D, infinite distance");
}

void renderTests() {
    {
        Scene scene = floorScene();
        scene.lights.push_back(std::make_unique<DirectionalLight>(Vec3f{0, -1, 0}, kWhite));
        check(renderPixel(scene) == kFullIntensity, "render: vertical directional, n.l = 1 -> 255");
    }
    {
        // 60 degrees from the normal: n.l = 0.5 -> 255 * 0.5 = 127.5 -> 127.
        Scene scene = floorScene();
        const float sin60 = std::sin(Degrees{60.0}.radians<float>());
        scene.lights.push_back(std::make_unique<DirectionalLight>(Vec3f{sin60, -0.5f, 0}, kWhite));
        check(renderPixel(scene) == kHalfIntensity, "render: directional at 60 degrees -> 127");
    }
    {
        // A sphere far above the point blocks the directional light (infinite shadow ray) but
        // not a point light below it.
        Scene scene = floorScene();
        scene.objects.emplace_back(std::make_unique<Sphere>(Point3f{5, 1000, 5}, 5.0f), Material{});
        scene.lights.push_back(std::make_unique<DirectionalLight>(Vec3f{0, -1, 0}, kWhite));
        check(renderPixel(scene) == 0, "render: a sphere at y=1000 shadows the directional light");
        Scene other = floorScene();
        other.objects.emplace_back(std::make_unique<Sphere>(Point3f{5, 1000, 5}, 5.0f), Material{});
        other.lights.push_back(std::make_unique<PointLight>(Point3f{5, 20, 5}, kWhite));
        check(renderPixel(other) == kFullIntensity,
              "render: the same sphere does not block the point light at y=20");
    }
    {
        // Spot above, axis pointing away from the point.
        Scene away = floorScene();
        away.lights.push_back(std::make_unique<SpotLight>(Point3f{5, 20, 5}, Vec3f{1, -1, 0},
                                                          Degrees{20.0}, 0.0f, kWhite));
        check(renderPixel(away) == 0, "render: point outside the spot cone -> 0");
        Scene onAxis = floorScene();
        onAxis.lights.push_back(std::make_unique<SpotLight>(Point3f{5, 20, 5}, Vec3f{0, -1, 0},
                                                            Degrees{20.0}, 0.0f, kWhite));
        check(renderPixel(onAxis) == kFullIntensity,
              "render: point on the axis of a uniform spot -> 255");
        // A sphere between the spot and the point; the camera is moved out of the sphere.
        Scene blocked = floorScene();
        blocked.objects.emplace_back(std::make_unique<Sphere>(Point3f{5, 10, 5}, 2.0f), Material{});
        blocked.lights.push_back(std::make_unique<SpotLight>(Point3f{5, 20, 5}, Vec3f{0, -1, 0},
                                                             Degrees{20.0}, 0.0f, kWhite));
        blocked.camera = floorCamera({5, 30, 25}, {5, 31, 25});
        check(renderPixel(blocked) == 0, "render: a sphere between spot and point casts a shadow");
    }
    {
        // Point light BELOW the floor, camera above: the result must be 0. (The shadow ray also
        // crosses the floor itself, so this does not isolate the n.l <= 0 rule.)
        Scene scene = floorScene();
        scene.objects[0].material.ks = kWhite;
        scene.lights.push_back(std::make_unique<PointLight>(Point3f{5, -10, 5}, kWhite));
        check(renderPixel(scene) == 0, "render: light behind the surface -> 0");
    }
    {
        // Bulb: a point light inside a sphere. With normal shadows the sphere blocks the light
        // (0); with noshadow the light reaches the floor (n.l = 1, no attenuation -> 255).
        Scene scene = floorScene();
        scene.objects.emplace_back(std::make_unique<Sphere>(Point3f{5, 20, 5}, 3.0f), Material{});
        scene.lights.push_back(std::make_unique<PointLight>(Point3f{5, 20, 5}, kWhite));
        scene.camera = floorCamera({5, 10, 25}, {5, 11, 25});
        const int withShadow = renderPixel(scene);
        scene.objects.back().castsShadow = false;
        const int withoutShadow = renderPixel(scene);
        check(withShadow == 0 && withoutShadow == kFullIntensity,
              "noshadow: the bulb no longer blocks its own light (0 -> 255)");
    }
    {
        // Emission: floor with ke = (0.5, 0, 0) and no lights -> 255 * 0.5 = 127.
        Scene scene = floorScene();
        scene.objects[0].material.ke = Color(0.5f, 0, 0);
        check(renderPixel(scene) == kHalfIntensity, "emission: ke = 0.5 without lights -> 127");
    }
}

void extraTests() {
    Scene scene = floorScene();
    scene.lights.push_back(std::make_unique<DirectionalLight>(Vec3f{0, -1, 0}, kWhite));
    scene.lights.back()->enabled = false;
    check(renderPixel(scene) == 0, "render: a switched-off light contributes nothing");
    check(test::throws<std::invalid_argument>(
              [] { (void)SpotLight({0, 0, 0}, {0, -1, 0}, Degrees{90.0}, 1, kWhite); }),
          "spot: cutoff of 90 degrees is refused");
}

} // namespace

int main() {
    pointLightTests();
    spotLightTests();
    directionalLightTests();
    renderTests();
    extraTests();
    return test::summary();
}
