#pragma once

#include <variant>

#include "math/Angle.h"
#include "math/Vec3.h"

namespace cg {

/// Rays leave the eye and pass through the window point on the plane z_c = -d.
struct PerspectiveProjection {};

/// Rays are parallel to -k and pass through the window point; they start on the near plane
/// z_c = -d.
struct OrthographicProjection {};

/// Oblique parallel projection (section 5.8). The projectors make the angle beta with the
/// projection plane and point along alpha within it; in camera coordinates their direction is
/// `D = (-L cos(alpha), -L sin(alpha), -1)` with `L = 1 / tan(beta)`. A point at depth p appears
/// shifted by `L (p - p0)` along alpha, where p0 = |Eye - At| (the plane through At stays put).
class ObliqueProjection {
public:
    /// Throws std::invalid_argument when beta is not in (0, 90) degrees.
    ObliqueProjection(Degrees beta, Degrees alpha);

    /// Cavalier projection: beta = 45 degrees, depths keep their length (L = 1).
    [[nodiscard]] static ObliqueProjection cavalier(Degrees alpha);
    /// Cabinet projection: tan(beta) = 2, depths are halved (L = 1/2).
    [[nodiscard]] static ObliqueProjection cabinet(Degrees alpha);

    [[nodiscard]] static Degrees cavalierBeta();
    [[nodiscard]] static Degrees cabinetBeta();

    [[nodiscard]] Degrees beta() const { return beta_; }
    [[nodiscard]] Degrees alpha() const { return alpha_; }
    /// Projector direction D in camera coordinates.
    [[nodiscard]] const Vec3f& direction() const { return direction_; }

private:
    Degrees beta_;
    Degrees alpha_;
    Vec3f direction_;
};

using Projection = std::variant<PerspectiveProjection, OrthographicProjection, ObliqueProjection>;

} // namespace cg
