#include "render/Renderer.h"

#include "render/PhongShader.h"

namespace cg {
namespace {

/// Rows handed to an OpenMP thread at a time; small enough to balance rows of uneven cost.
constexpr int kRowsPerTask = 4;
/// Sub-pixel samples sit at the centers of an N x N grid inside the pixel.
constexpr float kSampleCenter = 0.5f;

Color traceRay(const RayCaster& caster, const Ray& ray) {
    const auto intersection = caster.closestHit(ray);
    return intersection ? shadePhong(caster, ray, *intersection) : caster.scene().background;
}

Color samplePixel(const RayCaster& caster, const Camera& camera, int column, int row,
                  ImageSize size, int samplesPerAxis) {
    if (samplesPerAxis <= 1) {
        return traceRay(caster, camera.rayThroughPixel(column, row, size));
    }
    const auto n = static_cast<float>(samplesPerAxis);
    Color sum;
    for (int a = 0; a < samplesPerAxis; ++a) {
        for (int b = 0; b < samplesPerAxis; ++b) {
            const float fx =
                static_cast<float>(column) + (static_cast<float>(b) + kSampleCenter) / n;
            const float fy = static_cast<float>(row) + (static_cast<float>(a) + kSampleCenter) / n;
            sum += traceRay(caster, camera.rayThroughImagePoint(fx, fy, size));
        }
    }
    return sum * (1.0f / static_cast<float>(samplesPerAxis * samplesPerAxis));
}

} // namespace

void renderImage(const Scene& scene, const RenderSettings& settings, Image& image) {
    const RayCaster caster(scene, settings.epsilon);
    const ImageSize size = image.size();
    // Each row is independent: the scene is only read and each pixel is written once.
#pragma omp parallel for schedule(dynamic, kRowsPerTask)
    for (int row = 0; row < size.height; ++row) {
        for (int column = 0; column < size.width; ++column) {
            image.setPixel(
                column, row,
                samplePixel(caster, scene.camera, column, row, size, settings.samplesPerAxis));
        }
    }
}

std::optional<Intersection> pickObject(const Scene& scene, const RenderSettings& settings,
                                       int column, int row, ImageSize size) {
    if (!size.contains(column, row)) {
        return std::nullopt;
    }
    const RayCaster caster(scene, settings.epsilon);
    return caster.closestHit(scene.camera.rayThroughPixel(column, row, size));
}

} // namespace cg
