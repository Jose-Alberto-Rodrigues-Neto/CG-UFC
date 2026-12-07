#include "material/Texture.h"

#include <cmath>
#include <stdexcept>

#include "image/Ppm.h"

namespace cg {
namespace {

/// Offset of a texel center from its integer coordinate.
constexpr float kTexelCenter = 0.5f;

int wrap(int value, int size) {
    const int remainder = value % size;
    return remainder < 0 ? remainder + size : remainder;
}

} // namespace

Texture::Texture(int width, int height, std::vector<Color> texels)
    : width_(width), height_(height), texels_(std::move(texels)) {
    if (width <= 0 || height <= 0 ||
        std::ssize(texels_) != static_cast<long long>(width) * height) {
        throw std::invalid_argument("texture size does not match its texel count");
    }
}

Texture Texture::fromPpm(const std::filesystem::path& path) {
    const ppm::Raster raster = ppm::read(path);
    const auto maxValue = static_cast<float>(raster.maxValue);
    std::vector<Color> texels(raster.samples.size() / 3);
    for (std::size_t i = 0; i < texels.size(); ++i) {
        texels[i] = Color(raster.samples[3 * i] / maxValue, raster.samples[3 * i + 1] / maxValue,
                          raster.samples[3 * i + 2] / maxValue);
    }
    return Texture(raster.width, raster.height, std::move(texels));
}

Color Texture::texel(int x, int y) const {
    const auto index =
        static_cast<std::size_t>(wrap(y, height_)) * static_cast<std::size_t>(width_) +
        static_cast<std::size_t>(wrap(x, width_));
    return texels_[index];
}

Color Texture::sample(TexCoord uv) const {
    const float u = uv.u - std::floor(uv.u);
    const float v = uv.v - std::floor(uv.v);
    // v grows upwards while file rows grow downwards.
    const float fx = u * static_cast<float>(width_) - kTexelCenter;
    const float fy = (1.0f - v) * static_cast<float>(height_) - kTexelCenter;
    const int x0 = static_cast<int>(std::floor(fx));
    const int y0 = static_cast<int>(std::floor(fy));
    const float ax = fx - static_cast<float>(x0);
    const float ay = fy - static_cast<float>(y0);
    const Color c00 = texel(x0, y0);
    const Color c10 = texel(x0 + 1, y0);
    const Color c01 = texel(x0, y0 + 1);
    const Color c11 = texel(x0 + 1, y0 + 1);
    return (c00 * (1 - ax) + c10 * ax) * (1 - ay) + (c01 * (1 - ax) + c11 * ax) * ay;
}

} // namespace cg
