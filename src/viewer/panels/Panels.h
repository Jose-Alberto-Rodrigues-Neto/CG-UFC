#pragma once

#include <array>
#include <filesystem>

#include "viewer/CameraEditor.h"
#include "viewer/ViewerLayout.h"
#include "viewer/ViewerSession.h"

/// The Dear ImGui panels of the control window. Each one only draws widgets and forwards the
/// user's changes to the ViewerSession.
namespace cg::viewer::panels {

/// Values typed in the selection panel before a transform button is pressed.
struct TransformControls {
    std::array<float, 3> translation{};
    int rotationAxis = 1; // index into x, y, z
    float rotationDegrees = layout::selection::kDefaultRotation;
    float scaleFactor = layout::selection::kDefaultScale;
};

/// Render time, antialiasing switch, save button and status message.
void drawRenderPanel(ViewerSession& session, const std::filesystem::path& savePath);
/// Eye, At, Up, d, window, zoom and projection.
void drawCameraPanel(ViewerSession& session, CameraEditor& editor);
/// Ambient light and one switch per light source.
void drawLightsPanel(ViewerSession& session);
/// Pick result, material editing and transformations of the selected object.
void drawSelectionPanel(ViewerSession& session, TransformControls& controls);

} // namespace cg::viewer::panels
