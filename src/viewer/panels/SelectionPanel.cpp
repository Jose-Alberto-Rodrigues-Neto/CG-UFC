#include "imgui.h"

#include "math/AffineTransforms.h"
#include "viewer/panels/Panels.h"

namespace cg::viewer::panels {
namespace {

namespace limits = layout::selection;

constexpr const char* kAxisNames[] = {"x", "y", "z"};
constexpr int kAxisCount = 3;

void drawPickInfo(const Selection& selection, std::size_t index, const SceneObject& object) {
    const SurfaceHit& hit = selection.intersection.hit;
    ImGui::Text("Object %zu: %s", index, object.name.empty() ? "(unnamed)" : object.name.c_str());
    ImGui::Text("Kind: %s", std::string(object.shape().kindName()).c_str());
    ImGui::Text("Pixel (%d, %d)   t = %.3f", selection.pixel.column, selection.pixel.row, hit.t);
    ImGui::Text("Point  (%.2f, %.2f, %.2f)", hit.point.x, hit.point.y, hit.point.z);
    ImGui::Text("Normal (%.3f, %.3f, %.3f)", hit.normal.x, hit.normal.y, hit.normal.z);
}

void drawMaterialEditor(ViewerSession& session, Material& material) {
    ImGui::SeparatorText("Material");
    bool changed = false;
    changed |= ImGui::ColorEdit3("ka", &material.ka.r);
    changed |= ImGui::ColorEdit3("kd", &material.kd.r);
    changed |= ImGui::ColorEdit3("ks", &material.ks.r);
    changed |= ImGui::DragFloat("shininess", &material.shininess, limits::kShininessDragSpeed,
                                limits::kMinShininess, limits::kMaxShininess);
    if (material.texture) {
        ImGui::TextDisabled("(textured: ka and kd multiply the image)");
    }
    if (changed) {
        session.markDirty();
    }
}

void drawTransformControls(ViewerSession& session, TransformControls& controls) {
    ImGui::SeparatorText("Transform");
    ImGui::DragFloat3("offset", controls.translation.data(), limits::kTranslationDragSpeed);
    if (ImGui::Button("Translate")) {
        const auto& t = controls.translation;
        session.transformSelected(transform::translation(Vec3f{t[0], t[1], t[2]}));
    }
    ImGui::Combo("axis", &controls.rotationAxis, kAxisNames, kAxisCount);
    ImGui::SliderFloat("angle", &controls.rotationDegrees, -limits::kMaxRotation,
                       limits::kMaxRotation, "%.0f deg");
    if (ImGui::Button("Rotate (pivot = object center)")) {
        session.transformSelected(transform::rotation(static_cast<Axis>(controls.rotationAxis),
                                                      Degrees{controls.rotationDegrees},
                                                      session.selectionPivot()));
    }
    ImGui::SliderFloat("factor", &controls.scaleFactor, limits::kMinScale, limits::kMaxScale);
    if (ImGui::Button("Uniform scale (center fixed)")) {
        const double f = controls.scaleFactor;
        session.transformSelected(transform::scaling(Vec3d{f, f, f}, session.selectionPivot()));
    }
}

} // namespace

void drawSelectionPanel(ViewerSession& session, TransformControls& controls) {
    if (!ImGui::CollapsingHeader("Selection (pick)", ImGuiTreeNodeFlags_DefaultOpen)) {
        return;
    }
    const auto& selection = session.selection();
    SceneObject* object = session.selectedObject();
    if (!selection || object == nullptr) {
        ImGui::TextWrapped("Click an object in the image.");
        return;
    }
    drawPickInfo(*selection, selection->intersection.objectIndex, *object);
    drawMaterialEditor(session, object->material);
    drawTransformControls(session, controls);
}

} // namespace cg::viewer::panels
