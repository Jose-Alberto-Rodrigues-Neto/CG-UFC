# cg_viewer: the interactive window (GLFW + legacy OpenGL + Dear ImGui) and the plain image
# window used by the examples.
add_library(cg_viewer STATIC
    platform/Glfw.cpp
    platform/ImGuiLayer.cpp
    CameraEditor.cpp
    ImageView.cpp
    ImageWindow.cpp
    InteractiveViewer.cpp
    ViewerSession.cpp
    WindowCapture.cpp
    panels/CameraPanel.cpp
    panels/LightsPanel.cpp
    panels/RenderPanel.cpp
    panels/SelectionPanel.cpp
)
target_link_libraries(cg_viewer PUBLIC cg_core PRIVATE imgui glfw OpenGL::GL)
cg_enable_warnings(cg_viewer)
