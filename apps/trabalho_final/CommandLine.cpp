#include "CommandLine.h"

namespace cg::app {
namespace {

constexpr std::string_view kDefaultOutputDirectory = "TrabalhoFinal-Output";
constexpr std::string_view kImageExtension = ".ppm";

/// Walks the argument list, handing out option values.
class ArgumentCursor {
public:
    explicit ArgumentCursor(std::span<const std::string> arguments) : arguments_(arguments) {}

    [[nodiscard]] bool done() const { return index_ >= arguments_.size(); }
    [[nodiscard]] const std::string& next() { return arguments_[index_++]; }

    [[nodiscard]] const std::string& valueOf(std::string_view option) {
        if (done()) {
            throw UsageError("missing value for " + std::string(option));
        }
        return next();
    }

    [[nodiscard]] int integerValueOf(std::string_view option) {
        const std::string& text = valueOf(option);
        try {
            std::size_t consumed = 0;
            const int value = std::stoi(text, &consumed);
            if (consumed == text.size()) {
                return value;
            }
        } catch (const std::exception&) {
        }
        throw UsageError(std::string(option) + " expects integers, got '" + text + "'");
    }

private:
    std::span<const std::string> arguments_;
    std::size_t index_ = 0;
};

} // namespace

std::filesystem::path CommandLine::outputPath() const {
    if (output) {
        return *output;
    }
    return std::filesystem::path(kDefaultOutputDirectory) /
           (scene.stem().string() + std::string(kImageExtension));
}

std::string usage() {
    return "usage: trabalho_final [scene.txt] [--out image.ppm] [--no-window]\n"
           "                      [--click column row] [--screenshot window.ppm]";
}

CommandLine parseCommandLine(std::span<const std::string> arguments,
                             const std::filesystem::path& defaultScene) {
    CommandLine options;
    options.scene = defaultScene;
    ArgumentCursor cursor(arguments);
    while (!cursor.done()) {
        const std::string& argument = cursor.next();
        if (argument == "--no-window") {
            options.showWindow = false;
        } else if (argument == "--out") {
            options.output = cursor.valueOf(argument);
        } else if (argument == "--screenshot") {
            options.screenshot = cursor.valueOf(argument);
        } else if (argument == "--click") {
            const int column = cursor.integerValueOf(argument);
            const int row = cursor.integerValueOf(argument);
            options.initialPick = viewer::PixelPosition{column, row};
        } else if (argument.starts_with("--")) {
            throw UsageError("unknown option " + argument);
        } else {
            options.scene = argument;
        }
    }
    return options;
}

} // namespace cg::app
