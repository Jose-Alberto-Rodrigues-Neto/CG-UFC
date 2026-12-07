// Assignment 1 - Paint a sphere on the canvas (no lighting, only hit / no hit).
//
// The eye is at the origin; a ray leaves it through the center of each rectangle of the
// painter's window. If the ray meets the sphere the pixel gets the sphere's color, otherwise the
// background color (lectures 01-03: vectors, ray-sphere intersection, window -> canvas mapping).
#include <limits>

#include "common/ExampleRunner.h"
#include "common/PainterWindow.h"
#include "geometry/Sphere.h"
#include "image/Image.h"
#include "math/Ray.h"

namespace {

using namespace cg;

// Window (projection plane), in meters, centered at (0, 0, -kWindowDistance).
constexpr double kWindowWidth = 4.0;
constexpr double kWindowHeight = 4.0;
constexpr double kWindowDistance = 2.0;
constexpr ImageSize kCanvas{500, 500};

// Sphere on the z axis, behind the window: its center is at z < -(d + R), so it does not cross
// the window plane.
constexpr double kSphereRadius = 1.0;
/// Gap between the window plane and the nearest point of the sphere.
constexpr double kSphereGap = 2.0;

constexpr Color kSphereColor{1.0f, 0.0f, 0.0f};
constexpr float kBackgroundLevel = 100.f / 255.f;
constexpr Color kBackgroundColor = Color::gray(kBackgroundLevel);

/// Rays only count hits in front of the eye.
constexpr Interval kVisible{1e-4f, std::numeric_limits<float>::infinity()};

Image render() {
    const examples::PainterWindow window{kWindowWidth, kWindowHeight, kWindowDistance, kCanvas};
    const Point3f eye = Point3f::origin();
    const Sphere sphere(
        Point3f(0, 0, static_cast<float>(-(kWindowDistance + kSphereRadius + kSphereGap))),
        static_cast<float>(kSphereRadius));

    Image canvas(kCanvas);
    for (int row = 0; row < kCanvas.height; ++row) {
        for (int column = 0; column < kCanvas.width; ++column) {
            // The ray leaves the eye and passes through the center of the window rectangle
            // (Ray normalizes the direction).
            const Ray ray(eye, window.pixelCenter(column, row) - eye);
            // Same quadratic as in lecture 02: discriminant < 0 -> no hit.
            const bool hit = sphere.intersect(ray, kVisible).has_value();
            canvas.setPixel(column, row, hit ? kSphereColor : kBackgroundColor);
        }
    }
    return canvas;
}

} // namespace

int main(int argc, char** argv) {
    return examples::runExample(
        argc, argv, {"Tarefa1-Output/canvas.ppm", "Assignment 1 - Painting a sphere"}, render);
}
