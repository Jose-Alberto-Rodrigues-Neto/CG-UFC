#include "io/Directives.h"
#include "math/AffineTransforms.h"
#include "math/Quaternion.h"

/// Transformations apply to the last object declared.
namespace cg::io {
namespace {

Axis readAxis(TokenReader& reader, std::string_view what) {
    const std::string_view token = reader.word(what);
    const auto axis = parseAxis(token);
    if (!axis) {
        reader.fail(std::string(what) + " must be x, y or z");
    }
    return *axis;
}

void apply(DirectiveContext& c, const Matrix4& m) {
    c.draft.lastObject().transform(m);
}

// translate tx ty tz
void translate(DirectiveContext& c) {
    apply(c, transform::translation(c.reader.vector("translation")));
}

// scale sx sy sz fixed_point(3)
void scale(DirectiveContext& c) {
    const Vec3f factors = c.reader.vector("scale factors");
    const Point3f fixedPoint = c.reader.point("scale fixed point");
    apply(c, transform::scaling(Vec3d(factors), fixedPoint));
}

// rotate x|y|z degrees pivot(3)
void rotate(DirectiveContext& c) {
    const Axis axis = readAxis(c.reader, "rotation axis");
    const Degrees angle{c.reader.number("rotation angle")};
    const Point3f pivot = c.reader.point("rotation pivot");
    apply(c, transform::rotation(axis, angle, pivot));
}

// rotate_axis degrees P1(3) P2(3) quat|base
void rotateAboutLine(DirectiveContext& c) {
    const Degrees angle{c.reader.number("rotation angle")};
    const Point3f p1 = c.reader.point("axis point P1");
    const Point3f p2 = c.reader.point("axis point P2");
    const std::string_view method = c.reader.word("rotation method");
    if (method == "quat") {
        apply(c, transform::rotationAboutLineQuaternion(p1, p2, angle));
    } else if (method == "base") {
        apply(c, transform::rotationAboutLine(p1, p2, angle));
    } else {
        c.reader.fail("rotate_axis method must be quat or base");
    }
}

// shear xy|xz|yz direction degrees pivot(3)
// The plane names two axes; the direction is the one that moves, the other drives it.
// Example: "shear xy x 30 ..." gives x' = x + tan(30) y around the pivot.
void shear(DirectiveContext& c) {
    const std::string_view plane = c.reader.word("shear plane");
    const Axis displaced = readAxis(c.reader, "shear direction");
    const Degrees angle{c.reader.number("shear angle")};
    const Point3f pivot = c.reader.point("shear pivot");
    constexpr std::size_t kPlaneNameLength = 2;
    const auto first =
        plane.size() == kPlaneNameLength ? parseAxis(plane.substr(0, 1)) : std::nullopt;
    const auto second =
        plane.size() == kPlaneNameLength ? parseAxis(plane.substr(1, 1)) : std::nullopt;
    if (!first || !second || *first == *second || (displaced != *first && displaced != *second)) {
        c.reader.fail("invalid shear: plane '" + std::string(plane) + "', direction " +
                      name(displaced));
    }
    const Axis source = displaced == *first ? *second : *first;
    apply(c, transform::shear(displaced, source, angle, pivot));
}

// mirror point_on_plane(3) normal(3)
void mirror(DirectiveContext& c) {
    const Point3f point = c.reader.point("mirror plane point");
    const Vec3f normal = c.reader.vector("mirror plane normal");
    apply(c, transform::reflection(point, normal));
}

} // namespace

void addTransformDirectives(DirectiveTable& table) {
    table.emplace("translate", translate);
    table.emplace("scale", scale);
    table.emplace("rotate", rotate);
    table.emplace("rotate_axis", rotateAboutLine);
    table.emplace("shear", shear);
    table.emplace("mirror", mirror);
}

} // namespace cg::io
