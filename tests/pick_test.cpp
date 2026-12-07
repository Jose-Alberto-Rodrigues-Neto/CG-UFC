// The pick (requirement 5.1): load a scene with named objects, pick known pixels and check the
// object, its name and the hit point; then edit the picked object's material.
#include <cmath>
#include <string>

#include "io/SceneLoader.h"
#include "render/Renderer.h"
#include "support/Check.h"
#include "support/TempFile.h"

namespace {

using namespace cg;
using test::check;

constexpr float kPickEpsilon = 1e-2f;
constexpr float kPointTolerance = 0.05f;
constexpr float kColorTolerance = 1e-6f;
constexpr ImageSize kImage{500, 500};
constexpr int kCenter = 250;
/// 35 pixels right of the center: outside the front sphere (apparent radius 28 px) but inside
/// the back one (42 px).
constexpr int kBackSphereColumn = kCenter + 35;
/// Center of the side box: x_window = 100 * 50 / 210 = 23.8 -> column 249.5 + 23.8 / 0.24 = 348.7.
constexpr int kSideBoxColumn = 349;
constexpr int kCornerPixel = 5;
/// z of the front of the front sphere: center 150 + radius 10.
constexpr float kFrontSphereSurfaceZ = 160;

// Camera at z = 300 looking along -z; window +-60, d = 100, 500 x 500 (0.24 per pixel).
// The "front" sphere at (100,100,150), r 10, hides the "back" sphere (100,100,100) at the
// center; the "side" box is on the right, x from 140 to 160.
constexpr const char* kSceneText =
    "eye 100 100 300\nat 100 100 100\nup 100 200 300\nd 100\nwindow -60 60 -60 60\n"
    "sphere 100 100 100 20  0.1 0.1 0.1  0.5 0.5 0.5  0 0 0 1\nname back\n"
    "sphere 100 100 150 10  0.1 0.1 0.1  0.5 0.5 0.5  0 0 0 1\nname front\n"
    "box 140 90 90  160 110 110  0.1 0.1 0.1  0.5 0.5 0.5  0 0 0 1\nname side\n";

} // namespace

int main() {
    Scene scene = [] {
        const test::TempFile file("cg_pick_test_scene.txt", kSceneText);
        return io::loadScene(file.path());
    }();
    RenderSettings settings;
    settings.epsilon = kPickEpsilon;
    const auto pick = [&](int column, int row) {
        return pickObject(scene, settings, column, row, kImage);
    };
    const auto nameOf = [&](const Intersection& i) {
        return scene.objects[i.objectIndex].name;
    };

    // Image center: the front sphere, t = 300 - 150 - 10 = 140.
    const auto center = pick(kCenter, kCenter);
    check(center && center->objectIndex == 1 && nameOf(*center) == "front",
          "center: hits the front sphere (index 1)");
    check(center && std::fabs(center->hit.point.z - kFrontSphereSurfaceZ) < kPointTolerance,
          "center: point on the front of the sphere (z ~ 160)");

    const auto right = pick(kBackSphereColumn, kCenter);
    check(right && right->objectIndex == 0 && nameOf(*right) == "back",
          "35 px to the right: hits the back sphere");

    const auto side = pick(kSideBoxColumn, kCenter);
    check(side && nameOf(*side) == "side" &&
              scene.objects[side->objectIndex].shape().kindName() == "mesh",
          "column 349: hits the box (mesh) 'side'");

    check(!pick(kCornerPixel, kCornerPixel), "corner: hits nothing");
    check(!pick(-1, 600), "pixel outside the image: hits nothing");

    // The picked object's material is reachable and editable.
    check(center &&
              std::fabs(scene.objects[center->objectIndex].material.kd.r - 0.5f) < kColorTolerance,
          "the picked object exposes its material (kd = 0.5 from the file)");
    if (center) {
        scene.objects[center->objectIndex].material.kd = Color(1, 0, 0);
    }
    const auto again = pick(kCenter, kCenter);
    check(again &&
              std::fabs(scene.objects[again->objectIndex].material.kd.r - 1) < kColorTolerance &&
              scene.objects[again->objectIndex].material.kd.g == 0,
          "the material edit shows up in the next pick");

    return test::summary();
}
