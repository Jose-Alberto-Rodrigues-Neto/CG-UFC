#pragma once

#include <cstdint>
#include <filesystem>
#include <span>
#include <vector>

#include "image/Color.h"

namespace cg {

/// Width and height of an image in pixels.
struct ImageSize {
    int width = 0;
    int height = 0;

    [[nodiscard]] constexpr bool contains(int column, int row) const {
        return column >= 0 && column < width && row >= 0 && row < height;
    }
    constexpr bool operator==(const ImageSize&) const = default;
};

/// 8-bit RGB image, rows stored top to bottom (row 0 is the top of the picture).
class Image {
public:
    static constexpr int kChannels = 3;

    explicit Image(ImageSize size);

    [[nodiscard]] ImageSize size() const { return size_; }
    [[nodiscard]] int width() const { return size_.width; }
    [[nodiscard]] int height() const { return size_.height; }

    /// Stores `color` clamped to [0, 1] and quantized to 8 bits; out-of-range pixels are ignored.
    void setPixel(int column, int row, const Color& color);

    [[nodiscard]] std::span<const std::uint8_t> bytes() const { return bytes_; }

    /// Writes the image as a binary PPM (P6). Throws std::runtime_error on I/O failure.
    void savePpm(const std::filesystem::path& path) const;

private:
    ImageSize size_;
    std::vector<std::uint8_t> bytes_;
};

} // namespace cg
