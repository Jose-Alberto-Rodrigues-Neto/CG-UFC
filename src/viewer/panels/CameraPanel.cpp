#include "imgui.h"

#include "viewer/panels/Panels.h"

namespace cg::viewer::panels {
namespace {

namespace limits = layout::camera;

constexpr const char* kProjectionNames[] = {"Perspective", "Orthographic", "Oblique"};
constexpr int kProjectionCount = 3;

/// Oblique angles; returns whether anything changed.
bool drawObliqueControls(CameraEditor& editor) {
    bool changed = false;
    changed |= ImGui::SliderFloat("beta", &editor.obliqueBeta, limits::kMinBeta, limits::kMaxBeta,
                                  "%.1f deg");
    changed |= ImGui::SliderFloat("alpha", &editor.obliqueAlpha, limits::kMinAlpha,
                                  limits::kMaxAlpha, "%.0f deg");
    if (ImGui::Button("Cavalier")) {
        editor.obliqueBeta = static_cast<float>(ObliqueProjection::cavalierBeta().value);
        changed = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("Cabinet")) {
        editor.obliqueBeta = static_cast<float>(ObliqueProjection::cabinetBeta().value);
        changed = true;
    }
    return changed;
}

} // namespace

void drawCameraPanel(ViewerSession& session, CameraEditor& editor) {
    if (!ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen)) {
        return;
    }
    bool changed = false;
    changed |= ImGui::DragFloat3("Eye", editor.eye.data(), limits::kPositionDragSpeed);
    changed |= ImGui::DragFloat3("At", editor.at.data(), limits::kPositionDragSpeed);
    changed |= ImGui::DragFloat3("Up (point)", editor.up.data(), limits::kPositionDragSpeed);
    changed |= ImGui::DragFloat("d (distance)", &editor.distance, limits::kDistanceDragSpeed,
                                limits::kMinDistance, limits::kMaxDistance);
    changed |= ImGui::DragFloat4("window", editor.window.data(), limits::kWindowDragSpeed);
    if (ImGui::Button("Zoom in")) {
        editor.scaleWindow(limits::kZoomInFactor);
        changed = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("Zoom out")) {
        editor.scaleWindow(limits::kZoomOutFactor);
        changed = true;
    }

    int projection = static_cast<int>(editor.projection);
    if (ImGui::Combo("Projection", &projection, kProjectionNames, kProjectionCount)) {
        editor.projection = static_cast<ProjectionKind>(projection);
        changed = true;
    }
    if (editor.projection == ProjectionKind::Oblique) {
        changed |= drawObliqueControls(editor);
    }

    if (changed) {
        try {
            session.setCamera(editor.build());
        } catch (const std::exception& error) {
            session.setStatus(std::string("Invalid camera (kept the previous one): ") +
                              error.what());
        }
    }
}

} // namespace cg::viewer::panels
