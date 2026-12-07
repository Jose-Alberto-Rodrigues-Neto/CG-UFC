#include "viewer/ViewerSession.h"

#include <chrono>

#include "viewer/ViewerLayout.h"

namespace cg::viewer {

ViewerSession::ViewerSession(Scene& scene)
    : scene_(scene),
      image_(scene.resolution),
      settings_(scene.settings),
      antialiasingSamples_(scene.settings.samplesPerAxis > 1
                               ? scene.settings.samplesPerAxis
                               : layout::kDefaultAntialiasingSamples) {
    settings_.samplesPerAxis = 1;
}

void ViewerSession::setAntialiasing(bool enabled) {
    antialiasing_ = enabled;
    settings_.samplesPerAxis = enabled ? antialiasingSamples_ : 1;
    markDirty();
}

void ViewerSession::renderIfDirty() {
    if (!dirty_) {
        return;
    }
    const auto start = std::chrono::steady_clock::now();
    renderImage(scene_, settings_, image_);
    lastRenderSeconds_ =
        std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    if (pickedPixel_) {
        pick(*pickedPixel_);
    }
    dirty_ = false;
}

const std::optional<Selection>& ViewerSession::pick(PixelPosition pixel) {
    pickedPixel_ = pixel;
    const auto hit = pickObject(scene_, settings_, pixel.column, pixel.row, image_.size());
    selection_ = hit ? std::optional<Selection>(Selection{pixel, *hit}) : std::nullopt;
    return selection_;
}

SceneObject* ViewerSession::selectedObject() {
    return selection_ ? &scene_.objects[selection_->intersection.objectIndex] : nullptr;
}

void ViewerSession::transformSelected(const Matrix4& m) {
    SceneObject* object = selectedObject();
    if (object == nullptr) {
        return;
    }
    try {
        object->transform(m);
        status_.clear();
        markDirty();
    } catch (const std::exception& error) {
        status_ = error.what();
    }
}

Point3f ViewerSession::selectionPivot() const {
    const SceneObject& object = scene_.objects[selection_->intersection.objectIndex];
    const auto box = object.shape().bounds();
    return box ? box->center() : selection_->intersection.hit.point;
}

void ViewerSession::setCamera(const Camera& camera) {
    scene_.camera = camera;
    status_.clear();
    markDirty();
}

void ViewerSession::saveImage(const std::filesystem::path& path) {
    try {
        if (path.has_parent_path()) {
            std::filesystem::create_directories(path.parent_path());
        }
        image_.savePpm(path);
        status_ = "Saved to " + path.string();
    } catch (const std::exception& error) {
        status_ = error.what();
    }
}

} // namespace cg::viewer
