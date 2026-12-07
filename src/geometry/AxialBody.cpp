#include "geometry/AxialBody.h"

#include <stdexcept>
#include <string>

#include "geometry/detail/QuadricSupport.h"

namespace cg {

AxialBody::AxialBody(const Point3f& base_, const Vec3f& axis_, float radius_, float height_,
                     bool capped_, std::string_view kind)
    : base(base_), radius(radius_), height(height_), capped(capped_) {
    const auto unit = axis_.tryNormalized();
    if (!unit) {
        throw std::invalid_argument(std::string(kind) + ": axis is zero");
    }
    if (!(radius > 0.0f) || !(height > 0.0f)) {
        throw std::invalid_argument(std::string(kind) + ": radius and height must be positive");
    }
    axis = *unit;
}

void AxialBody::transform(const Matrix4& m, std::string_view kind) {
    const double scale = detail::requireSimilarity(m, kind);
    base = m.transform(base);
    axis = m.transform(axis).normalized();
    radius = static_cast<float>(radius * scale);
    height = static_cast<float>(height * scale);
}

} // namespace cg
