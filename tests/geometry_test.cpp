// Ray-shape intersections, bounding boxes and the first-octant check. Every expected value is
// worked out by hand in the comment next to it.
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>

#include "camera/Camera.h"
#include "geometry/Cone.h"
#include "geometry/Cylinder.h"
#include "geometry/MeshFactory.h"
#include "geometry/Plane.h"
#include "geometry/Sphere.h"
#include "scene/FirstOctantCheck.h"
#include "scene/Scene.h"
#include "support/Approx.h"
#include "support/Check.h"
#include "support/TempFile.h"

namespace {

using namespace cg;
using test::check;
using test::isNear;

constexpr float kTolerance = 1e-3f;
constexpr Interval kRange{1e-4f, 1e30f};
/// Coordinates of the point at s = 4 along the axis (1,1,0)/sqrt(2): 5 + 4/sqrt(2).
constexpr float kTiltedAxisPoint = 7.828427f;
/// Half-extent of a unit disk whose normal is (1,1,0)/sqrt(2), along x or y: sqrt(1 - 1/2).
constexpr float kTiltedDiskExtent = 0.707107f;
/// Axis length 10 projected on x or y: 10/sqrt(2).
constexpr float kTiltedAxisSpan = 7.071068f;

bool hitsAt(const Shape& shape, const Ray& ray, float t, const Vec3f& normal,
            const std::string& name) {
    const auto hit = shape.intersect(ray, kRange);
    const bool passed =
        hit && isNear(hit->t, t, kTolerance) && isNear(hit->normal, normal, kTolerance);
    if (!passed && hit) {
        std::printf("        got t=%.6f n=(%.4f, %.4f, %.4f)\n", hit->t, hit->normal.x,
                    hit->normal.y, hit->normal.z);
    }
    return check(passed, name);
}

void misses(const Shape& shape, const Ray& ray, const std::string& name) {
    const auto hit = shape.intersect(ray, kRange);
    if (hit) {
        std::printf("        got t=%.6f\n", hit->t);
    }
    check(!hit, name);
}

bool boxIs(const std::optional<Aabb>& box, const Point3f& min, const Point3f& max) {
    return box && isNear(box->min, min, kTolerance) && isNear(box->max, max, kTolerance);
}

/// Any valid camera: the first-octant check does not look at it.
Camera anyCamera() {
    return Camera(CameraFrame({0, 0, 10}, {0, 0, 0}, {0, 1, 10}), ViewWindow{});
}

const Material kMaterial{};

void cylinderTests() {
    // Base (10,0,10), axis +y, R = 2, H = 5.
    const Cylinder capped({10, 0, 10}, {0, 1, 0}, 2, 5, true);
    const Cylinder open({10, 0, 10}, {0, 1, 0}, 2, 5, false);
    // From (10,2,0) along +z: side at z = 10 - 2 = 8 -> t = 8, n = -z.
    hitsAt(capped, Ray({10, 2, 0}, {0, 0, 1}), 8, {0, 0, -1}, "cylinder: side, t=8");
    // From (10,10,10) along -y: top cap at y = 5 -> t = 5, n = +y.
    hitsAt(capped, Ray({10, 10, 10}, {0, -1, 0}), 5, {0, 1, 0}, "cylinder: top cap, t=5");
    // Same ray without caps: it runs down the axis and never touches the side.
    misses(open, Ray({10, 10, 10}, {0, -1, 0}), "open cylinder: ray along the axis misses");
    // Ray at y = 6 (above H): misses.
    misses(capped, Ray({10, 6, 0}, {0, 0, 1}), "cylinder: above the height, misses");
    // Open cylinder seen from inside: from (10,1,10) along +x it hits x = 12, t = 2, with the
    // normal turned against the ray (-x).
    hitsAt(open, Ray({10, 1, 10}, {1, 0, 0}), 2, {-1, 0, 0}, "open cylinder: from inside, t=2");
    // Tilted axis d = (1,1,0)/sqrt2, base (5,5,5), R = 1, H = 10. A ray from the axis point at
    // s = 4, raised to z = 20, going -z is perpendicular to the axis -> t = 15 - 1 = 14, n = +z.
    const Cylinder tilted({5, 5, 5}, {1, 1, 0}, 1, 10, true);
    hitsAt(tilted, Ray({kTiltedAxisPoint, kTiltedAxisPoint, 20}, {0, 0, -1}), 14, {0, 0, 1},
           "tilted cylinder: t=14");
}

void coneTests() {
    // Base (10,0,10), axis +y, R = 3, H = 6, apex (10,6,10); cos^2 = 36/45 = 0.8; the radius at
    // height h is 3(6-h)/6.
    const Cone capped({10, 0, 10}, {0, 1, 0}, 3, 6, true);
    const Cone open({10, 0, 10}, {0, 1, 0}, 3, 6, false);
    // From (10,3,0) along +z: at h = 3 the radius is 1.5 -> z = 8.5, t = 8.5.
    // Normal: 0.8 (P-V) - ((P-V).d) d with P-V = (0,-3,-1.5) -> (0,0.6,-1.2) -> (0,0.4472,-0.8944).
    hitsAt(capped, Ray({10, 3, 0}, {0, 0, 1}), 8.5f, {0, 0.447214f, -0.894427f},
           "cone: side, t=8.5");
    // From (10,-5,10) along +y: base at y = 0 -> t = 5, n = -y.
    hitsAt(capped, Ray({10, -5, 10}, {0, 1, 0}), 5, {0, -1, 0}, "cone: base, t=5");
    // Without the base, from (11,-5,10) along +y: side from inside where the radius is 1 -> h = 4,
    // t = 9.
    {
        const auto hit = open.intersect(Ray({11, -5, 10}, {0, 1, 0}), kRange);
        check(hit && isNear(hit->t, 9.0f, kTolerance), "open cone: from inside, t=9");
    }
    // Ray above the apex at y = 7 (the "shadow" nappe must be discarded): misses.
    misses(capped, Ray({10, 7, 0}, {0, 0, 1}), "cone: above the apex, misses");
    // Ray parallel to a generatrix (a = 0): must not produce NaN; only a finite t is accepted.
    {
        const auto hit = capped.intersect(Ray({13, -1, 12}, {-3, 6, 0}), kRange);
        check(!hit || std::isfinite(hit->t), "cone: ray parallel to a generatrix gives no NaN");
    }
}

void meshTests() {
    // Box from (1,1,1) to (3,3,3).
    const TriangleMesh box = mesh::makeBox({1, 1, 1}, {3, 3, 3});
    hitsAt(box, Ray({2, 2, 10}, {0, 0, -1}), 7, {0, 0, 1}, "box: face z=3, t=7");
    hitsAt(box, Ray({0, 2, 2}, {1, 0, 0}), 1, {-1, 0, 0}, "box: face x=1, t=1");
    // Through the diagonal of a face (the edge shared by two triangles): no gap.
    hitsAt(box, Ray({2, 2, -5}, {0, 0, 1}), 6, {0, 0, -1}, "box: diagonal of face z=1, t=6");
    misses(box, Ray({5, 5, 10}, {0, 0, -1}), "box: outside, misses");
    // Geometric normals (before being turned against the ray) point outwards.
    {
        bool outwards = true;
        const Point3f center{2, 2, 2};
        for (const Triangle& face : box.triangles()) {
            const Point3f& a = box.vertices()[static_cast<std::size_t>(face[0])];
            const Point3f& b = box.vertices()[static_cast<std::size_t>(face[1])];
            const Point3f& c = box.vertices()[static_cast<std::size_t>(face[2])];
            const Vec3f n = (b - a).cross(c - a);
            if (n.dot(a - center) <= 0) {
                outwards = false;
            }
        }
        check(outwards && box.triangles().size() == 12, "box: 12 triangles with outward normals");
    }
    // OBJ: a square (4 vertices, one quad face written as "i/t/n") -> 2 triangles.
    {
        const test::TempFile file("cg_geometry_test_quad.obj",
                                  "# square\nv 1 1 5\nv 4 1 5\nv 4 4 5\nv 1 4 5\nvt 0 0\n"
                                  "f 1/1/1 2/1/1 3/1/1 4/1/1\n");
        const TriangleMesh square = mesh::readObj(file.path());
        check(square.triangles().size() == 2 && square.vertices().size() == 4,
              "OBJ: a quad becomes 2 triangles");
        hitsAt(square, Ray({3, 3, 10}, {0, 0, -1}), 5, {0, 0, 1}, "OBJ: square at z=5, t=5");
    }
}

void boundsTests() {
    const Cylinder cylinder({10, 0, 10}, {0, 1, 0}, 2, 5, true);
    const Cone cone({10, 0, 10}, {0, 1, 0}, 3, 6, true);
    const Cylinder tilted({5, 5, 5}, {1, 1, 0}, 1, 10, true);
    check(boxIs(cylinder.bounds(), {8, 0, 8}, {12, 5, 12}), "cylinder: box (8,0,8)-(12,5,12)");
    check(boxIs(cone.bounds(), {7, 0, 7}, {13, 6, 13}), "cone: box (7,0,7)-(13,6,13)");
    // Axis (1,1,0)/sqrt2, R = 1: the disks extend sqrt(1 - 0.5) = 0.7071 in x and y, 1 in z.
    check(boxIs(tilted.bounds(), {5 - kTiltedDiskExtent, 5 - kTiltedDiskExtent, 4},
                {5 + kTiltedAxisSpan + kTiltedDiskExtent, 5 + kTiltedAxisSpan + kTiltedDiskExtent,
                 6}),
          "tilted cylinder: exact box of the end disks");
}

void firstOctantTests() {
    {
        Scene inside(anyCamera());
        inside.objects.emplace_back(std::make_unique<Sphere>(Point3f{10, 10, 10}, 5.0f), kMaterial);
        inside.objects.emplace_back(
            std::make_unique<TriangleMesh>(mesh::makeBox({1, 1, 1}, {3, 3, 3})), kMaterial);
        check(findObjectsOutsideFirstOctant(inside).empty(),
              "first octant: positive sphere and box pass");
    }
    {
        Scene outside(anyCamera());
        outside.objects.emplace_back(std::make_unique<Sphere>(Point3f{5, 5, 5}, 6.0f),
                                     kMaterial); // x min = -1
        outside.objects.emplace_back(
            std::make_unique<Cylinder>(Point3f{10, 0, 10}, Vec3f{0, 1, 0}, 2.0f, 5.0f, true),
            kMaterial); // y min = 0
        outside.objects.emplace_back(std::make_unique<Plane>(Point3f{0, 1, 0}, Vec3f{0, 1, 0}),
                                     kMaterial); // unbounded
        const auto problems = findObjectsOutsideFirstOctant(outside);
        for (const auto& problem : problems) {
            std::printf("        %s\n", problem.c_str());
        }
        check(problems.size() == 3,
              "first octant: negative sphere, cylinder at y=0 and plane are reported");
    }
}

void extraTests() {
    const Sphere sphere({0, 0, 0}, 1);
    const Plane plane({0, 0, 0}, {0, 1, 0});
    const Cylinder cylinder({0, 0, 0}, {0, 1, 0}, 1, 1, true);
    const Cone cone({0, 0, 0}, {0, 1, 0}, 1, 1, true);
    const TriangleMesh box = mesh::makeBox({0, 0, 0}, {1, 1, 1});
    check(sphere.kindName() == "sphere" && plane.kindName() == "plane" &&
              cylinder.kindName() == "cylinder" && cone.kindName() == "cone" &&
              box.kindName() == "mesh",
          "kindName: sphere, plane, cylinder, cone, mesh");
    check(test::throws<std::invalid_argument>([] { (void)Sphere({0, 0, 0}, 0); }) &&
              test::throws<std::invalid_argument>([] { (void)Plane({0, 0, 0}, {0, 0, 0}); }),
          "invalid shapes are refused (zero radius, zero normal)");
}

} // namespace

int main() {
    cylinderTests();
    coneTests();
    meshTests();
    boundsTests();
    firstOctantTests();
    extraTests();
    return test::summary();
}
