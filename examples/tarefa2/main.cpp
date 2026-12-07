// Assignment 2 - A sphere lit by a point light.
//
// Evolution of assignment 1: instead of a fixed color, the color at the hit point P_I is the
// light reflected towards the eye (Phong model, lecture 06):
//
//   I_d = (I_F @ Kd) * max(0, l.n)          diffuse
//   I_s = (I_F @ Ks) * max(0, v.r)^m        specular
//   color(P_I) = I_d + I_s
//
//   n = (P_I - C) / R                       sphere normal at the hit point
//   l = normalize(P_F - P_I)                direction to the light
//   v = -d_r                                direction back to the eye
//   r = 2 (l.n) n - l                       reflection of l about n
#include <algorithm>
#include <cmath>
#include <limits>

#include "common/ExampleRunner.h"
#include "common/PainterWindow.h"
#include "geometry/Sphere.h"
#include "image/Image.h"
#include "material/Material.h"
#include "math/Ray.h"

namespace {

using namespace cg;

// Window (projection plane), in meters, centered at (0, 0, -kWindowDistance).
constexpr double kWindowWidth = 4.0;
constexpr double kWindowHeight = 4.0;
constexpr double kWindowDistance = 2.0;
constexpr ImageSize kCanvas{500, 500};

// Sphere on the z axis, behind the window.
constexpr double kSphereRadius = 1.0;
/// Gap between the window plane and the nearest point of the sphere.
constexpr double kSphereGap = 2.0;

// Point light (data of the assignment).
constexpr Color kLightIntensity{0.7f, 0.7f, 0.7f};
constexpr Point3f kLightPosition{0.0f, 5.0f, 0.0f};

constexpr float kBackgroundLevel = 100.f / 255.f;
constexpr Color kBackgroundColor = Color::gray(kBackgroundLevel);

constexpr Interval kVisible{1e-4f, std::numeric_limits<float>::infinity()};

/// The red material of the earlier scene files; only diffuse and specular matter here.
Material sphereMaterial() {
    Material material;
    material.ka = Color::black();
    material.kd = Color(0.80f, 0.10f, 0.10f);
    material.ks = Color(1.0f, 1.0f, 1.0f);
    material.shininess = 64.0f; // m
    return material;
}

/// Diffuse + specular light reflected towards the eye at a point of the sphere.
Color shade(const Ray& ray, const SurfaceHit& hit, const Material& material) {
    const Vec3f& n = hit.normal; // already unit length
    const Vec3f l = (kLightPosition - hit.point).normalized();
    const Vec3f v = -ray.direction;
    const Vec3f r = n * (2.0f * l.dot(n)) - l;

    const float lDotN = std::max(0.0f, l.dot(n));
    const float vDotR = std::max(0.0f, v.dot(r));

    const Color diffuse = (kLightIntensity * material.kd) * lDotN;
    const Color specular = (kLightIntensity * material.ks) * std::pow(vDotR, material.shininess);
    return (diffuse + specular).clamped();
}

Image render() {
    const examples::PainterWindow window{kWindowWidth, kWindowHeight, kWindowDistance, kCanvas};
    const Point3f eye = Point3f::origin();
    const Sphere sphere(
        Point3f(0, 0, static_cast<float>(-(kWindowDistance + kSphereRadius + kSphereGap))),
        static_cast<float>(kSphereRadius));
    const Material material = sphereMaterial();

    Image canvas(kCanvas);
    for (int row = 0; row < kCanvas.height; ++row) {
        for (int column = 0; column < kCanvas.width; ++column) {
            const Ray ray(eye, window.pixelCenter(column, row) - eye);
            const auto hit = sphere.intersect(ray, kVisible);
            canvas.setPixel(column, row, hit ? shade(ray, *hit, material) : kBackgroundColor);
        }
    }
    return canvas;
}

} // namespace

int main(int argc, char** argv) {
    return examples::runExample(argc, argv,
                                {"Tarefa2-Output/canvas.ppm", "Assignment 2 - Lit sphere"}, render);
}
