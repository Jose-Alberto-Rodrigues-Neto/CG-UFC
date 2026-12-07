#pragma once

#include "image/Image.h"
#include "viewer/platform/Glfw.h"

namespace cg::viewer {

/// Draws a CPU-rendered image into the window with glDrawPixels (no shaders, no textures: the
/// image is copied as is). The image's top-left corner goes to the window's top-left corner,
/// one image pixel per window unit, scaled to device pixels on high-DPI screens.
class ImageView {
public:
    /// Clears the whole window with `clearColor` (RGBA) and draws `image`.
    static void draw(const Image& image, const platform::Window& window, const float clearColor[4]);
};

} // namespace cg::viewer
