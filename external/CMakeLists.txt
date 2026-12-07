# Dear ImGui 1.92.9 (MIT), vendored unchanged, with the GLFW and OpenGL 2 backends.
set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/imgui")
add_library(imgui STATIC
    "${IMGUI_DIR}/imgui.cpp"
    "${IMGUI_DIR}/imgui_draw.cpp"
    "${IMGUI_DIR}/imgui_tables.cpp"
    "${IMGUI_DIR}/imgui_widgets.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_glfw.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_opengl2.cpp"
)
target_include_directories(imgui SYSTEM PUBLIC "${IMGUI_DIR}")
target_link_libraries(imgui PUBLIC glfw OpenGL::GL)
