#include "camera/ViewWindow.h"

#include <stdexcept>

namespace cg {
namespace {
constexpr float kHalf = 0.5f;
}

void ViewWindow::validate() const {
    if (!(distance > 0.0f)) {
        throw std::invalid_argument("camera: d must be positive");
    }
    if (!(xmax > xmin) || !(ymax > ymin)) {
        throw std::invalid_argument("camera: empty window (xmax <= xmin or ymax <= ymin)");
    }
}

ViewWindow ViewWindow::scaled(float factor) const {
    return {distance, xmin * factor, xmax * factor, ymin * factor, ymax * factor};
}

WindowPoint ViewWindow::pixelCenter(int column, int row, ImageSize size) const {
    // x = xmin + dx/2 + column dx,  y = ymax - dy/2 - row dy
    const float dx = (xmax - xmin) / static_cast<float>(size.width);
    const float dy = (ymax - ymin) / static_cast<float>(size.height);
    return {xmin + dx * kHalf + static_cast<float>(column) * dx,
            ymax - dy * kHalf - static_cast<float>(row) * dy};
}

WindowPoint ViewWindow::imagePoint(float fx, float fy, ImageSize size) const {
    const float dx = (xmax - xmin) / static_cast<float>(size.width);
    const float dy = (ymax - ymin) / static_cast<float>(size.height);
    return {xmin + fx * dx, ymax - fy * dy};
}

} // namespace cg
