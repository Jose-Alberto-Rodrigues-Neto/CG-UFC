// =============================================================================
// Trabalho final de CG - ponto de entrada.
//
// Uso:
//   trabalho_final [cena.txt] [--out saida.ppm] [--no-window]
//                  [--click col lin] [--screenshot janela.ppm]
//
// Sem cena, usa scenes/trabalho-final/f1-camera.txt. Sem --out, salva em
// TrabalhoFinal-Output/<nome-da-cena>.ppm. Depois abre a janela interativa
// (pick com clique + paineis Dear ImGui). --no-window so salva a imagem.
// --click faz um pick automatico ao abrir; --screenshot salva a janela
// inteira (imagem + paineis) e fecha. Os dois servem para testar a janela.
// =============================================================================

#include <iostream>
#include <exception>
#include <filesystem>
#include <string>

#include "SceneLoader.h"
#include "Framebuffer.h"
#include "Renderer.h"
#include "InteractiveViewer.h"
#include "OctantCheck.h"

namespace fs = std::filesystem;

static fs::path projectDirectory()
{
    // __FILE__ = <projeto>/src/TrabalhoFinal.cpp
    return fs::path(__FILE__).parent_path().parent_path();
}

int main(int argc, char* argv[])
{
    try
    {
        fs::path sceneFile = projectDirectory() / "scenes" / "trabalho-final" / "f1-camera.txt";
        fs::path outFile;
        bool     showWindow = true;
        InteractiveViewer::Options viewer;

        for (int a = 1; a < argc; ++a)
        {
            std::string arg = argv[a];
            if (arg == "--no-window")                       showWindow = false;
            else if (arg == "--out" && a + 1 < argc)        outFile = argv[++a];
            else if (arg == "--screenshot" && a + 1 < argc) viewer.screenshot = argv[++a];
            else if (arg == "--click" && a + 2 < argc)
            {
                viewer.clickCol = std::stoi(argv[++a]);
                viewer.clickLin = std::stoi(argv[++a]);
            }
            else                                             sceneFile = arg;
        }

        if (!fs::exists(sceneFile))
        {
            std::cerr << "Cena nao encontrada: " << sceneFile << "\n";
            return 1;
        }

        Scene scene = SceneLoader::loadFromFile(sceneFile.string());
        if (!scene.hasViewCamera)
        {
            std::cerr << "A cena precisa dos tokens eye, at e up (camera do trabalho final).\n";
            return 1;
        }

        // Requisito 1.2: primeiro octante (so avisa; a cena final deve passar).
        auto problems = checkFirstOctant(scene);
        if (problems.empty())
        {
            std::cout << "Primeiro octante: ok (" << scene.objects.size() << " objetos)\n";
        }
        else
        {
            std::cout << "AVISO - fora do primeiro octante:\n";
            for (const auto& p : problems) std::cout << "  " << p << "\n";
        }

        if (outFile.empty())
        {
            outFile = fs::path("TrabalhoFinal-Output") / (sceneFile.stem().string() + ".ppm");
        }
        if (outFile.has_parent_path())
        {
            fs::create_directories(outFile.parent_path());
        }

        std::cout << "Cena: " << sceneFile.string() << "\n"
                  << "Renderizando " << scene.width << " x " << scene.height << "...\n" << std::flush;

        Framebuffer framebuffer(scene.width, scene.height);
        Renderer    renderer;
        renderer.setEpsilon(scene.epsilon);
        renderer.renderWithCamera(scene, framebuffer);
        framebuffer.savePPM(outFile.string());

        std::cout << "Imagem salva em " << outFile.string() << "\n" << std::flush;

        if (showWindow)
        {
            InteractiveViewer::run(scene, "Trabalho Final - CG (" + sceneFile.stem().string() + ")", viewer);
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "\nERRO: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
