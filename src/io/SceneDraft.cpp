#include "io/SceneDraft.h"

#include <stdexcept>

namespace cg::io {

Camera CameraDraft::build() const {
    if (!eye || !at || !up) {
        throw std::invalid_argument("incomplete camera: the scene needs eye, at and up");
    }
    return Camera(CameraFrame(*eye, *at, *up), window, projection);
}

SceneObject& SceneDraft::lastObject() {
    if (objects.empty()) {
        throw std::logic_error("no object declared yet");
    }
    return objects.back();
}

Material& SceneDraft::material(std::string_view name) {
    const auto found = materials.find(name);
    if (found == materials.end()) {
        throw std::invalid_argument("material not declared: " + std::string(name));
    }
    return found->second;
}

Scene SceneDraft::finish() && {
    if (resolution.width <= 0 || resolution.height <= 0) {
        throw std::invalid_argument("resolution must be positive");
    }
    Scene scene(camera.build());
    scene.resolution = resolution;
    scene.settings = settings;
    scene.ambientLight = ambientLight;
    scene.background = background;
    scene.objects = std::move(objects);
    scene.lights = std::move(lights);
    return scene;
}

} // namespace cg::io
