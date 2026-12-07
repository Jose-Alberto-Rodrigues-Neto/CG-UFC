#include <memory>

#include "geometry/Cone.h"
#include "geometry/Cylinder.h"
#include "geometry/MeshFactory.h"
#include "geometry/Plane.h"
#include "geometry/Sphere.h"
#include "io/Directives.h"

namespace cg::io {
namespace {

/// Reads the material that ends every object directive and adds the object to the scene.
void addObject(DirectiveContext& c, std::unique_ptr<Shape> shape) {
    Material material = readMaterial(c);
    c.draft.objects.emplace_back(std::move(shape), std::move(material));
}

// sphere center(3) radius <material>
void sphere(DirectiveContext& c) {
    const Point3f center = c.reader.point("sphere center");
    const float radius = c.reader.number("sphere radius");
    addObject(c, std::make_unique<Sphere>(center, radius));
}

// plane point(3) normal(3) <material>
void plane(DirectiveContext& c) {
    const Point3f point = c.reader.point("plane point");
    const Vec3f normal = c.reader.vector("plane normal");
    addObject(c, std::make_unique<Plane>(point, normal));
}

/// Shared syntax of cylinders and cones: base(3) axis(3) radius height capped(0/1) <material>.
template <typename AxialShape>
void axialShape(DirectiveContext& c) {
    const Point3f base = c.reader.point("base center");
    const Vec3f axis = c.reader.vector("axis");
    const float radius = c.reader.number("radius");
    const float height = c.reader.number("height");
    const bool capped = c.reader.integer("capped flag (0 or 1)") != 0;
    addObject(c, std::make_unique<AxialShape>(base, axis, radius, height, capped));
}

// mesh file.obj <material>   (path relative to the scene file)
void objMesh(DirectiveContext& c) {
    const std::filesystem::path file = c.reader.resolve(c.reader.word("OBJ file"));
    addObject(c, std::make_unique<TriangleMesh>(mesh::readObj(file)));
}

// box min(3) max(3) <material>   (a 12-triangle mesh)
void box(DirectiveContext& c) {
    const Point3f corner = c.reader.point("box corner");
    const Point3f opposite = c.reader.point("box corner");
    addObject(c, std::make_unique<TriangleMesh>(mesh::makeBox(corner, opposite)));
}

// name text   (name of the last object, shown by the pick)
void name(DirectiveContext& c) {
    c.draft.lastObject().name = c.reader.word("object name");
}

// noshadow   (the last object does not block shadow rays)
void noShadow(DirectiveContext& c) {
    c.draft.lastObject().castsShadow = false;
}

} // namespace

void addObjectDirectives(DirectiveTable& table) {
    table.emplace("sphere", sphere);
    table.emplace("plane", plane);
    table.emplace("cylinder", axialShape<Cylinder>);
    table.emplace("cone", axialShape<Cone>);
    table.emplace("mesh", objMesh);
    table.emplace("box", box);
    table.emplace("name", name);
    table.emplace("noshadow", noShadow);
}

} // namespace cg::io
