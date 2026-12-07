#pragma once

#include <string>

#include "image/Image.h"

namespace cg::viewer {

/// Shows an image in a plain window until it is closed (Esc or the close button). Used by the
/// course's earlier assignments in examples/. Throws std::runtime_error if no window can be
/// created.
void showImage(const Image& image, const std::string& title);

} // namespace cg::viewer
