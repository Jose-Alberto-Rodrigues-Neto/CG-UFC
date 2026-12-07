#pragma once

#include "image/Image.h"
#include "math/Vec3.h"

namespace cg::examples {

/// The "painter's window" of the first assignments: the eye sits at the origin looking along -z
/// and a width x height window, centered on the z axis at z = -distance, is divided into a grid
/// of columns x rows small rectangles, one per pixel of the canvas.
///
/// The positions are computed in double precision and only then rounded to float, exactly as the
/// original programs did, so the rendered images stay byte-identical to theirs.
struct PainterWindow {
    double width;
    double height;
    double distance;
    ImageSize canvas;

    /// Center of the rectangle at (column, row); row 0 is the top of the window:
    ///   x = -W/2 + dx/2 + column dx,   y = H/2 - dy/2 - row dy,   z = -d.
    [[nodiscard]] Point3f pixelCenter(int column, int row) const {
        constexpr double kHalf = 0.5;
        const double dx = width / canvas.width;
        const double dy = height / canvas.height;
        const double y = height * kHalf - dy * kHalf - row * dy;
        const double x = -width * kHalf + dx * kHalf + column * dx;
        return {static_cast<float>(x), static_cast<float>(y), static_cast<float>(-distance)};
    }
};

} // namespace cg::examples
