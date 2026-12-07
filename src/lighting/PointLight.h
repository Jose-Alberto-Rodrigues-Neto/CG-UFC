#pragma once

#include "lighting/Light.h"

namespace cg {

/// A light at a position in space whose intensity may fade with distance. Base of the point
/// light and the spotlight.
class PositionalLight : public Light {
public:
    [[nodiscard]] const Point3f& position() const { return position_; }
    [[nodiscard]] const Color& intensity() const { return intensity_; }

    Attenuation attenuation;

protected:
    PositionalLight(const Point3f& position, const Color& intensity)
        : position_(position), intensity_(intensity) {}

    /// Direction and distance from `p` to the light; the intensity is left for the subclass.
    [[nodiscard]] LightSample directionFrom(const Point3f& p) const {
        const Vec3f toLight = position_ - p;
        const float distance = toLight.length();
        return {toLight / distance, distance, Color::black()};
    }

private:
    Point3f position_;
    Color intensity_;
};

/// Point light: radiates equally in all directions.
class PointLight final : public PositionalLight {
public:
    PointLight(const Point3f& position, const Color& intensity)
        : PositionalLight(position, intensity) {}

    [[nodiscard]] std::optional<LightSample> illuminate(const Point3f& p) const override {
        LightSample sample = directionFrom(p);
        sample.intensity = intensity() * attenuation.factor(sample.distance);
        return sample;
    }
    [[nodiscard]] std::string_view kindName() const override { return "point"; }
};

} // namespace cg
