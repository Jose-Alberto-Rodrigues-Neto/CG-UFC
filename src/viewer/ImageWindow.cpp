#include "viewer/ImageWindow.h"

#include "viewer/ImageView.h"
#include "viewer/ViewerLayout.h"
#include "viewer/platform/Glfw.h"

namespace cg::viewer {

void showImage(const Image& image, const std::string& title) {
    const platform::GlfwLibrary glfw;
    platform::Window window({image.width(), image.height()}, title, /*visible=*/true);
    while (!window.shouldClose()) {
        ImageView::draw(image, window, layout::kImageWindowClearColor);
        window.swapBuffers();
        window.pollEvents();
    }
}

} // namespace cg::viewer
