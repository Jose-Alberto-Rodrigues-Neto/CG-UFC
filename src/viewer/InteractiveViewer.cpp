#include "viewer/InteractiveViewer.h"

#include <stdexcept>

// Temporary placeholder while the viewer is being rebuilt on the new modules.
namespace cg::viewer {
void runInteractiveViewer(Scene& /*scene*/, const ViewerOptions& /*options*/) {
    throw std::runtime_error("interactive viewer not available yet (use --no-window)");
}
} // namespace cg::viewer
