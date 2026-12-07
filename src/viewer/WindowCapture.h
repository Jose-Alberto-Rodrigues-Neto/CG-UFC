#pragma once

#include <filesystem>

#include "viewer/platform/Glfw.h"

namespace cg::viewer {

/// Saves the back buffer of the window (image and panels, as drawn so far in this frame) as a
/// PPM file. Call it before swapping buffers.
void captureWindow(const platform::Window& window, const std::filesystem::path& path);

} // namespace cg::viewer
