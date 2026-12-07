cmake_minimum_required(VERSION 3.20)
project(CgRayCasting LANGUAGES CXX)

# Ray caster of the Computer Graphics I final project (UFC).
#
#   src/       cg_core library (math, geometry, materials, lights, camera, render, scene I/O)
#              and cg_viewer (GLFW + Dear ImGui window)
#   apps/      trabalho_final, the final project program
#   examples/  the course's earlier assignments (tarefa1..3), rebuilt on cg_core
#   tests/     one test program per module, run with `ctest --test-dir build`
#
# Dependencies: a C++20 compiler; GLFW and OpenGL for the windowed programs (optional: without
# them only the library and the tests are built); OpenMP (optional) for parallel rendering.
#   Linux:   sudo apt install libglfw3-dev
#   macOS:   brew install glfw
#   Windows: MSYS2 UCRT64 -> pacman -S mingw-w64-ucrt-x86_64-glfw

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(cmake/CompilerWarnings.cmake)

find_package(glfw3 QUIET)
find_package(OpenGL QUIET)
if(glfw3_FOUND AND OpenGL_FOUND)
    set(CG_WITH_WINDOW ON)
else()
    set(CG_WITH_WINDOW OFF)
    message(WARNING "GLFW and/or OpenGL not found: only cg_core and the tests will be built.")
endif()

enable_testing()

if(CG_WITH_WINDOW)
    add_subdirectory(external)
endif()
add_subdirectory(src)
add_subdirectory(tests)
if(CG_WITH_WINDOW)
    add_subdirectory(apps)
    add_subdirectory(examples)
endif()
