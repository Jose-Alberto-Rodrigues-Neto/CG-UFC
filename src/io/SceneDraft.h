#pragma once

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "camera/Camera.h"
#include "material/Material.h"
#include "scene/Scene.h"

namespace cg::io {

/// Camera parameters collected while parsing; the tokens may come in any order and the camera
/// is assembled once the whole file has been read.
struct CameraDraft {
    std::optional<Point3f> eye;
    std::optional<Point3f> at;
    std::optional<Point3f> up;
    ViewWindow window;
    Projection projection = PerspectiveProjection{};

    /// Throws std::invalid_argument when eye, at or up is missing or the camera is invalid.
    [[nodiscard]] Camera build() const;
};

/// A scene under construction, plus the parser's own bookkeeping (named materials).
struct SceneDraft {
    CameraDraft camera;
    ImageSize resolution{500, 500};
    RenderSettings settings;
    Color ambientLight = Color::gray(0.1f);
    Color background{0.03f, 0.04f, 0.08f};
    std::vector<SceneObject> objects;
    std::vector<std::unique_ptr<Light>> lights;

    /// Materials declared with the `material` directive, by name.
    std::map<std::string, Material, std::less<>> materials;

    /// The last object declared: the target of transformations, `name` and `noshadow`.
    /// Throws std::logic_error when no object exists yet.
    [[nodiscard]] SceneObject& lastObject();
    /// A named material; throws std::invalid_argument when it was not declared.
    [[nodiscard]] Material& material(std::string_view name);

    /// Validates the draft and moves it into a Scene.
    [[nodiscard]] Scene finish() &&;
};

} // namespace cg::io
