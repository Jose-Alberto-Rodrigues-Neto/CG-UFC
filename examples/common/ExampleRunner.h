#pragma once

#include <filesystem>
#include <functional>
#include <string>

#include "image/Image.h"

/// Command-line handling shared by the course's earlier assignments (tarefa1..3).
namespace cg::examples {

/// What distinguishes one example from another, besides its rendering.
struct ExampleInfo {
    /// Where the image goes when `--out` is not given (relative to the working directory).
    std::filesystem::path defaultOutput;
    /// Title of the window that shows the result.
    std::string windowTitle;
};

/// Runs an example:
///   1. parses the command line: `--out <file>` (output PPM) and `--no-window` (skip the window);
///   2. calls `render`;
///   3. saves the image as a binary PPM, creating the output directory if needed;
///   4. shows the image in a window unless `--no-window` was given.
/// Returns the process exit code; errors are reported on stderr.
int runExample(int argc, char** argv, const ExampleInfo& info,
               const std::function<Image()>& render);

} // namespace cg::examples
