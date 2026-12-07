# The course's earlier assignments rebuilt on cg_core. Each one saves its canvas as a PPM
# (default TarefaN-Output/canvas.ppm, or `--out <file>`) and shows it in a window unless
# `--no-window` is given. Only built when GLFW/OpenGL were found (see the top-level file).

# Command line, saving and showing, shared by the three programs.
add_library(cg_example_runner STATIC common/ExampleRunner.cpp)
target_include_directories(cg_example_runner PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(cg_example_runner PUBLIC cg_core PRIVATE cg_viewer)
cg_enable_warnings(cg_example_runner)

foreach(example IN ITEMS tarefa1 tarefa2 tarefa3)
    add_executable(${example} ${example}/main.cpp)
    target_link_libraries(${example} PRIVATE cg_core cg_viewer cg_example_runner)
    cg_enable_warnings(${example})
endforeach()

# Regression: each program must reproduce, byte for byte, the canvas committed in the repository.
foreach(number IN ITEMS 1 2 3)
    set(example tarefa${number})
    set(output "${CMAKE_CURRENT_BINARY_DIR}/${example}-canvas.ppm")
    add_test(NAME ${example}_renders
             COMMAND ${example} --no-window --out "${output}")
    add_test(NAME ${example}_matches_reference
             COMMAND ${CMAKE_COMMAND} -E compare_files "${output}"
                     "${PROJECT_SOURCE_DIR}/Tarefa${number}-Output/canvas.ppm")
    # The comparison needs a successful render: if rendering fails it is not run, so a stale file
    # left by an earlier run cannot make it pass.
    set_tests_properties(${example}_renders PROPERTIES FIXTURES_SETUP ${example}_canvas)
    set_tests_properties(${example}_matches_reference PROPERTIES FIXTURES_REQUIRED ${example}_canvas)
endforeach()
