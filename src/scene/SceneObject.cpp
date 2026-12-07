#include "scene/SceneObject.h"

#include <stdexcept>

namespace cg {

SceneObject::SceneObject(std::unique_ptr<Shape> shape, Material appearance)
    : material(std::move(appearance)), shape_(std::move(shape)) {
    if (!shape_) {
        throw std::invalid_argument("scene object without a shape");
    }
}

void SceneObject::transform(const Matrix4& m) {
    shape_->transform(m); // throws before anything changes if the shape rejects m
    material.mapping.transform(m);
}

} // namespace cg
