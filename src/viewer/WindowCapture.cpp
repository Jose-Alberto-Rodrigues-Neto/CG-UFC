#include "viewer/WindowCapture.h"

#include <algorithm>
#include <cstdint>
#include <vector>

#include "image/Ppm.h"

namespace cg::viewer {
namespace {
constexpr int kChannels = 3;
}

void captureWindow(const platform::Window& window, const std::filesystem::path& path) {
    const platform::Extent size = window.framebufferSize();
    const auto rowBytes = static_cast<std::size_t>(size.width) * kChannels;
    std::vector<std::uint8_t> bottomUp(rowBytes * static_cast<std::size_t>(size.height));
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, size.width, size.height, GL_RGB, GL_UNSIGNED_BYTE, bottomUp.data());

    // OpenGL reads from the bottom row up; PPM stores the top row first.
    std::vector<std::uint8_t> topDown(bottomUp.size());
    for (int row = 0; row < size.height; ++row) {
        const auto sourceRow = static_cast<std::size_t>(row);
        const auto targetRow = static_cast<std::size_t>(size.height - 1 - row);
        std::copy_n(bottomUp.data() + sourceRow * rowBytes, rowBytes,
                    topDown.data() + targetRow * rowBytes);
    }
    ppm::write(path, size.width, size.height, topDown);
}

} // namespace cg::viewer
