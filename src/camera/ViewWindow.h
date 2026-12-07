#pragma once

#include "image/Image.h"

namespace cg {

/// A point of the view window in camera coordinates (the window lies on the plane z = -d).
struct WindowPoint {
    float x = 0.0f;
    float y = 0.0f;
};

/// The view window: the rectangle [xmin, xmax] x [ymin, ymax] on the plane z_c = -d.
/// In parallel projections `d` is the near clipping plane (what lies closer is not seen).
struct ViewWindow {
    float distance = 1.0f; // d
    float xmin = -1.0f;
    float xmax = 1.0f;
    float ymin = -1.0f;
    float ymax = 1.0f;

    /// Throws std::invalid_argument when d <= 0 or the rectangle is empty.
    void validate() const;

    /// Scales the rectangle around the window center; factor < 1 zooms in.
    [[nodiscard]] ViewWindow scaled(float factor) const;

    /// Center of pixel (column, row) of an image of the given size; row 0 is the top.
    [[nodiscard]] WindowPoint pixelCenter(int column, int row, ImageSize size) const;

    /// Window point of the continuous image position (fx, fy), measured in pixels from the
    /// top-left corner (used for supersampling).
    [[nodiscard]] WindowPoint imagePoint(float fx, float fy, ImageSize size) const;
};

} // namespace cg
