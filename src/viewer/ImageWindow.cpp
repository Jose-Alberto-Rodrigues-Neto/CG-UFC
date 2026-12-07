#include "viewer/ImageWindow.h"

#include <stdexcept>

// Temporary placeholder while the viewer is being rebuilt on the new modules.
namespace cg::viewer {
void showImage(const Image& /*image*/, const std::string& /*title*/) {
    throw std::runtime_error("image window not available yet");
}
} // namespace cg::viewer
