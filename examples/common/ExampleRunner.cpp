#include "ExampleRunner.h"

#include <cstdlib>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string_view>

#include "viewer/ImageWindow.h"

namespace cg::examples {
namespace {

constexpr std::string_view kOutOption = "--out";
constexpr std::string_view kNoWindowOption = "--no-window";

struct Options {
    std::filesystem::path output;
    bool showWindow = true;
};

Options parseOptions(int argc, char** argv, const std::filesystem::path& defaultOutput) {
    Options options{defaultOutput, true};
    for (int i = 1; i < argc; ++i) {
        const std::string_view argument = argv[i];
        if (argument == kNoWindowOption) {
            options.showWindow = false;
        } else if (argument == kOutOption && i + 1 < argc) {
            options.output = argv[++i];
        } else {
            throw std::invalid_argument("unknown or incomplete option '" + std::string(argument) +
                                        "'; usage: [--out <file.ppm>] [--no-window]");
        }
    }
    return options;
}

void save(const Image& image, const std::filesystem::path& output) {
    if (output.has_parent_path()) {
        std::filesystem::create_directories(output.parent_path());
    }
    image.savePpm(output);
    std::cout << "Canvas " << image.width() << "x" << image.height() << " saved to "
              << output.string() << "\n";
}

} // namespace

int runExample(int argc, char** argv, const ExampleInfo& info,
               const std::function<Image()>& render) {
    try {
        const Options options = parseOptions(argc, argv, info.defaultOutput);
        const Image image = render();
        save(image, options.output);
        if (options.showWindow) {
            viewer::showImage(image, info.windowTitle); // closes with Esc
        }
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << "\n";
        return EXIT_FAILURE;
    }
}

} // namespace cg::examples
