#pragma once

#include <filesystem>
#include <optional>
#include <string>

#include "image/Image.h"
#include "render/Renderer.h"
#include "scene/Scene.h"
#include "viewer/InteractiveViewer.h"

namespace cg::viewer {

/// The object chosen with the mouse.
struct Selection {
    PixelPosition pixel;
    Intersection intersection;
};

/// State and behaviour of the interactive viewer, independent of any UI toolkit: the panels
/// read and change it, the window loop asks it to render.
class ViewerSession {
public:
    explicit ViewerSession(Scene& scene);

    [[nodiscard]] Scene& scene() { return scene_; }
    [[nodiscard]] const Scene& scene() const { return scene_; }
    [[nodiscard]] const Image& image() const { return image_; }

    /// Something visible changed: the image will be ray cast again before the next frame.
    void markDirty() { dirty_ = true; }
    /// Ray casts the image if needed and refreshes the selection (objects may have moved).
    void renderIfDirty();
    [[nodiscard]] double lastRenderSeconds() const { return lastRenderSeconds_; }

    /// Off: one ray per pixel (fast while interacting). On: N x N rays per pixel.
    [[nodiscard]] bool antialiasing() const { return antialiasing_; }
    void setAntialiasing(bool enabled);
    [[nodiscard]] int antialiasingSamples() const { return antialiasingSamples_; }

    /// Picks the object seen through `pixel`; clears the selection on background.
    const std::optional<Selection>& pick(PixelPosition pixel);
    [[nodiscard]] const std::optional<Selection>& selection() const { return selection_; }
    [[nodiscard]] SceneObject* selectedObject();

    /// Applies an affine map to the selected object; a rejected map leaves a status message.
    void transformSelected(const Matrix4& m);
    /// Center of the selected object's bounding box (or the picked point if it is unbounded):
    /// the natural pivot for rotating and scaling it.
    [[nodiscard]] Point3f selectionPivot() const;

    void setCamera(const Camera& camera);
    void saveImage(const std::filesystem::path& path);

    /// Last error or confirmation shown to the user (empty when there is nothing to say).
    [[nodiscard]] const std::string& status() const { return status_; }
    void setStatus(std::string message) { status_ = std::move(message); }

private:
    Scene& scene_;
    Image image_;
    RenderSettings settings_;
    int antialiasingSamples_;
    bool antialiasing_ = false;
    bool dirty_ = true;
    double lastRenderSeconds_ = 0.0;
    std::optional<PixelPosition> pickedPixel_;
    std::optional<Selection> selection_;
    std::string status_;
};

} // namespace cg::viewer
