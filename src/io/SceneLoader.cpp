#include "io/SceneLoader.h"

#include "io/Directives.h"

namespace cg::io {
namespace {

const DirectiveTable& directiveTable() {
    static const DirectiveTable table = [] {
        DirectiveTable t;
        addCameraDirectives(t);
        addSettingsDirectives(t);
        addMaterialDirectives(t);
        addObjectDirectives(t);
        addLightDirectives(t);
        addTransformDirectives(t);
        return t;
    }();
    return table;
}

/// Restores the include depth when a file is finished (or abandoned by an exception).
struct DepthGuard {
    int& depth;
    ~DepthGuard() { --depth; }
};

} // namespace

void SceneParser::parseInto(const std::filesystem::path& file, SceneDraft& draft) {
    if (depth_ > kMaxIncludeDepth) {
        throw ParseError(file, 0, "includes nested too deeply (cycle?)");
    }
    ++depth_;
    const DepthGuard leaveFile{depth_};
    TokenReader reader(file);
    DirectiveContext context{reader, draft, *this};
    while (const auto keyword = reader.next()) {
        const auto directive = directiveTable().find(*keyword);
        if (directive == directiveTable().end()) {
            reader.fail("unknown directive '" + std::string(*keyword) + "'");
        }
        try {
            directive->second(context);
        } catch (const ParseError&) {
            throw;
        } catch (const std::exception& error) {
            // Errors from constructors (invalid radius, degenerate axis...) get the location of
            // the directive that caused them; their messages already name the object.
            reader.fail(error.what());
        }
    }
}

Scene SceneParser::parse(const std::filesystem::path& file) {
    SceneDraft draft;
    parseInto(file, draft);
    try {
        return std::move(draft).finish();
    } catch (const std::invalid_argument& error) {
        throw ParseError(file, 0, error.what());
    }
}

Scene loadScene(const std::filesystem::path& file) {
    return SceneParser().parse(file);
}

} // namespace cg::io
