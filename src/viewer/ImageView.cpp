#include "viewer/ImageView.h"

namespace cg::viewer {

void ImageView::draw(const Image& image, const platform::Window& window,
                     const float clearColor[4]) {
    const platform::Extent windowSize = window.size();
    const platform::Extent pixels = window.framebufferSize();
    const float scaleX = static_cast<float>(pixels.width) / static_cast<float>(windowSize.width);
    const float scaleY = static_cast<float>(pixels.height) / static_cast<float>(windowSize.height);

    glViewport(0, 0, pixels.width, pixels.height);
    glClearColor(clearColor[0], clearColor[1], clearColor[2], clearColor[3]);
    glClear(GL_COLOR_BUFFER_BIT);

    // Window units with y growing downwards, like the image rows.
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, windowSize.width, windowSize.height, 0.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glRasterPos2i(0, 0);
    glPixelZoom(scaleX, -scaleY); // negative: rows are stored top to bottom
    glDrawPixels(image.width(), image.height(), GL_RGB, GL_UNSIGNED_BYTE, image.bytes().data());
    glPixelZoom(1.0f, 1.0f);
}

} // namespace cg::viewer
