#include <memory>

#include "io/Directives.h"
#include "lighting/DirectionalLight.h"
#include "lighting/PointLight.h"
#include "lighting/SpotLight.h"

namespace cg::io {
namespace {

// light position(3) intensity(3)
void pointLight(DirectiveContext& c) {
    const Point3f position = c.reader.point("light position");
    const Color intensity = c.reader.color("light intensity");
    c.draft.lights.push_back(std::make_unique<PointLight>(position, intensity));
}

// spotlight position(3) axis(3) cutoff_degrees exponent intensity(3)
void spotLight(DirectiveContext& c) {
    const Point3f position = c.reader.point("spotlight position");
    const Vec3f axis = c.reader.vector("spotlight axis");
    const Degrees cutoff{c.reader.number("spotlight cutoff")};
    const float exponent = c.reader.number("spotlight exponent");
    const Color intensity = c.reader.color("spotlight intensity");
    c.draft.lights.push_back(
        std::make_unique<SpotLight>(position, axis, cutoff, exponent, intensity));
}

// dirlight travel_direction(3) intensity(3)
void directionalLight(DirectiveContext& c) {
    const Vec3f direction = c.reader.vector("light direction");
    const Color intensity = c.reader.color("light intensity");
    c.draft.lights.push_back(std::make_unique<DirectionalLight>(direction, intensity));
}

// attenuation a b c   ->  1 / (a + b d + c d^2) on the last point light or spotlight
void attenuation(DirectiveContext& c) {
    Attenuation a;
    a.constant = c.reader.number("constant attenuation");
    a.linear = c.reader.number("linear attenuation");
    a.quadratic = c.reader.number("quadratic attenuation");
    if (a.constant < 0 || a.linear < 0 || a.quadratic < 0 ||
        a.constant + a.linear + a.quadratic <= 0) {
        c.reader.fail("attenuation coefficients must be >= 0 and not all zero");
    }
    if (c.draft.lights.empty()) {
        c.reader.fail("attenuation before any light");
    }
    auto* positional = dynamic_cast<PositionalLight*>(c.draft.lights.back().get());
    if (positional == nullptr) {
        c.reader.fail("attenuation does not apply to a directional light");
    }
    positional->attenuation = a;
}

} // namespace

void addLightDirectives(DirectiveTable& table) {
    table.emplace("light", pointLight);
    table.emplace("spotlight", spotLight);
    table.emplace("dirlight", directionalLight);
    table.emplace("attenuation", attenuation);
}

} // namespace cg::io
