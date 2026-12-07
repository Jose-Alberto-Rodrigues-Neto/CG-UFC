#include "viewer/CameraEditor.h"

#include "util/Overloaded.h"
#include "viewer/ViewerLayout.h"

namespace cg::viewer {
namespace {

std::array<float, 3> toArray(const Point3f& p) {
    return {p.x, p.y, p.z};
}
Point3f toPoint(const std::array<float, 3>& a) {
    return {a[0], a[1], a[2]};
}

} // namespace

CameraEditor CameraEditor::from(const Camera& camera) {
    const CameraFrame& frame = camera.frame();
    const ViewWindow& w = camera.window();
    CameraEditor editor{
        .eye = toArray(frame.eye()),
        .at = toArray(frame.at()),
        .up = toArray(frame.upPoint()),
        .distance = w.distance,
        .window = {w.xmin, w.xmax, w.ymin, w.ymax},
        .projection = ProjectionKind::Perspective,
        .obliqueBeta = layout::camera::kDefaultObliqueAngle,
        .obliqueAlpha = layout::camera::kDefaultObliqueAngle,
    };
    std::visit(Overloaded{
                   [&](const PerspectiveProjection&) {},
                   [&](const OrthographicProjection&) {
                       editor.projection = ProjectionKind::Orthographic;
                   },
                   [&](const ObliqueProjection& oblique) {
                       editor.projection = ProjectionKind::Oblique;
                       editor.obliqueBeta = static_cast<float>(oblique.beta().value);
                       editor.obliqueAlpha = static_cast<float>(oblique.alpha().value);
                   },
               },
               camera.projection());
    return editor;
}

Camera CameraEditor::build() const {
    const CameraFrame frame(toPoint(eye), toPoint(at), toPoint(up));
    const ViewWindow viewWindow{distance, window[0], window[1], window[2], window[3]};
    switch (projection) {
    case ProjectionKind::Orthographic:
        return Camera(frame, viewWindow, OrthographicProjection{});
    case ProjectionKind::Oblique:
        return Camera(frame, viewWindow,
                      ObliqueProjection(Degrees{obliqueBeta}, Degrees{obliqueAlpha}));
    case ProjectionKind::Perspective:
        break;
    }
    return Camera(frame, viewWindow, PerspectiveProjection{});
}

void CameraEditor::scaleWindow(float factor) {
    for (float& bound : window) {
        bound *= factor;
    }
}

} // namespace cg::viewer
