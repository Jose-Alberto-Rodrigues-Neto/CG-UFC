// Textures: PPM reading, bilinear sampling with wrap-around, planar and spherical mappings (and
// how they follow transformations), ka/kd modulation and named materials in the scene loader.
#include <cmath>
#include <cstdio>
#include <memory>
#include <numbers>
#include <stdexcept>
#include <string>

#include "io/SceneLoader.h"
#include "io/TokenReader.h"
#include "material/Material.h"
#include "material/Texture.h"
#include "material/TextureMapping.h"
#include "math/AffineTransforms.h"
#include "support/Approx.h"
#include "support/Check.h"
#include "support/TempFile.h"

namespace {

using namespace cg;
using namespace cg::literals;
using test::check;
using test::isNear;

constexpr float kTolerance = 1e-4f;
constexpr float kLooseTolerance = 1e-3f;
constexpr Interval kRange{1e-4f, 1e30f};

const Color kRed{1, 0, 0};
const Color kGreen{0, 1, 0};
const Color kBlue{0, 0, 1};
const Color kWhite{1, 1, 1};

bool coordsAre(TexCoord uv, float u, float v, float tolerance = kTolerance) {
    const bool near = isNear(uv.u, u, tolerance) && isNear(uv.v, v, tolerance);
    if (!near) {
        std::printf("        got (u, v) = (%.6f, %.6f)\n", uv.u, uv.v);
    }
    return near;
}

void samplingTests() {
    // Top row: red, green; bottom row: blue, white.
    const Texture t(2, 2, {kRed, kGreen, kBlue, kWhite});
    check(isNear(t.sample({0.25f, 0.75f}), kRed, kTolerance),
          "center of the top-left texel (u=.25, v=.75) = red");
    check(isNear(t.sample({0.75f, 0.25f}), kWhite, kTolerance),
          "center of the bottom-right texel (u=.75, v=.25) = white");
    check(isNear(t.sample({0.50f, 0.75f}), Color(0.5f, 0.5f, 0), kTolerance),
          "halfway between red and green = (0.5, 0.5, 0)");
    check(isNear(t.sample({0.50f, 0.50f}), Color(0.5f, 0.5f, 0.5f), kTolerance),
          "center of the image = mean of the 4 = (0.5, 0.5, 0.5)");
    check(isNear(t.sample({1.25f, 0.75f}), kRed, kTolerance) &&
              isNear(t.sample({-0.75f, 0.75f}), kRed, kTolerance),
          "wrap-around: u=1.25 and u=-0.75 = red");
}

void ppmTests() {
    const test::TempFile p3("cg_texture_test_p3.ppm",
                            "P3\n# comment\n2 1\n255\n255 0 0   0 0 255\n");
    const std::string p6Bytes =
        std::string("P6\n2 1\n255\n") + std::string{'\x00', '\xff', '\x00', '\x33', '\x66', '\x99'};
    const test::TempFile p6("cg_texture_test_p6.ppm", p6Bytes);
    const test::TempFile grayscale("cg_texture_test_p5.ppm", "P5\n1 1\n255\n0");

    const Texture fromP3 = Texture::fromPpm(p3.path());
    check(fromP3.width() == 2 && fromP3.height() == 1 &&
              isNear(fromP3.texel(0, 0), kRed, kTolerance) &&
              isNear(fromP3.texel(1, 0), kBlue, kTolerance),
          "PPM P3 with a comment");
    const Texture fromP6 = Texture::fromPpm(p6.path());
    check(isNear(fromP6.texel(0, 0), kGreen, kTolerance) &&
              isNear(fromP6.texel(1, 0), Color(0.2f, 0.4f, 0.6f), kTolerance),
          "PPM P6 (51,102,153)/255 = (0.2,0.4,0.6)");
    check(test::throws<std::runtime_error>([&] { (void)Texture::fromPpm(grayscale.path()); }),
          "PPM P5 (grayscale) is refused");
}

void mappingTests() {
    {
        const TextureMapping planar(PlanarMapping{.origin = {10, 0, 10},
                                                  .uAxis = {1, 0, 0},
                                                  .vAxis = {0, 0, 1},
                                                  .uSize = 20,
                                                  .vSize = 20});
        // (5, 5, 20) from the origin -> u = 5/20, v = 20/20.
        check(coordsAre(planar.map({15, 5, 30}), 0.25f, 1.0f), "planar: (15,5,30) -> (0.25, 1.0)");
    }
    const TextureMapping spherical(SphericalMapping{.center = {5, 5, 5}});
    check(coordsAre(spherical.map({6, 5, 5}), 0.5f, 0.5f), "spherical: +x -> (0.5, 0.5)");
    check(coordsAre(spherical.map({5, 5, 6}), 0.75f, 0.5f), "spherical: +z -> (0.75, 0.5)");
    check(isNear(spherical.map({5, 6, 5}).v, 1.0f, kTolerance), "spherical: pole +y -> v = 1");
}

void materialTests() {
    Material m;
    m.ka = Color(0.2f, 0.2f, 0.2f);
    m.kd = Color(0.5f, 1, 1);
    m.ks = Color(1, 1, 1);
    m.shininess = 10;
    check(isNear(m.diffuseAt({0, 0, 0}), Color(0.5f, 1, 1), kTolerance),
          "without texture: diffuseAt = kd");
    m.texture = std::make_shared<const Texture>(Texture(1, 1, {kRed}));
    check(isNear(m.diffuseAt({0, 0, 0}), Color(0.5f, 0, 0), kTolerance) &&
              isNear(m.ambientAt({0, 0, 0}), Color(0.2f, 0, 0), kTolerance),
          "with a red texture: kd*(1,0,0) and ka*(1,0,0)");
}

void sceneLoaderTests() {
    // The texture path is relative to the scene file, so both live in the temporary directory.
    const std::string p6Bytes = std::string("P6\n1 1\n255\n") + std::string{'\x33', '\x66', '\x99'};
    const test::TempFile texture("cg_texture_test_stone.ppm", p6Bytes);
    const test::TempFile sceneFile(
        "cg_texture_test_scene.txt",
        "eye 10 10 50\nat 10 10 10\nup 10 20 50\n"
        "material stone  0.5 0.5 0.5  1 1 1  0 0 0  1\n"
        "texture stone cg_texture_test_stone.ppm planar  0 0 0  1 0 0  0 1 0  2 2\n"
        "sphere 10 10 10 2  use stone\n"
        "sphere 20 10 10 2  0.1 0.1 0.1  0.2 0.2 0.2  0 0 0  1\n");
    const Scene scene = io::loadScene(sceneFile.path());
    const bool twoObjects = scene.objects.size() == 2;
    const bool firstHit =
        twoObjects && scene.objects[0].shape().intersect(Ray({10, 10, 50}, {0, 0, -1}), kRange);
    const bool secondHit =
        twoObjects && scene.objects[1].shape().intersect(Ray({20, 10, 50}, {0, 0, -1}), kRange);
    check(firstHit && scene.objects[0].material.texture != nullptr,
          "loader: 'use stone' brings the texture");
    check(secondHit && scene.objects[1].material.texture == nullptr &&
              isNear(scene.objects[1].material.kd, Color(0.2f, 0.2f, 0.2f), kTolerance),
          "loader: the inline numeric material still works");

    // The camera is complete, so the only possible error is the undeclared material.
    const test::TempFile badScene("cg_texture_test_bad.txt",
                                  "eye 10 10 50\nat 10 10 10\nup 10 20 50\n"
                                  "sphere 10 10 10 2  use missing\n");
    std::string message;
    try {
        (void)io::loadScene(badScene.path());
    } catch (const io::ParseError& error) {
        message = error.what();
    }
    check(message.find("material not declared: missing") != std::string::npos,
          "loader: an undeclared material is refused");
}

void mappingTransformTests() {
    {
        // Spherical at (5,5,5) rotated 90 degrees around z through the center: the pole (+y)
        // goes to -x.
        TextureMapping m(SphericalMapping{.center = {5, 5, 5}});
        m.transform(transform::rotation(Axis::Z, 90_deg, {5, 5, 5}));
        check(isNear(m.map({4, 5, 5}).v, 1.0f, kLooseTolerance),
              "spherical rotated 90 around z: the pole is now at -x (v = 1)");
        // The old +x (u = 0.5, v = 0.5) went to +y.
        check(coordsAre(m.map({5, 6, 5}), 0.5f, 0.5f, kLooseTolerance),
              "spherical rotated: the old +x is now at +y (u = v = 0.5)");
        // A translation carries the center along.
        m.transform(transform::translation({10, 0, 0}));
        check(isNear(m.map({14, 5, 5}).v, 1.0f, kLooseTolerance),
              "spherical translated: the center follows");
    }
    {
        // Planar with a 10-unit tile; scale 2 -> 20-unit tile.
        TextureMapping m(PlanarMapping{
            .origin = {0, 0, 0}, .uAxis = {1, 0, 0}, .vAxis = {0, 1, 0}, .uSize = 10, .vSize = 10});
        m.transform(transform::scaling({2, 2, 2}, {0, 0, 0}));
        check(coordsAre(m.map({10, 5, 0}), 0.5f, 0.25f), "planar scaled 2x: (10,5) -> (0.5, 0.25)");
    }
    {
        // The default spherical mapping (pole +y, reference +x) matches the original formula
        // u = 0.5 + atan2(z, x) / (2 pi), v = 0.5 + asin(y / |p|) / pi.
        const TextureMapping m(SphericalMapping{});
        const Point3f p{0.3f, -0.4f, 0.8660254f};
        const float pi = std::numbers::pi_v<float>;
        const float length = std::sqrt(p.x * p.x + p.y * p.y + p.z * p.z);
        const float expectedU = 0.5f + std::atan2(p.z, p.x) / (2 * pi);
        const float expectedV = 0.5f + std::asin(p.y / length) / pi;
        check(coordsAre(m.map(p), expectedU, expectedV), "default spherical = original formula");
    }
}

} // namespace

int main() {
    samplingTests();
    ppmTests();
    mappingTests();
    materialTests();
    sceneLoaderTests();
    mappingTransformTests();
    return test::summary();
}
