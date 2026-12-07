#include "viewer/platform/Glfw.h"

#include <stdexcept>

namespace cg::viewer::platform {

GlfwLibrary::GlfwLibrary() {
    if (glfwInit() == GLFW_FALSE) {
        throw std::runtime_error("could not initialize GLFW");
    }
}

GlfwLibrary::~GlfwLibrary() {
    glfwTerminate();
}

Window::Window(Extent size, const std::string& title, bool visible) : size_(size) {
    // No core profile is requested: glDrawPixels needs the legacy (compatibility) context.
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
    glfwWindowHint(GLFW_VISIBLE, visible ? GLFW_TRUE : GLFW_FALSE);
    window_.reset(glfwCreateWindow(size.width, size.height, title.c_str(), nullptr, nullptr));
    if (!window_) {
        throw std::runtime_error("could not create the GLFW window");
    }
    glfwMakeContextCurrent(window_.get());
    glfwSwapInterval(1);
}

Extent Window::framebufferSize() const {
    Extent extent;
    glfwGetFramebufferSize(window_.get(), &extent.width, &extent.height);
    return extent;
}

bool Window::shouldClose() const {
    return glfwWindowShouldClose(window_.get()) == GLFW_TRUE;
}

void Window::requestClose() {
    glfwSetWindowShouldClose(window_.get(), GLFW_TRUE);
}

void Window::pollEvents() {
    glfwPollEvents();
    if (glfwGetKey(window_.get(), GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        requestClose();
    }
}

void Window::swapBuffers() {
    glfwSwapBuffers(window_.get());
}

} // namespace cg::viewer::platform
