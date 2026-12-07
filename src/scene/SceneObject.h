#pragma once

#include <memory>
#include <string>

#include "geometry/Shape.h"
#include "material/Material.h"

namespace cg {

/// An object of the scene: a shape with a material, a name for the pick and a shadow flag.
class SceneObject {
public:
    SceneObject(std::unique_ptr<Shape> shape, Material material);

    [[nodiscard]] const Shape& shape() const { return *shape_; }

    /// Transforms the geometry and, with it, the texture mapping, so the texture stays attached
    /// to the surface. If the shape rejects the matrix nothing changes.
    void transform(const Matrix4& m);

    Material material;
    /// Name shown by the pick (token `name`).
    std::string name;
    /// When false (token `noshadow`), the object does not block shadow rays; used for the glass
    /// bulb around a point light, which would otherwise put the whole scene in its shadow.
    bool castsShadow = true;

private:
    std::unique_ptr<Shape> shape_;
};

} // namespace cg
