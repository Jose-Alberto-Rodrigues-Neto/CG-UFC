#include "io/Directives.h"
#include "io/SceneLoader.h"

namespace cg::io {
namespace {

// resolution width height
void resolution(DirectiveContext& c) {
    c.draft.resolution.width = c.reader.integer("image width");
    c.draft.resolution.height = c.reader.integer("image height");
}

// epsilon value
void epsilon(DirectiveContext& c) {
    c.draft.settings.epsilon = c.reader.number("epsilon");
}

// samples N   (N x N rays per pixel)
void samples(DirectiveContext& c) {
    const int n = c.reader.integer("samples per axis");
    if (n < 1 || n > RenderSettings::kMaxSamplesPerAxis) {
        c.reader.fail("samples must be between 1 and " +
                      std::to_string(RenderSettings::kMaxSamplesPerAxis));
    }
    c.draft.settings.samplesPerAxis = n;
}

// ambient r g b
void ambient(DirectiveContext& c) {
    c.draft.ambientLight = c.reader.color("ambient light");
}

// background r g b
void background(DirectiveContext& c) {
    c.draft.background = c.reader.color("background color");
}

// include file.txt   (relative to the current file)
void include(DirectiveContext& c) {
    c.parser.parseInto(c.reader.resolve(c.reader.word("included file")), c.draft);
}

} // namespace

void addSettingsDirectives(DirectiveTable& table) {
    table.emplace("resolution", resolution);
    table.emplace("epsilon", epsilon);
    table.emplace("samples", samples);
    table.emplace("ambient", ambient);
    table.emplace("background", background);
    table.emplace("include", include);
}

} // namespace cg::io
