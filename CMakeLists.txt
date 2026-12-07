cmake_minimum_required(VERSION 3.15)
project(PyRayCasting CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------------------------------------------------------------------------
# Dependencia: GLFW (+ OpenGL). Usada pelo Display::show, chamado por
# raytracer, tarefa1, tarefa2 e tarefa3. Busca NAO e REQUIRED: sem GLFW
# instalado, nenhum alvo e criado, mas "cmake -B build" nao falha (so avisa).
#
# Linux:   sudo apt install libglfw3-dev
# macOS:   brew install glfw
# Windows: vcpkg install glfw3   (ou MSYS2: pacman -S mingw-w64-x86_64-glfw)
# ---------------------------------------------------------------------------
find_package(glfw3 QUIET)
find_package(OpenGL QUIET)

set(HEADER_DIR "${CMAKE_SOURCE_DIR}/header")
set(SRC_DIR    "${CMAKE_SOURCE_DIR}/src")

if(glfw3_FOUND AND OpenGL_FOUND)

    # -----------------------------------------------------------------------
    # Alvo "raytracer": pipeline completo (Camera, Scene, SceneLoader,
    # Renderer, Display). Le todos os .cpp de src/, exceto:
    #   - "Janela 2.cpp"  -> duplicado de Janela.cpp (simbolo repetido)
    #   - "Tarefa1.cpp", "Tarefa2.cpp", "Tarefa3.cpp" -> cada um tem seu
    #     proprio main(), nao entram no raytracer
    # -----------------------------------------------------------------------
    file(GLOB RAYTRACER_SOURCES CONFIGURE_DEPENDS "${SRC_DIR}/*.cpp")
    list(FILTER RAYTRACER_SOURCES EXCLUDE REGEX ".*Janela 2\\.cpp$")
    list(FILTER RAYTRACER_SOURCES EXCLUDE REGEX ".*/Tarefa1\\.cpp$")
    list(FILTER RAYTRACER_SOURCES EXCLUDE REGEX ".*/Tarefa2\\.cpp$")
    list(FILTER RAYTRACER_SOURCES EXCLUDE REGEX ".*/Tarefa3\\.cpp$")
    list(FILTER RAYTRACER_SOURCES EXCLUDE REGEX ".*/TrabalhoFinal\\.cpp$")
    list(FILTER RAYTRACER_SOURCES EXCLUDE REGEX ".*/InteractiveViewer\\.cpp$")

    add_executable(raytracer ${RAYTRACER_SOURCES})
    target_include_directories(raytracer PRIVATE "${HEADER_DIR}")
    target_link_libraries(raytracer PRIVATE glfw OpenGL::GL)

    # -----------------------------------------------------------------------
    # Alvo "trabalho_final": mesmas classes do raytracer, mas com o main de
    # TrabalhoFinal.cpp (camera Eye/At/Up/d/janela, salva PPM).
    # -----------------------------------------------------------------------
    set(TRABALHO_FINAL_SOURCES ${RAYTRACER_SOURCES})
    list(FILTER TRABALHO_FINAL_SOURCES EXCLUDE REGEX ".*/main\\.cpp$")
    list(APPEND TRABALHO_FINAL_SOURCES "${SRC_DIR}/TrabalhoFinal.cpp" "${SRC_DIR}/InteractiveViewer.cpp")

    # Dear ImGui (external/imgui, MIT) com backends GLFW + OpenGL2.
    set(IMGUI_DIR "${CMAKE_SOURCE_DIR}/external/imgui")
    add_library(imgui STATIC
            "${IMGUI_DIR}/imgui.cpp"
            "${IMGUI_DIR}/imgui_draw.cpp"
            "${IMGUI_DIR}/imgui_tables.cpp"
            "${IMGUI_DIR}/imgui_widgets.cpp"
            "${IMGUI_DIR}/backends/imgui_impl_glfw.cpp"
            "${IMGUI_DIR}/backends/imgui_impl_opengl2.cpp"
    )
    target_include_directories(imgui PUBLIC "${IMGUI_DIR}")
    target_link_libraries(imgui PUBLIC glfw OpenGL::GL)

    add_executable(trabalho_final ${TRABALHO_FINAL_SOURCES})
    target_include_directories(trabalho_final PRIVATE "${HEADER_DIR}")
    target_link_libraries(trabalho_final PRIVATE glfw OpenGL::GL imgui)

    # OpenMP (opcional): paraleliza o loop de linhas de renderWithCamera.
    find_package(OpenMP QUIET)
    if(OpenMP_CXX_FOUND)
        target_link_libraries(trabalho_final PRIVATE OpenMP::OpenMP_CXX)
    endif()

    # main.cpp resolve o caminho de scenes/scene1.txt a partir do proprio
    # __FILE__, entao nenhuma copia extra de arquivos e necessaria para
    # rodar a partir da raiz do projeto ou do diretorio de build.

    # -----------------------------------------------------------------------
    # Alvo "tarefa1": pinta uma esfera (hit/no-hit, sem Phong), salva em
    # canvas.ppm E mostra numa janela via Display::show.
    # -----------------------------------------------------------------------
    add_executable(tarefa1
            "${SRC_DIR}/Tarefa1.cpp"
            "${SRC_DIR}/Vector3.cpp"
            "${SRC_DIR}/Ray.cpp"
            "${SRC_DIR}/Color.cpp"
            "${SRC_DIR}/Material.cpp"
            "${SRC_DIR}/Sphere.cpp"
            "${SRC_DIR}/Matrix4.cpp"
            "${SRC_DIR}/Texture.cpp"
            "${SRC_DIR}/Janela.cpp"
            "${SRC_DIR}/Framebuffer.cpp"
            "${SRC_DIR}/Display.cpp"
    )
    target_include_directories(tarefa1 PRIVATE "${HEADER_DIR}")
    target_link_libraries(tarefa1 PRIVATE glfw OpenGL::GL)

    # -----------------------------------------------------------------------
    # Alvo "tarefa2": esfera iluminada por uma fonte pontual (difusa +
    # especular de Phong), salva em canvas.ppm E mostra numa janela.
    # -----------------------------------------------------------------------
    add_executable(tarefa2
            "${SRC_DIR}/Tarefa2.cpp"
            "${SRC_DIR}/Vector3.cpp"
            "${SRC_DIR}/Ray.cpp"
            "${SRC_DIR}/Color.cpp"
            "${SRC_DIR}/Material.cpp"
            "${SRC_DIR}/Sphere.cpp"
            "${SRC_DIR}/Matrix4.cpp"
            "${SRC_DIR}/Texture.cpp"
            "${SRC_DIR}/Janela.cpp"
            "${SRC_DIR}/Framebuffer.cpp"
            "${SRC_DIR}/Display.cpp"
    )
    target_include_directories(tarefa2 PRIVATE "${HEADER_DIR}")
    target_link_libraries(tarefa2 PRIVATE glfw OpenGL::GL)

    # Alvo "tarefa3": esfera + dois planos, luz pontual + luz ambiente,
    # com sombra (raio de sombra testado contra a esfera). Nao usa Janela.
    add_executable(tarefa3
            "${SRC_DIR}/Tarefa3.cpp"
            "${SRC_DIR}/Vector3.cpp"
            "${SRC_DIR}/Ray.cpp"
            "${SRC_DIR}/Color.cpp"
            "${SRC_DIR}/Material.cpp"
            "${SRC_DIR}/Sphere.cpp"
            "${SRC_DIR}/Matrix4.cpp"
            "${SRC_DIR}/Texture.cpp"
            "${SRC_DIR}/Framebuffer.cpp"
            "${SRC_DIR}/Display.cpp"
    )
    target_include_directories(tarefa3 PRIVATE "${HEADER_DIR}")
    target_link_libraries(tarefa3 PRIVATE glfw OpenGL::GL)

else()
    message(WARNING "GLFW e/ou OpenGL nao encontrados -- nenhum alvo sera criado (instale libglfw3-dev / brew install glfw).")
endif()

# ---------------------------------------------------------------------------
# Alvo "testes_geometria": testes numericos das intersecoes do trabalho
# final. Nao depende de GLFW. Rodar: ./build/testes_geometria
# ---------------------------------------------------------------------------
add_executable(testes_geometria
        "${CMAKE_SOURCE_DIR}/tests/TestesGeometria.cpp"
        "${SRC_DIR}/Vector3.cpp"
        "${SRC_DIR}/Ray.cpp"
        "${SRC_DIR}/Color.cpp"
        "${SRC_DIR}/Material.cpp"
        "${SRC_DIR}/Sphere.cpp"
        "${SRC_DIR}/Plane.cpp"
        "${SRC_DIR}/Cylinder.cpp"
        "${SRC_DIR}/Cone.cpp"
        "${SRC_DIR}/Mesh.cpp"
        "${SRC_DIR}/OctantCheck.cpp"
        "${SRC_DIR}/Matrix4.cpp"
        "${SRC_DIR}/Texture.cpp"
        "${SRC_DIR}/Quaternion.cpp"
        "${SRC_DIR}/Camera.cpp"
        "${SRC_DIR}/Janela.cpp"
        "${SRC_DIR}/PointLight.cpp"
)
target_include_directories(testes_geometria PRIVATE "${HEADER_DIR}")

# Testes das transformacoes (F3): mesmas classes, outro main.
add_executable(testes_transformacoes
        "${CMAKE_SOURCE_DIR}/tests/TestesTransformacoes.cpp"
        "${SRC_DIR}/Vector3.cpp"
        "${SRC_DIR}/Ray.cpp"
        "${SRC_DIR}/Color.cpp"
        "${SRC_DIR}/Material.cpp"
        "${SRC_DIR}/Sphere.cpp"
        "${SRC_DIR}/Cylinder.cpp"
        "${SRC_DIR}/Cone.cpp"
        "${SRC_DIR}/Mesh.cpp"
        "${SRC_DIR}/Matrix4.cpp"
        "${SRC_DIR}/Texture.cpp"
        "${SRC_DIR}/Quaternion.cpp"
)
target_include_directories(testes_transformacoes PRIVATE "${HEADER_DIR}")

# Testes de textura, mapeamento e materiais nomeados (F4).
add_executable(testes_textura
        "${CMAKE_SOURCE_DIR}/tests/TestesTextura.cpp"
        "${SRC_DIR}/Vector3.cpp"
        "${SRC_DIR}/Ray.cpp"
        "${SRC_DIR}/Color.cpp"
        "${SRC_DIR}/Material.cpp"
        "${SRC_DIR}/Texture.cpp"
        "${SRC_DIR}/Sphere.cpp"
        "${SRC_DIR}/Plane.cpp"
        "${SRC_DIR}/Cylinder.cpp"
        "${SRC_DIR}/Cone.cpp"
        "${SRC_DIR}/Mesh.cpp"
        "${SRC_DIR}/Matrix4.cpp"
        "${SRC_DIR}/Quaternion.cpp"
        "${SRC_DIR}/Camera.cpp"
        "${SRC_DIR}/Janela.cpp"
        "${SRC_DIR}/PointLight.cpp"
        "${SRC_DIR}/SceneLoader.cpp"
)
target_include_directories(testes_textura PRIVATE "${HEADER_DIR}")

# Testes das luzes (F5), passando pelo Renderer (imagens 1x1, sem janela).
add_executable(testes_luzes
        "${CMAKE_SOURCE_DIR}/tests/TestesLuzes.cpp"
        "${SRC_DIR}/Vector3.cpp"
        "${SRC_DIR}/Ray.cpp"
        "${SRC_DIR}/Color.cpp"
        "${SRC_DIR}/Material.cpp"
        "${SRC_DIR}/Texture.cpp"
        "${SRC_DIR}/Sphere.cpp"
        "${SRC_DIR}/Plane.cpp"
        "${SRC_DIR}/Matrix4.cpp"
        "${SRC_DIR}/Camera.cpp"
        "${SRC_DIR}/Janela.cpp"
        "${SRC_DIR}/PointLight.cpp"
        "${SRC_DIR}/Framebuffer.cpp"
        "${SRC_DIR}/Renderer.cpp"
)
target_include_directories(testes_luzes PRIVATE "${HEADER_DIR}")

# Testes das projecoes (F6).
add_executable(testes_projecoes
        "${CMAKE_SOURCE_DIR}/tests/TestesProjecoes.cpp"
        "${SRC_DIR}/Vector3.cpp"
        "${SRC_DIR}/Ray.cpp"
        "${SRC_DIR}/Camera.cpp"
)
target_include_directories(testes_projecoes PRIVATE "${HEADER_DIR}")

# Testes do pick (F7).
add_executable(testes_pick
        "${CMAKE_SOURCE_DIR}/tests/TestesPick.cpp"
        "${SRC_DIR}/Vector3.cpp"
        "${SRC_DIR}/Ray.cpp"
        "${SRC_DIR}/Color.cpp"
        "${SRC_DIR}/Material.cpp"
        "${SRC_DIR}/Texture.cpp"
        "${SRC_DIR}/Sphere.cpp"
        "${SRC_DIR}/Plane.cpp"
        "${SRC_DIR}/Cylinder.cpp"
        "${SRC_DIR}/Cone.cpp"
        "${SRC_DIR}/Mesh.cpp"
        "${SRC_DIR}/Matrix4.cpp"
        "${SRC_DIR}/Quaternion.cpp"
        "${SRC_DIR}/Camera.cpp"
        "${SRC_DIR}/Janela.cpp"
        "${SRC_DIR}/PointLight.cpp"
        "${SRC_DIR}/Framebuffer.cpp"
        "${SRC_DIR}/Renderer.cpp"
        "${SRC_DIR}/SceneLoader.cpp"
)
target_include_directories(testes_pick PRIVATE "${HEADER_DIR}")
# --- refactored library (work in progress) ---
include(cmake/CompilerWarnings.cmake)
add_subdirectory(src)
