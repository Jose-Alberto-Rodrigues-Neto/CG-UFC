#pragma once

#include "viewer/platform/Glfw.h"

namespace cg::viewer::platform {

/// Owns the Dear ImGui context and its GLFW + OpenGL 2 backends for one window.
class ImGuiLayer {
public:
    explicit ImGuiLayer(const Window& window);
    ~ImGuiLayer();

    ImGuiLayer(const ImGuiLayer&) = delete;
    ImGuiLayer& operator=(const ImGuiLayer&) = delete;

    /// Starts a UI frame; ImGui calls are valid until render().
    void beginFrame();
    /// Finalizes the frame's draw data (call before drawing anything else with OpenGL).
    void endFrame();
    /// Draws the frame's UI on top of what is already in the framebuffer.
    void draw();
};

} // namespace cg::viewer::platform
