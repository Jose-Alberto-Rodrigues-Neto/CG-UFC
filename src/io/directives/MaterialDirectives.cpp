#include <memory>

#include "io/Directives.h"

namespace cg::io {
namespace {

constexpr std::string_view kUseKeyword = "use";

// material name <material>
void material(DirectiveContext& c) {
    const std::string name(c.reader.word("material name"));
    c.draft.materials[name] = readMaterial(c);
}

PlanarMapping readPlanarMapping(TokenReader& reader) {
    PlanarMapping mapping;
    mapping.origin = reader.point("planar origin");
    mapping.uAxis = reader.vector("planar U axis").normalized();
    mapping.vAxis = reader.vector("planar V axis").normalized();
    mapping.uSize = reader.number("planar U size");
    mapping.vSize = reader.number("planar V size");
    if (!(mapping.uSize > 0.0f) || !(mapping.vSize > 0.0f)) {
        reader.fail("texture tile sizes must be positive");
    }
    return mapping;
}

// texture material file.ppm planar O(3) U(3) V(3) sizeU sizeV
// texture material file.ppm spherical C(3)
// Affects objects declared afterwards with "use material".
void texture(DirectiveContext& c) {
    Material& target = c.draft.material(c.reader.word("material name"));
    const std::filesystem::path file = c.reader.resolve(c.reader.word("texture file"));
    const std::string_view kind = c.reader.word("texture mapping");
    TextureMapping mapping;
    if (kind == "planar") {
        mapping = readPlanarMapping(c.reader);
    } else if (kind == "spherical") {
        mapping = SphericalMapping{.center = c.reader.point("sphere center")};
    } else {
        c.reader.fail("texture mapping must be planar or spherical");
    }
    target.texture = std::make_shared<const Texture>(Texture::fromPpm(file));
    target.mapping = mapping;
}

// emission material r g b   (emitted color; affects objects declared afterwards)
void emission(DirectiveContext& c) {
    Material& target = c.draft.material(c.reader.word("material name"));
    target.ke = c.reader.color("emitted color");
}

} // namespace

Material readMaterial(DirectiveContext& c) {
    const std::string_view first = c.reader.word("material");
    if (first == kUseKeyword) {
        return c.draft.material(c.reader.word("material name"));
    }
    Material m;
    const float kaRed = c.reader.toNumber(first, "ka");
    const float kaGreen = c.reader.number("ka");
    const float kaBlue = c.reader.number("ka");
    m.ka = Color(kaRed, kaGreen, kaBlue);
    m.kd = c.reader.color("kd");
    m.ks = c.reader.color("ks");
    m.shininess = c.reader.number("shininess");
    return m;
}

void addMaterialDirectives(DirectiveTable& table) {
    table.emplace("material", material);
    table.emplace("texture", texture);
    table.emplace("emission", emission);
}

} // namespace cg::io
