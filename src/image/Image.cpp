#include "image/Image.h"

#include <stdexcept>

#include "image/Ppm.h"

namespace cg {
namespace {
constexpr float kMaxChannelValue = 255.0f;
}

Image::Image(ImageSize size)
    : size_(size),
      bytes_(static_cast<std::size_t>(size.width) * static_cast<std::size_t>(size.height) *
                 kChannels,
             0) {
    if (size.width <= 0 || size.height <= 0) {
        throw std::invalid_argument("image size must be positive");
    }
}

void Image::setPixel(int column, int row, const Color& color) {
    if (!size_.contains(column, row)) {
        return;
    }
    const Color c = color.clamped();
    const auto index = (static_cast<std::size_t>(row) * static_cast<std::size_t>(size_.width) +
                        static_cast<std::size_t>(column)) *
                       kChannels;
    bytes_[index + 0] = static_cast<std::uint8_t>(kMaxChannelValue * c.r);
    bytes_[index + 1] = static_cast<std::uint8_t>(kMaxChannelValue * c.g);
    bytes_[index + 2] = static_cast<std::uint8_t>(kMaxChannelValue * c.b);
}

void Image::savePpm(const std::filesystem::path& path) const {
    ppm::write(path, size_.width, size_.height, bytes_);
}

} // namespace cg
