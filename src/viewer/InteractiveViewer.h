#pragma once

#include <filesystem>
#include <optional>
#include <string>

#include "scene/Scene.h"

namespace cg::viewer {

/// A pixel of the rendered image (row 0 is the top).
struct PixelPosition {
    int column = 0;
    int row = 0;
};

struct ViewerOptions {
    std::string title = "Ray casting";
    /// Pick this pixel as soon as the window opens (lets tests exercise the pick).
    std::optional<PixelPosition> initialPick;
    /// Render a few frames, save the whole window (image and panels) to this PPM and quit.
    std::optional<std::filesystem::path> screenshotPath;
    /// Where the "Save image" button writes the ray-cast image.
    std::filesystem::path savePath = "TrabalhoFinal-Output/interactive.ppm";
};

/// Interactive window (requirements 5.1 and 5.2): shows the ray-cast image, picks objects with
/// the mouse and edits camera, lights, materials and transformations through Dear ImGui panels.
/// Blocks until the window is closed. Throws std::runtime_error if no window can be created.
void runInteractiveViewer(Scene& scene, const ViewerOptions& options);

} // namespace cg::viewer
