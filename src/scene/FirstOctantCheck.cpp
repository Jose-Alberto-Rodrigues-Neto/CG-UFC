#include "scene/FirstOctantCheck.h"

#include <sstream>

namespace cg {

std::vector<std::string> findObjectsOutsideFirstOctant(const Scene& scene) {
    std::vector<std::string> problems;
    for (std::size_t index = 0; index < scene.objects.size(); ++index) {
        const Shape& shape = scene.objects[index].shape();
        std::ostringstream message;
        message << "object " << index << " (" << shape.kindName() << "): ";
        const auto box = shape.bounds();
        if (!box) {
            message << "unbounded, cannot fit in the first octant";
            problems.push_back(message.str());
        } else if (box->min.x <= 0.0f || box->min.y <= 0.0f || box->min.z <= 0.0f) {
            message << "minimum corner (" << box->min.x << ", " << box->min.y << ", " << box->min.z
                    << ") has a coordinate <= 0";
            problems.push_back(message.str());
        }
    }
    return problems;
}

} // namespace cg
