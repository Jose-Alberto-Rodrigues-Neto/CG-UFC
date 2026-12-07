// Primary rays of the perspective, orthographic and oblique projections.
// Camera: eye (0,0,10), at (0,0,0), up point (0,1,10) -> i = (1,0,0), j = (0,1,0), k = (0,0,1).
// Window [-1,1] x [-1,1] at d = 2, image 2x2: the pixel centers are at +-0.5.
#include <cmath>
#include <numbers>

#include "camera/Camera.h"
#include "support/Approx.h"
#include "support/Check.h"

namespace {

using namespace cg;
using namespace cg::literals;
using test::check;
using test::isNear;

constexpr float kTolerance = 1e-5f;
constexpr float kObliqueTolerance = 1e-4f;
constexpr float kWindowDistance = 2;
constexpr ImageSize kImage{2, 2};
/// Depth of At below the near plane (10 - 2) and a point 4 units deeper.
constexpr float kNearToAt = 8;
constexpr float kBeyondAt = 12;
/// tan(beta) of the cabinet projection.
constexpr float kCabinetTangent = 2;

const CameraFrame kFrame({0, 0, 10}, {0, 0, 0}, {0, 1, 10});
const ViewWindow kWindow{kWindowDistance, -1, 1, -1, 1};

Camera cameraWith(Projection projection) {
    return Camera(kFrame, kWindow, projection);
}

} // namespace

int main() {
    const Camera perspective = cameraWith(PerspectiveProjection{});
    // Pixel (column 1, row 0) = top-right corner: (x, y) = (0.5, 0.5).
    const Ray rp = perspective.rayThroughPixel(1, 0, kImage);
    check(isNear(rp.origin, {0, 0, 10}, kTolerance) &&
              isNear(rp.direction, Vec3f(0.5f, 0.5f, -kWindowDistance).normalized(), kTolerance),
          "perspective: origin at the eye, direction (0.5, 0.5, -d)");

    const Camera orthographic = cameraWith(OrthographicProjection{});
    const Ray ro = orthographic.rayThroughPixel(1, 0, kImage);
    const Ray ro2 = orthographic.rayThroughPixel(0, 1, kImage);
    // In parallel projections the ray starts on the near plane z_c = -d (z = 10 - 2 = 8).
    check(isNear(ro.origin, {0.5f, 0.5f, 8}, kTolerance) &&
              isNear(ro.direction, {0, 0, -1}, kTolerance),
          "orthographic: origin (0.5, 0.5, 8) on the near plane, direction -k");
    check(isNear(ro2.origin, {-0.5f, -0.5f, 8}, kTolerance) &&
              isNear(ro2.direction, ro.direction, kTolerance),
          "orthographic: all rays are parallel");

    // Cavalier (beta = 45, L = 1) with alpha = 0: D = (-1, 0, -1). Reference: the plane through
    // At (z = 0, p0 = 10). The ray of pixel (0.5, 0.5) passes through (0.5, 0.5, 0) and starts on
    // the near plane z = 8: (0.5 + 8, 0.5, 8).
    const Camera cavalier = cameraWith(ObliqueProjection(45_deg, 0_deg));
    const Ray rq = cavalier.rayThroughPixel(1, 0, kImage);
    check(isNear(rq.origin, {8.5f, 0.5f, 8}, kObliqueTolerance) &&
              isNear(rq.direction, Vec3f(-1, 0, -1).normalized(), kTolerance),
          "oblique cavalier (alpha=0): D = (-1, 0, -1), origin (8.5, 0.5, 8)");
    {
        const Point3f atPlane = rq.at(std::numbers::sqrt2_v<float> * kNearToAt);
        const Point3f deeper = rq.at(std::numbers::sqrt2_v<float> * kBeyondAt);
        check(isNear(atPlane, {0.5f, 0.5f, 0}, kObliqueTolerance),
              "oblique: the plane through At is not shifted");
        check(std::fabs(deeper.z + 4) < kObliqueTolerance &&
                  std::fabs((0.5f - deeper.x) - 4) < kObliqueTolerance,
              "oblique cavalier: 4 deeper than At -> shifted by 4 in the image");
    }

    // Cabinet: tan(beta) = 2 -> L = 1/2; alpha = 90 -> D = (0, -0.5, -1).
    const Degrees cabinetBeta{std::atan(kCabinetTangent) * 180 / std::numbers::pi_v<float>};
    const ObliqueProjection cabinet(cabinetBeta, 90_deg);
    check(isNear(cabinet.direction(), {0, -0.5f, -1}, kTolerance),
          "oblique cabinet (alpha=90): D = (0, -0.5, -1)");
    check(test::throws<std::invalid_argument>([] { (void)ObliqueProjection(90_deg, 0_deg); }),
          "oblique: beta = 90 (that would be orthographic) is refused");

    const Camera backToPerspective(cavalier.frame(), cavalier.window(), PerspectiveProjection{});
    check(
        isNear(backToPerspective.rayThroughPixel(1, 0, kImage).direction, rp.direction, kTolerance),
        "back to perspective");

    // Extra: the named factories give the same projectors.
    check(isNear(ObliqueProjection::cavalier(0_deg).direction(), {-1, 0, -1}, kTolerance) &&
              isNear(ObliqueProjection::cabinet(90_deg).direction(), {0, -0.5f, -1}, kTolerance),
          "oblique factories: cavalier L = 1, cabinet L = 1/2");

    return test::summary();
}
