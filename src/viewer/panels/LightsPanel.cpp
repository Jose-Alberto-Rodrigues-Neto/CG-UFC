#include <string>

#include "imgui.h"

#include "viewer/panels/Panels.h"

namespace cg::viewer::panels {

void drawLightsPanel(ViewerSession& session) {
    if (!ImGui::CollapsingHeader("Lights", ImGuiTreeNodeFlags_DefaultOpen)) {
        return;
    }
    Scene& scene = session.scene();
    if (ImGui::ColorEdit3("Ambient", &scene.ambientLight.r)) {
        session.markDirty();
    }
    for (std::size_t index = 0; index < scene.lights.size(); ++index) {
        Light& light = *scene.lights[index];
        const std::string label =
            "Light " + std::to_string(index) + " (" + std::string(light.kindName()) + ")";
        if (ImGui::Checkbox(label.c_str(), &light.enabled)) {
            session.markDirty();
        }
    }
}

} // namespace cg::viewer::panels
