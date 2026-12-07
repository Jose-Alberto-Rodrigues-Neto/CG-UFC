#pragma once

#include <array>
#include <string>

#include "camera/Camera.h"

namespace cg::viewer {

enum class ProjectionKind { Perspective = 0, Orthographic = 1, Oblique = 2 };

/// Editable copy of the camera parameters, laid out as the plain floats UI widgets edit.
/// The fields may be temporarily invalid while the user types; build() validates them.
struct CameraEditor {
    std::array<float, 3> eye{};
    std::array<float, 3> at{};
    std::array<float, 3> up{};
    float distance = 1.0f;
    std::array<float, 4> window{}; // xmin, xmax, ymin, ymax
    ProjectionKind projection = ProjectionKind::Perspective;
    float obliqueBeta;
    float obliqueAlpha;

    /// Fields that reproduce `camera`.
    [[nodiscard]] static CameraEditor from(const Camera& camera);

    /// The camera described by the fields. Throws std::invalid_argument when they are invalid.
    [[nodiscard]] Camera build() const;

    void scaleWindow(float factor);
};

} // namespace cg::viewer
