#include "imgui.h"

#include "viewer/panels/Panels.h"

namespace cg::viewer::panels {

void drawRenderPanel(ViewerSession& session, const std::filesystem::path& savePath) {
    const ImageSize size = session.image().size();
    ImGui::Text("Ray casting %d x %d: %.2f s", size.width, size.height,
                session.lastRenderSeconds());

    bool antialiasing = session.antialiasing();
    const int n = session.antialiasingSamples();
    const std::string label =
        "Antialiasing (" + std::to_string(n) + "x" + std::to_string(n) + " rays/pixel, slow)";
    if (ImGui::Checkbox(label.c_str(), &antialiasing)) {
        session.setAntialiasing(antialiasing);
    }

    if (ImGui::Button("Save image (PPM)")) {
        session.saveImage(savePath);
    }
    if (!session.status().empty()) {
        ImGui::TextWrapped("%s", session.status().c_str());
    }
}

} // namespace cg::viewer::panels
