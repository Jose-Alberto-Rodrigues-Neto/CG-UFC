#pragma once

#include <filesystem>
#include <vector>

#include "image/Color.h"

namespace cg {

/// Texture coordinates. Any real value is accepted: the texture repeats, so only the fractional
/// part matters. v = 0 is the bottom row of the image.
struct TexCoord {
    float u = 0.0f;
    float v = 0.0f;
};

/// RGB texture image with wrap-around addressing and bilinear filtering.
class Texture {
public:
    /// `texels` holds `width * height` colors, row 0 being the top row of the image.
    Texture(int width, int height, std::vector<Color> texels);

    /// Loads a PPM file (P6 or P3); channels are normalized by the file's maxval.
    [[nodiscard]] static Texture fromPpm(const std::filesystem::path& path);

    [[nodiscard]] int width() const { return width_; }
    [[nodiscard]] int height() const { return height_; }

    /// Texel at integer coordinates, wrapping around in both directions.
    [[nodiscard]] Color texel(int x, int y) const;

    /// Bilinear sample; texel centers sit at `(i + 0.5) / width`.
    [[nodiscard]] Color sample(TexCoord uv) const;

private:
    int width_;
    int height_;
    std::vector<Color> texels_;
};

} // namespace cg
