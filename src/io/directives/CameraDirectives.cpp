#include "io/Directives.h"

namespace cg::io {
namespace {

// eye x y z
void eye(DirectiveContext& c) {
    c.draft.camera.eye = c.reader.point("Eye");
}

// at x y z
void at(DirectiveContext& c) {
    c.draft.camera.at = c.reader.point("At");
}

// up x y z   (a POINT: the camera's up vector is Up - Eye)
void up(DirectiveContext& c) {
    c.draft.camera.up = c.reader.point("Up");
}

// d distance
void windowDistance(DirectiveContext& c) {
    c.draft.camera.window.distance = c.reader.number("d");
}

// window xmin xmax ymin ymax
void window(DirectiveContext& c) {
    ViewWindow& w = c.draft.camera.window;
    w.xmin = c.reader.number("xmin");
    w.xmax = c.reader.number("xmax");
    w.ymin = c.reader.number("ymin");
    w.ymax = c.reader.number("ymax");
}

// projection perspective | orthographic | oblique beta_degrees alpha_degrees
void projection(DirectiveContext& c) {
    const std::string_view kind = c.reader.word("projection kind");
    if (kind == "perspective") {
        c.draft.camera.projection = PerspectiveProjection{};
    } else if (kind == "orthographic") {
        c.draft.camera.projection = OrthographicProjection{};
    } else if (kind == "oblique") {
        const Degrees beta{c.reader.number("oblique beta")};
        const Degrees alpha{c.reader.number("oblique alpha")};
        c.draft.camera.projection = ObliqueProjection(beta, alpha);
    } else {
        c.reader.fail("projection must be perspective, orthographic or oblique");
    }
}

} // namespace

void addCameraDirectives(DirectiveTable& table) {
    table.emplace("eye", eye);
    table.emplace("at", at);
    table.emplace("up", up);
    table.emplace("d", windowDistance);
    table.emplace("window", window);
    table.emplace("projection", projection);
}

} // namespace cg::io
