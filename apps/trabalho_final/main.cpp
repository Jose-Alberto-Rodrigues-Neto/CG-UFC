// Final project of Computer Graphics I (UFC): renders a scene file to a PPM image and opens the
// interactive viewer. Run without arguments for the usage of the options.

#include <exception>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#include "CommandLine.h"
#include "image/Image.h"
#include "io/SceneLoader.h"
#include "render/Renderer.h"
#include "scene/FirstOctantCheck.h"
#include "viewer/InteractiveViewer.h"

namespace {

namespace fs = std::filesystem;

/// Scene used when none is given on the command line.
fs::path defaultScene() {
    return fs::path(CG_PROJECT_DIR) / "scenes" / "trabalho-final" / "f8-museu.txt";
}

void reportFirstOctant(const cg::Scene& scene) {
    const auto problems = cg::findObjectsOutsideFirstOctant(scene);
    if (problems.empty()) {
        std::cout << "First octant: ok (" << scene.objects.size() << " objects)\n";
        return;
    }
    std::cout << "WARNING - outside the first octant:\n";
    for (const auto& problem : problems) {
        std::cout << "  " << problem << "\n";
    }
}

int run(const cg::app::CommandLine& options) {
    if (!fs::exists(options.scene)) {
        std::cerr << "Scene not found: " << options.scene.string() << "\n";
        return 1;
    }
    cg::Scene scene = cg::io::loadScene(options.scene);
    reportFirstOctant(scene);

    const fs::path output = options.outputPath();
    if (output.has_parent_path()) {
        fs::create_directories(output.parent_path());
    }
    std::cout << "Scene: " << options.scene.string() << "\nRendering " << scene.resolution.width
              << " x " << scene.resolution.height << "...\n"
              << std::flush;

    cg::Image image(scene.resolution);
    cg::renderImage(scene, scene.settings, image);
    image.savePpm(output);
    std::cout << "Image saved to " << output.string() << "\n" << std::flush;

    if (options.showWindow) {
        cg::viewer::ViewerOptions viewerOptions;
        viewerOptions.title = "Final project - CG (" + options.scene.stem().string() + ")";
        viewerOptions.initialPick = options.initialPick;
        viewerOptions.screenshotPath = options.screenshot;
        cg::viewer::runInteractiveViewer(scene, viewerOptions);
    }
    return 0;
}

} // namespace

int main(int argc, char* argv[]) {
    try {
        const std::vector<std::string> arguments(argv + 1, argv + argc);
        return run(cg::app::parseCommandLine(arguments, defaultScene()));
    } catch (const cg::app::UsageError& error) {
        std::cerr << "ERROR: " << error.what() << "\n" << cg::app::usage() << "\n";
    } catch (const std::exception& error) {
        std::cerr << "\nERROR: " << error.what() << "\n";
    }
    return 1;
}
