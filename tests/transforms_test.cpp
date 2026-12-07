// Affine transformations (translation, rotation, scale, shear, mirror), quaternions, the inverse
// and the similarity test, and transformations applied to shapes. Expected values are worked out
// by hand in the comments.
#include <cmath>
#include <cstdio>
#include <string>

#include "geometry/Cone.h"
#include "geometry/Cylinder.h"
#include "geometry/MeshFactory.h"
#include "geometry/Plane.h"
#include "geometry/Sphere.h"
#include "math/AffineTransforms.h"
#include "math/Quaternion.h"
#include "support/Approx.h"
#include "support/Check.h"

namespace {

using namespace cg;
using namespace cg::literals;
using test::check;
using test::isNear;

constexpr float kPointTolerance = 1e-4f;
constexpr float kHitTolerance = 1e-3f;
constexpr double kMatrixTolerance = 1e-9;
constexpr double kExactTolerance = 1e-12;
constexpr Interval kRange{1e-4f, 1e30f};
/// tan(30 degrees) * 2.
constexpr float kShearXzZ = 1.154701f;
/// Returned by `hitDistance` when the ray misses.
constexpr float kMiss = -1.0f;

void pointMapsTo(const Matrix4& m, const Point3f& p, const Point3f& expected,
                 const std::string& name) {
    check(isNear(m.transform(p), expected, kPointTolerance), name);
}

float hitDistance(const Shape& shape, const Ray& ray, Vec3f* normal = nullptr) {
    const auto hit = shape.intersect(ray, kRange);
    if (!hit) {
        return kMiss;
    }
    if (normal != nullptr) {
        *normal = hit->normal;
    }
    return hit->t;
}

void translationAndRotationTests() {
    pointMapsTo(transform::translation({1, 2, 3}), {4, 5, 6}, {5, 7, 9},
                "translation: (4,5,6) + (1,2,3) = (5,7,9)");
    check(isNear(transform::translation({1, 2, 3}).transform(Vec3f{4, 5, 6}), {4, 5, 6},
                 kPointTolerance),
          "translation: a vector (w=0) does not change");

    pointMapsTo(transform::rotation(Axis::Z, 90_deg), {1, 0, 0}, {0, 1, 0}, "Rz(90): x -> y");
    pointMapsTo(transform::rotation(Axis::X, 90_deg), {0, 1, 0}, {0, 0, 1}, "Rx(90): y -> z");
    pointMapsTo(transform::rotation(Axis::Y, 90_deg), {0, 0, 1}, {1, 0, 0}, "Ry(90): z -> x");
    pointMapsTo(transform::rotation(Axis::Z, 90_deg, {10, 10, 0}), {11, 10, 0}, {10, 11, 0},
                "Rz(90) around pivot (10,10,0)");
    pointMapsTo(transform::rotation(Axis::Z, 90_deg, {10, 10, 0}), {10, 10, 5}, {10, 10, 5},
                "Rz around a pivot: a point on the axis stays put");
}

void scaleShearMirrorTests() {
    pointMapsTo(transform::scaling({2, 3, 4}, {1, 1, 1}), {2, 2, 2}, {3, 4, 5},
                "scale (2,3,4) with fixed point (1,1,1)");
    pointMapsTo(transform::scaling({2, 3, 4}, {1, 1, 1}), {1, 1, 1}, {1, 1, 1},
                "scale: the fixed point does not move");

    // Shear: the displaced coordinate moves by tan(angle) times the source coordinate.
    pointMapsTo(transform::shear(Axis::X, Axis::Y, 45_deg, {0, 0, 0}), {0, 2, 0}, {2, 2, 0},
                "shear x by y, 45: x += y");
    pointMapsTo(transform::shear(Axis::Y, Axis::X, 45_deg, {0, 0, 0}), {3, 0, 0}, {3, 3, 0},
                "shear y by x, 45: y += x");
    pointMapsTo(transform::shear(Axis::Z, Axis::X, 30_deg, {0, 0, 0}), {2, 0, 0}, {2, 0, kShearXzZ},
                "shear z by x, 30: z += tan30 x");
    pointMapsTo(transform::shear(Axis::Y, Axis::Z, 45_deg, {0, 0, 0}), {0, 0, 4}, {0, 4, 4},
                "shear y by z, 45: y += z");
    pointMapsTo(transform::shear(Axis::X, Axis::Y, 45_deg, {0, 1, 0}), {0, 3, 0}, {2, 3, 0},
                "shear with pivot (0,1,0): x += (y-1)");
    check(test::throws<std::invalid_argument>(
              [] { (void)transform::shear(Axis::X, Axis::X, 10_deg, {0, 0, 0}); }),
          "shear: displaced axis equal to the source axis is refused");

    pointMapsTo(transform::reflection({0, 0, 5}, {0, 0, 1}), {1, 2, 8}, {1, 2, 2},
                "mirror across the plane z=5");
    pointMapsTo(transform::reflection({0, 0, 0}, {1, -1, 0}), {3, 1, 0}, {1, 3, 0},
                "mirror across the plane x=y");
    // Plane x - y = 2 (through (2,0,0)): (5,1,0) -> (3,3,0).
    pointMapsTo(transform::reflection({2, 0, 0}, {1, -1, 0}), {5, 1, 0}, {3, 3, 0},
                "mirror across the plane x-y=2");
    const Matrix4 mirror = transform::reflection({2, 0, 0}, {1, -1, 0});
    check(isNear(mirror * mirror, Matrix4(), kMatrixTolerance), "mirror applied twice = identity");
    check(std::fabs(mirror.linearDeterminant() + 1.0) < kExactTolerance, "mirror: det = -1");
}

void quaternionTests() {
    const Quaternion q = Quaternion::fromAxisAngle({0, 0, 1}, 90_deg);
    check(std::fabs(q.norm() - 1.0) < kExactTolerance, "unit quaternion");
    check(isNear(q.rotate({1, 0, 0}), {0, 1, 0}, kPointTolerance),
          "q v q*: 90 degrees around z takes x to y");
    check(isNear(q.toMatrix(), transform::rotation(Axis::Z, 90_deg), kMatrixTolerance),
          "quaternion matrix = Rz(90)");
    // 120 degrees around (1,1,1) permutes the axes: x -> y -> z -> x.
    const Quaternion q3 = Quaternion::fromAxisAngle({1, 1, 1}, 120_deg);
    check(isNear(q3.rotate({1, 0, 0}), {0, 1, 0}, kPointTolerance) &&
              isNear(q3.rotate({0, 1, 0}), {0, 0, 1}, kPointTolerance),
          "q v q*: 120 degrees around (1,1,1) permutes x->y->z");
}

void arbitraryAxisTests() {
    const Point3f p1{1, 2, 3};
    const Point3f p2{4, 6, 8};
    const Degrees angle{37.0};
    const Matrix4 byQuaternion = transform::rotationAboutLineQuaternion(p1, p2, angle);
    const Matrix4 byChangeOfBasis = transform::rotationAboutLine(p1, p2, angle);
    check(isNear(byQuaternion, byChangeOfBasis, kMatrixTolerance),
          "arbitrary axis: quaternion and change of basis give the same matrix");
    pointMapsTo(byChangeOfBasis, {7, 10, 13}, {7, 10, 13},
                "arbitrary axis: a point of the axis (P1 + 2(P2-P1)) stays put");
    const auto distanceToAxis = [&](const Point3f& p) {
        const Vec3f d = (p2 - p1).normalized();
        const Vec3f w = p - p1;
        return (w - d * w.dot(d)).length();
    };
    const Point3f x{10, -3, 5};
    check(std::fabs(distanceToAxis(x) - distanceToAxis(byChangeOfBasis.transform(x))) <
              kPointTolerance,
          "arbitrary axis: the distance to the axis is preserved");
    // An axis parallel to x uses the other helper vector: it must match Rx.
    check(isNear(transform::rotationAboutLine({0, 0, 0}, {1, 0, 0}, 90_deg),
                 transform::rotation(Axis::X, 90_deg), kMatrixTolerance),
          "change of basis with the x axis = Rx(90)");
}

void inverseAndSimilarityTests() {
    const Matrix4 m = transform::translation({3, -2, 7}) *
                      transform::shear(Axis::X, Axis::Z, 30_deg, {1, 1, 1}) *
                      transform::rotation(Axis::Y, 25_deg);
    check(isNear(m * m.inverseAffine(), Matrix4(), kExactTolerance), "M * M^-1 = I (with shear)");
    const auto uniform = transform::scaling({2, 2, 2}, {0, 0, 0}).similarityScale();
    check(uniform && std::fabs(*uniform - 2) < kExactTolerance, "uniform scale 2: similarity, s=2");
    check(!transform::shear(Axis::X, Axis::Y, 20_deg, {0, 0, 0}).similarityScale(),
          "a shear is not a similarity");
    check(!transform::scaling({1, 2, 1}).similarityScale(),
          "a non-uniform scale is not a similarity");
    const auto mirror = transform::reflection({0, 0, 0}, {1, 2, 3}).similarityScale();
    check(mirror && std::fabs(*mirror - 1) < kExactTolerance, "a mirror is a similarity, s=1");
}

void transformedShapeTests() {
    {
        Sphere sphere({10, 10, 10}, 2);
        sphere.transform(transform::translation({5, 0, 0})); // center (15,10,10)
        check(std::fabs(hitDistance(sphere, Ray({15, 10, 0}, {0, 0, 1})) - 8) < kHitTolerance,
              "translated sphere: t=8");
        sphere.transform(transform::scaling({2, 2, 2}, {15, 10, 10})); // radius 4
        check(std::fabs(hitDistance(sphere, Ray({15, 10, 0}, {0, 0, 1})) - 6) < kHitTolerance,
              "scaled sphere (r=4): t=6");
        check(test::throws<UnsupportedTransform>(
                  [&] { sphere.transform(transform::shear(Axis::X, Axis::Y, 20_deg, {0, 0, 0})); }),
              "sphere: shear refused with UnsupportedTransform");
    }
    {
        // Axis +y rotated 90 degrees around z (pivot at the base) becomes -x: x from 5 to 10.
        Cylinder cylinder({10, 10, 10}, {0, 1, 0}, 1, 5, true);
        cylinder.transform(transform::rotation(Axis::Z, 90_deg, {10, 10, 10}));
        Vec3f normal;
        const float t = hitDistance(cylinder, Ray({7, 10, 0}, {0, 0, 1}), &normal);
        check(std::fabs(t - 9) < kHitTolerance && isNear(normal, {0, 0, -1}, kPointTolerance),
              "rotated cylinder (axis -x): side t=9");
        check(hitDistance(cylinder, Ray({11, 10, 0}, {0, 0, 1})) < 0,
              "rotated cylinder: x=11 is outside");
    }
    {
        // Cone base (10,0,10), axis +y, R=3, H=6, mirrored across y=20: base (10,40,10), axis -y,
        // apex (10,34,10). At y=37 (h=3) the radius is 1.5.
        Cone cone({10, 0, 10}, {0, 1, 0}, 3, 6, true);
        cone.transform(transform::reflection({0, 20, 0}, {0, 1, 0}));
        check(std::fabs(hitDistance(cone, Ray({10, 37, 0}, {0, 0, 1})) - 8.5f) < kHitTolerance,
              "cone mirrored across y=20: t=8.5");
    }
    {
        // Box (0,0,0)-(2,2,2) sheared x by y, 45: at height y, x runs from y to 2 + y.
        TriangleMesh box = mesh::makeBox({0, 0, 0}, {2, 2, 2});
        box.transform(transform::shear(Axis::X, Axis::Y, 45_deg, {0, 0, 0}));
        check(std::fabs(hitDistance(box, Ray({3.2f, 1.5f, 10}, {0, 0, -1})) - 8) < kHitTolerance,
              "sheared box: at y=1.5, x=3.2 hits (t=8)");
        check(hitDistance(box, Ray({3.2f, 0.5f, 10}, {0, 0, -1})) < 0,
              "sheared box: at y=0.5, x=3.2 misses");
        const auto bounds = box.bounds();
        check(bounds && isNear(bounds->max, {4, 2, 2}, kPointTolerance),
              "sheared box: bounding box updated (max x = 4)");
    }
}

void extraTests() {
    Cylinder cylinder({10, 10, 10}, {0, 1, 0}, 1, 5, true);
    const bool refused = test::throws<UnsupportedTransform>(
        [&] { cylinder.transform(transform::shear(Axis::X, Axis::Y, 20_deg, {0, 0, 0})); });
    check(refused && isNear(cylinder.body().base, {10, 10, 10}, kPointTolerance),
          "cylinder: shear refused with UnsupportedTransform, shape unchanged");
    Plane plane({0, 0, 0}, {0, 1, 0});
    check(!test::throws<std::exception>(
              [&] { plane.transform(transform::shear(Axis::X, Axis::Y, 20_deg, {0, 0, 0})); }),
          "plane: shear accepted");
    check(test::throws<std::invalid_argument>(
              [] { (void)transform::rotationAboutLine({1, 1, 1}, {1, 1, 1}, 10_deg); }),
          "rotation about a degenerate line (P1 = P2) is refused");
    check(test::throws<std::domain_error>(
              [] { (void)transform::scaling({1, 0, 1}).inverseAffine(); }),
          "inverse of a singular matrix (zero scale) is refused");
}

} // namespace

int main() {
    translationAndRotationTests();
    scaleShearMirrorTests();
    quaternionTests();
    arbitraryAxisTests();
    inverseAndSimilarityTests();
    transformedShapeTests();
    extraTests();
    return test::summary();
}
