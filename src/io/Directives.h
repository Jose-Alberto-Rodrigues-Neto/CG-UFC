#pragma once

#include <string_view>
#include <unordered_map>

#include "io/SceneDraft.h"
#include "io/TokenReader.h"

/// The scene format is a sequence of directives: a keyword followed by its values. Each
/// directive is a small function registered in a table under its keyword; the parser only reads
/// the keyword and dispatches. Directives are grouped by topic, one file per group.
namespace cg::io {

class SceneParser;

/// What a directive can see and change.
struct DirectiveContext {
    TokenReader& reader;
    SceneDraft& draft;
    SceneParser& parser; // for `include`
};

using Directive = void (*)(DirectiveContext&);
using DirectiveTable = std::unordered_map<std::string_view, Directive>;

/// eye, at, up, d, window, projection.
void addCameraDirectives(DirectiveTable& table);
/// resolution, epsilon, samples, ambient, background, include.
void addSettingsDirectives(DirectiveTable& table);
/// material, texture, emission.
void addMaterialDirectives(DirectiveTable& table);
/// sphere, plane, cylinder, cone, mesh, box, name, noshadow.
void addObjectDirectives(DirectiveTable& table);
/// light, spotlight, dirlight, attenuation.
void addLightDirectives(DirectiveTable& table);
/// translate, scale, rotate, rotate_axis, shear, mirror.
void addTransformDirectives(DirectiveTable& table);

/// Reads an object's material: either `ka(3) kd(3) ks(3) shininess` or `use <name>`.
[[nodiscard]] Material readMaterial(DirectiveContext& context);

} // namespace cg::io
