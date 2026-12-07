#pragma once

#include <filesystem>

#include "geometry/TriangleMesh.h"

/// Ways of building triangle meshes.
namespace cg::mesh {

/// Axis-aligned box between two opposite corners (12 triangles, normals pointing outwards).
[[nodiscard]] TriangleMesh makeBox(const Point3f& corner, const Point3f& oppositeCorner);

/// Reads the geometry of a Wavefront OBJ file: `v x y z` and `f i j k ...` lines. Face indices
/// start at 1, may be negative (relative to the end) and may carry texture/normal indices
/// (`i/t/n`, `i//n`), which are ignored. Polygons are split into triangle fans; every other
/// statement is ignored. Throws std::runtime_error with the line number on malformed input.
[[nodiscard]] TriangleMesh readObj(const std::filesystem::path& path);

} // namespace cg::mesh
