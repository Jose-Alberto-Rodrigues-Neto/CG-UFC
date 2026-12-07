# cg_viewer: the interactive window (GLFW + OpenGL 2 + Dear ImGui).
add_library(cg_viewer STATIC
    ImageWindow.cpp
    InteractiveViewer.cpp
)
target_link_libraries(cg_viewer PUBLIC cg_core PRIVATE imgui glfw OpenGL::GL)
cg_enable_warnings(cg_viewer)
