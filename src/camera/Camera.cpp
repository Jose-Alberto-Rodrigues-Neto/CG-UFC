#include "camera/Camera.h"

#include "util/Overloaded.h"

namespace cg {
namespace {

Ray perspectiveRay(const CameraFrame& frame, float d, WindowPoint w) {
    // Direction in the world: x i + y j - d k.
    return Ray(frame.eye(), frame.toWorld(Vec3f{w.x, w.y, -d}));
}

Ray orthographicRay(const CameraFrame& frame, float d, WindowPoint w) {
    // Every ray runs along -k, starting on the near plane z_c = -d.
    return Ray(frame.toWorld(w.x, w.y, -d), -frame.k());
}

Ray obliqueRay(const CameraFrame& frame, float d, WindowPoint w, const ObliqueProjection& oblique) {
    // The reference plane through At (depth p0) does not shift, so the scene stays centered
    // when switching projections. The ray passes through (x, y, -p0) and starts on the near
    // plane: origin = reference - D (p0 - d), because D has camera z component -1.
    const float p0 = frame.focusDistance();
    const Vec3f direction = frame.toWorld(oblique.direction());
    const Point3f reference = frame.toWorld(w.x, w.y, -p0);
    return Ray(reference - direction * (p0 - d), direction);
}

} // namespace

Camera::Camera(const CameraFrame& frame, const ViewWindow& window, Projection projection)
    : frame_(frame), window_(window), projection_(std::move(projection)) {
    window_.validate();
}

Ray Camera::rayThroughPixel(int column, int row, ImageSize size) const {
    return rayThroughWindow(window_.pixelCenter(column, row, size));
}

Ray Camera::rayThroughImagePoint(float fx, float fy, ImageSize size) const {
    return rayThroughWindow(window_.imagePoint(fx, fy, size));
}

Ray Camera::rayThroughWindow(WindowPoint w) const {
    const float d = window_.distance;
    return std::visit(
        Overloaded{
            [&](const PerspectiveProjection&) { return perspectiveRay(frame_, d, w); },
            [&](const OrthographicProjection&) { return orthographicRay(frame_, d, w); },
            [&](const ObliqueProjection& oblique) { return obliqueRay(frame_, d, w, oblique); },
        },
        projection_);
}

} // namespace cg
