#pragma once

/// Every size, range and color of the interactive viewer, in one place.
namespace cg::viewer::layout {

/// Width of the control panel to the right of the image, in window units.
inline constexpr int kPanelWidth = 420;
/// The window is at least this tall so the panels fit even for small images.
inline constexpr int kMinWindowHeight = 720;

/// Frames drawn before a screenshot is taken (ImGui needs a few frames to lay out).
inline constexpr int kFramesBeforeScreenshot = 4;

/// Window background behind the image and panels (RGBA).
inline constexpr float kClearColor[4] = {0.08f, 0.08f, 0.09f, 1.0f};
/// Background of the plain image window.
inline constexpr float kImageWindowClearColor[4] = {0.0f, 0.0f, 0.0f, 1.0f};

/// Marker drawn around the picked pixel.
inline constexpr float kPickMarkerRadius = 7.0f;
inline constexpr float kPickMarkerThickness = 2.0f;
inline constexpr unsigned char kPickMarkerColor[4] = {255, 60, 60, 255};
/// Offset to the center of a pixel.
inline constexpr float kPixelCenter = 0.5f;

namespace camera {
inline constexpr float kPositionDragSpeed = 1.0f;
inline constexpr float kDistanceDragSpeed = 0.5f;
inline constexpr float kMinDistance = 0.1f;
inline constexpr float kMaxDistance = 10000.0f;
inline constexpr float kWindowDragSpeed = 0.5f;
/// Window scale factors of the zoom buttons.
inline constexpr float kZoomInFactor = 0.8f;
inline constexpr float kZoomOutFactor = 1.25f;
/// Oblique angles (degrees).
inline constexpr float kMinBeta = 5.0f;
inline constexpr float kMaxBeta = 85.0f;
inline constexpr float kMinAlpha = 0.0f;
inline constexpr float kMaxAlpha = 360.0f;
inline constexpr float kDefaultObliqueAngle = 45.0f;
} // namespace camera

namespace selection {
inline constexpr float kTranslationDragSpeed = 0.5f;
inline constexpr float kMaxRotation = 180.0f;
inline constexpr float kDefaultRotation = 15.0f;
inline constexpr float kMinScale = 0.5f;
inline constexpr float kMaxScale = 2.0f;
inline constexpr float kDefaultScale = 1.1f;
inline constexpr float kShininessDragSpeed = 1.0f;
inline constexpr float kMinShininess = 1.0f;
inline constexpr float kMaxShininess = 1000.0f;
} // namespace selection

/// Antialiasing used by the checkbox when the scene does not set `samples`.
inline constexpr int kDefaultAntialiasingSamples = 3;

} // namespace cg::viewer::layout
