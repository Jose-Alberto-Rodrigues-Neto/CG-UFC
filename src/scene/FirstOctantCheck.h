#pragma once

#include <string>
#include <vector>

#include "scene/Scene.h"

namespace cg {

/// Requirement 1.2: every object must lie in the first octant (x, y, z > 0). The check uses each
/// object's bounding box; unbounded shapes (the infinite plane) are reported because they cannot
/// satisfy it. Returns one message per offending object; empty means the scene complies.
[[nodiscard]] std::vector<std::string> findObjectsOutsideFirstOctant(const Scene& scene);

} // namespace cg
