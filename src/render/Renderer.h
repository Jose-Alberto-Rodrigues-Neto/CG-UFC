#pragma once

#include <optional>

#include "image/Image.h"
#include "render/RayCaster.h"
#include "scene/Scene.h"

namespace cg {

/// Ray casts the whole image: one primary ray per pixel center, or an N x N grid of rays per
/// pixel averaged together when `settings.samplesPerAxis` > 1. Rows are rendered in parallel
/// when OpenMP is available. Pixels that hit nothing get the background color.
void renderImage(const Scene& scene, const RenderSettings& settings, Image& image);

/// The pick (requirement 5.1): the object seen through the center of pixel (column, row) of an
/// image of the given size, or nullopt for background or out-of-range pixels.
[[nodiscard]] std::optional<Intersection>
pickObject(const Scene& scene, const RenderSettings& settings, int column, int row, ImageSize size);

} // namespace cg
