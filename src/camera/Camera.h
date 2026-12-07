#pragma once

#include "camera/CameraFrame.h"
#include "camera/Projection.h"
#include "camera/ViewWindow.h"
#include "image/Image.h"
#include "math/Ray.h"

namespace cg {

/// The course's camera: a look-at frame (Eye, At, Up), a view window at distance d and a
/// projection. It turns pixels into primary rays.
class Camera {
public:
    /// Throws std::invalid_argument for an invalid frame or window.
    Camera(const CameraFrame& frame, const ViewWindow& window,
           Projection projection = PerspectiveProjection{});

    [[nodiscard]] const CameraFrame& frame() const { return frame_; }
    [[nodiscard]] const ViewWindow& window() const { return window_; }
    [[nodiscard]] const Projection& projection() const { return projection_; }

    /// Primary ray through the center of pixel (column, row); row 0 is the top of the image.
    [[nodiscard]] Ray rayThroughPixel(int column, int row, ImageSize size) const;

    /// Primary ray through a continuous image position measured in pixels (supersampling).
    [[nodiscard]] Ray rayThroughImagePoint(float fx, float fy, ImageSize size) const;

    /// Primary ray through a point of the view window, according to the projection.
    [[nodiscard]] Ray rayThroughWindow(WindowPoint point) const;

private:
    CameraFrame frame_;
    ViewWindow window_;
    Projection projection_;
};

} // namespace cg
