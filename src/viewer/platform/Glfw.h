#pragma once

// Single include point for GLFW and the legacy OpenGL API it exposes (glDrawPixels and friends).
#define GL_SILENCE_DEPRECATION
#include <GLFW/glfw3.h>
#include <memory>
#include <string>

namespace cg::viewer::platform {

/// Keeps the GLFW library initialized for its lifetime (glfwInit / glfwTerminate).
class GlfwLibrary {
public:
    /// Throws std::runtime_error when GLFW cannot be initialized.
    GlfwLibrary();
    ~GlfwLibrary();

    GlfwLibrary(const GlfwLibrary&) = delete;
    GlfwLibrary& operator=(const GlfwLibrary&) = delete;
};

/// Size in pixels.
struct Extent {
    int width = 0;
    int height = 0;
};

/// A non-resizable window with a current legacy OpenGL context and vsync.
class Window {
public:
    /// Throws std::runtime_error when the window cannot be created.
    Window(Extent size, const std::string& title, bool visible);

    [[nodiscard]] GLFWwindow* handle() const { return window_.get(); }
    /// Size in window units (what the mouse coordinates use).
    [[nodiscard]] Extent size() const { return size_; }
    /// Size of the drawable area in device pixels (differs from size() on high-DPI screens).
    [[nodiscard]] Extent framebufferSize() const;

    [[nodiscard]] bool shouldClose() const;
    void requestClose();
    /// Processes events; Esc requests closing the window.
    void pollEvents();
    void swapBuffers();

private:
    struct Destroyer {
        void operator()(GLFWwindow* window) const { glfwDestroyWindow(window); }
    };
    std::unique_ptr<GLFWwindow, Destroyer> window_;
    Extent size_;
};

} // namespace cg::viewer::platform
