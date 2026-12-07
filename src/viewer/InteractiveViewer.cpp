#include "viewer/InteractiveViewer.h"

#include <algorithm>
#include <cstdio>
#include <string>

#include "imgui.h"

#include "viewer/CameraEditor.h"
#include "viewer/ImageView.h"
#include "viewer/ViewerLayout.h"
#include "viewer/ViewerSession.h"
#include "viewer/WindowCapture.h"
#include "viewer/panels/Panels.h"
#include "viewer/platform/Glfw.h"
#include "viewer/platform/ImGuiLayer.h"

namespace cg::viewer {
namespace {

/// Prints the pick result on the console (useful in the live demo and in tests).
void reportPick(const ViewerSession& session, PixelPosition pixel) {
    const auto& selection = session.selection();
    if (!selection) {
        std::printf("pick (%d, %d): no object\n", pixel.column, pixel.row);
    } else {
        const SurfaceHit& hit = selection->intersection.hit;
        const std::size_t index = selection->intersection.objectIndex;
        const SceneObject& object = session.scene().objects[index];
        std::printf("pick (%d, %d): object %zu '%s' (%s), t = %.3f, point (%.2f, %.2f, %.2f)\n",
                    pixel.column, pixel.row, index, object.name.c_str(),
                    std::string(object.shape().kindName()).c_str(), hit.t, hit.point.x, hit.point.y,
                    hit.point.z);
    }
    std::fflush(stdout);
}

void pickAndReport(ViewerSession& session, PixelPosition pixel) {
    session.pick(pixel);
    reportPick(session, pixel);
}

/// A left click on the image (not on a panel) picks the pixel under the mouse.
void handleImageClick(ViewerSession& session) {
    const ImGuiIO& io = ImGui::GetIO();
    if (!ImGui::IsMouseClicked(ImGuiMouseButton_Left) || io.WantCaptureMouse) {
        return;
    }
    const PixelPosition pixel{static_cast<int>(io.MousePos.x), static_cast<int>(io.MousePos.y)};
    if (session.image().size().contains(pixel.column, pixel.row)) {
        pickAndReport(session, pixel);
    }
}

void drawPickMarker(const ViewerSession& session) {
    const auto& selection = session.selection();
    if (!selection) {
        return;
    }
    const auto& color = layout::kPickMarkerColor;
    const ImVec2 center(static_cast<float>(selection->pixel.column) + layout::kPixelCenter,
                        static_cast<float>(selection->pixel.row) + layout::kPixelCenter);
    ImGui::GetForegroundDrawList()->AddCircle(center, layout::kPickMarkerRadius,
                                              IM_COL32(color[0], color[1], color[2], color[3]), 0,
                                              layout::kPickMarkerThickness);
}

/// UI state that lives across frames.
struct Controls {
    CameraEditor camera;
    panels::TransformControls transform;
};

void drawControlWindow(ViewerSession& session, Controls& controls, const ViewerOptions& options,
                       platform::Extent windowSize) {
    const auto imageWidth = static_cast<float>(session.image().width());
    ImGui::SetNextWindowPos(ImVec2(imageWidth, 0));
    ImGui::SetNextWindowSize(
        ImVec2(static_cast<float>(layout::kPanelWidth), static_cast<float>(windowSize.height)));
    constexpr ImGuiWindowFlags kFixedWindow =
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse;
    ImGui::Begin("Controls", nullptr, kFixedWindow);
    panels::drawRenderPanel(session, options.savePath);
    panels::drawCameraPanel(session, controls.camera);
    panels::drawLightsPanel(session);
    panels::drawSelectionPanel(session, controls.transform);
    ImGui::End();
}

} // namespace

void runInteractiveViewer(Scene& scene, const ViewerOptions& options) {
    const platform::GlfwLibrary glfw;
    const platform::Extent windowSize{scene.resolution.width + layout::kPanelWidth,
                                      std::max(scene.resolution.height, layout::kMinWindowHeight)};
    platform::Window window(windowSize, options.title, !options.screenshotPath.has_value());
    platform::ImGuiLayer ui(window);

    ViewerSession session(scene);
    Controls controls{CameraEditor::from(scene.camera), {}};

    for (int frame = 0; !window.shouldClose(); ++frame) {
        window.pollEvents();
        session.renderIfDirty();
        if (frame == 0 && options.initialPick) {
            pickAndReport(session, *options.initialPick);
        }

        ui.beginFrame();
        handleImageClick(session);
        drawControlWindow(session, controls, options, windowSize);
        drawPickMarker(session);
        ui.endFrame();

        ImageView::draw(session.image(), window, layout::kClearColor);
        ui.draw();

        if (options.screenshotPath && frame + 1 >= layout::kFramesBeforeScreenshot) {
            // Before the swap, so the back buffer still holds this frame.
            captureWindow(window, *options.screenshotPath);
            window.requestClose();
        }
        window.swapBuffers();
    }
}

} // namespace cg::viewer
