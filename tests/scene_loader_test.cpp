// Error reporting of the scene loader: every error is a ParseError whose message starts with
// `file:line:`, and a scene without a complete camera (eye, at, up) is refused.
#include <string>
#include <string_view>

#include "io/SceneLoader.h"
#include "io/TokenReader.h"
#include "support/Check.h"
#include "support/TempFile.h"

namespace {

using namespace cg;
using test::check;

constexpr std::string_view kCamera = "eye 10 10 50\nat 10 10 10\nup 10 20 50\n";

/// Message of the ParseError thrown while loading `text`, or an empty string if none was thrown.
std::string parseErrorOf(std::string_view fileName, const std::string& text,
                         std::string& filePath) {
    const test::TempFile file(fileName, text);
    filePath = file.path().string();
    try {
        (void)io::loadScene(file.path());
    } catch (const io::ParseError& error) {
        return error.what();
    }
    return {};
}

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

} // namespace

int main() {
    std::string path;

    // Line 4: the token after the camera.
    const std::string unknown =
        parseErrorOf("cg_loader_test_unknown.txt", std::string(kCamera) + "teapot 1 2 3\n", path);
    check(contains(unknown, path + ":4:") && contains(unknown, "unknown directive 'teapot'"),
          "unknown directive: message carries file:line");

    // The legacy camera tokens of the first assignments are gone.
    const std::string legacy =
        parseErrorOf("cg_loader_test_legacy.txt", "camera 0 0 0  0 0 -1  0 1 0  90\n", path);
    check(contains(legacy, path + ":1:") && contains(legacy, "unknown directive 'camera'"),
          "legacy 'camera' directive is an unknown directive");

    // Without eye/at/up there is no camera: the scene is refused once the file has been read.
    const std::string sphere = "sphere 10 10 10 2  0.1 0.1 0.1  0.5 0.5 0.5  0 0 0  1\n";
    const std::string noCamera = parseErrorOf("cg_loader_test_no_camera.txt", sphere, path);
    check(contains(noCamera, path + ":") && contains(noCamera, "incomplete camera"),
          "scene without eye/at/up: refused with ParseError (incomplete camera)");
    const std::string noUp =
        parseErrorOf("cg_loader_test_no_up.txt", "eye 10 10 50\nat 10 10 10\n" + sphere, path);
    check(contains(noUp, "incomplete camera"), "scene without 'up': refused (incomplete camera)");

    // Errors raised by constructors get the location of the directive (line 5 here).
    const std::string badRadius = parseErrorOf(
        "cg_loader_test_radius.txt",
        std::string(kCamera) + "\nsphere 10 10 10 0  0.1 0.1 0.1  0.5 0.5 0.5  0 0 0  1\n", path);
    check(contains(badRadius, path + ":5:") && contains(badRadius, "radius must be positive"),
          "invalid sphere radius: message carries file:line of the directive");

    return test::summary();
}
