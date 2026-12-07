#pragma once

#include <memory>
#include <vector>

#include "camera/Camera.h"
#include "image/Color.h"
#include "image/Image.h"
#include "lighting/Light.h"
#include "scene/SceneObject.h"

namespace cg {

/// Parameters of the ray casting itself.
struct RenderSettings {
    /// Tolerance for the ray parameter and for offsetting shadow rays off the surface. Scenes
    /// with coordinates of the order of 100 need about 1e-2; smaller values cause shadow acne.
    float epsilon = 1e-4f;
    /// Antialiasing: N x N rays per pixel (1 = a single ray through the pixel center).
    int samplesPerAxis = 1;

    static constexpr int kMaxSamplesPerAxis = 8;
};

/// Everything needed to render an image.
struct Scene {
    explicit Scene(Camera camera_) : camera(std::move(camera_)) {}

    Camera camera;
    ImageSize resolution{500, 500};
    RenderSettings settings;

    Color ambientLight = Color::gray(0.1f);
    Color background{0.03f, 0.04f, 0.08f};

    std::vector<SceneObject> objects;
    std::vector<std::unique_ptr<Light>> lights;
};

} // namespace cg
