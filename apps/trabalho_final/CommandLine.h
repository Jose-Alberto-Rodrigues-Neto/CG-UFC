#pragma once

#include <filesystem>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>

#include "viewer/InteractiveViewer.h"

namespace cg::app {

/// Invalid command line; the program prints the message followed by the usage text.
class UsageError : public std::invalid_argument {
public:
    explicit UsageError(const std::string& what) : std::invalid_argument(what) {}
};

/// Options of the trabalho_final program.
struct CommandLine {
    std::filesystem::path scene;
    /// Where to save the rendered image; defaults to TrabalhoFinal-Output/<scene name>.ppm.
    std::optional<std::filesystem::path> output;
    bool showWindow = true;
    /// --click col row: pick this pixel when the window opens.
    std::optional<viewer::PixelPosition> initialPick;
    /// --screenshot file.ppm: save the whole window and quit.
    std::optional<std::filesystem::path> screenshot;

    [[nodiscard]] std::filesystem::path outputPath() const;
};

/// Usage text shown on errors.
[[nodiscard]] std::string usage();

/// Parses `arguments` (without the program name). `defaultScene` is used when no scene file is
/// given. Throws UsageError on unknown options or missing values.
[[nodiscard]] CommandLine parseCommandLine(std::span<const std::string> arguments,
                                           const std::filesystem::path& defaultScene);

} // namespace cg::app
