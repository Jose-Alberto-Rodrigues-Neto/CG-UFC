#pragma once

#include <filesystem>

#include "io/SceneDraft.h"
#include "scene/Scene.h"

namespace cg::io {

/// Reads scene files. The format is documented in TRABALHO_FINAL.md; `include` lets a file
/// pull in another one (path relative to the including file), sharing the same draft.
class SceneParser {
public:
    /// Maximum nesting of `include` directives; deeper nesting is reported as a likely cycle.
    static constexpr int kMaxIncludeDepth = 8;

    /// Parses `file` and everything it includes into a finished scene.
    /// Throws ParseError (with file and line) on any error.
    [[nodiscard]] Scene parse(const std::filesystem::path& file);

    /// Parses `file` into an existing draft (used by `include`).
    void parseInto(const std::filesystem::path& file, SceneDraft& draft);

private:
    int depth_ = 0;
};

/// Convenience wrapper: `SceneParser().parse(file)`.
[[nodiscard]] Scene loadScene(const std::filesystem::path& file);

} // namespace cg::io
