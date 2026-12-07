#pragma once

#include <array>
#include <vector>

#include "geometry/Shape.h"

namespace cg {

/// Vertex indices of one triangle, counter-clockwise when seen from the front.
using Triangle = std::array<int, 3>;

/// Indexed triangle mesh. Rays are tested with Moller-Trumbore (double precision) after a
/// bounding-box rejection test; shading uses the flat face normal.
class TriangleMesh final : public Shape {
public:
    /// Throws std::invalid_argument for an empty mesh or an out-of-range vertex index.
    TriangleMesh(std::vector<Point3f> vertices, std::vector<Triangle> triangles);

    [[nodiscard]] std::optional<SurfaceHit> intersect(const Ray& ray,
                                                      Interval range) const override;
    [[nodiscard]] std::optional<Aabb> bounds() const override { return bounds_; }
    /// Any affine map, shear included: every vertex is transformed.
    void transform(const Matrix4& m) override;
    [[nodiscard]] std::string_view kindName() const override { return "mesh"; }

    [[nodiscard]] const std::vector<Point3f>& vertices() const { return vertices_; }
    [[nodiscard]] const std::vector<Triangle>& triangles() const { return triangles_; }

private:
    std::vector<Point3f> vertices_;
    std::vector<Triangle> triangles_;
    Aabb bounds_;
};

} // namespace cg
