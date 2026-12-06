#pragma once
#include "astronomy/MoonGeometry.hpp"
#include <vector>

namespace atlas::universe {
// All positions use geometric J2000, km, at one common TDB epoch.
// Body IDs are NAIF identifiers; no fabricated position for an unknown body.
inline constexpr int sunId = 10;
inline constexpr int earthId = 399;
inline constexpr int moonId = 301;

struct BodyPosition {
    int id;
    astro::Vec3 positionKm;
};

class UniverseSnapshot final {
public:
    // Origin is implicitly present at (0,0,0); do not include it in bodies.
    UniverseSnapshot(int originId, double epochTdbSeconds,
                     std::vector<BodyPosition> bodies);
    int originId() const noexcept { return originId_; }
    double epochTdbSeconds() const noexcept { return epochTdbSeconds_; }
    const std::vector<BodyPosition>& bodies() const noexcept { return bodies_; }
    const astro::Vec3& positionKm(int id) const;
    astro::Vec3 relativeKm(int target, int observer) const;
    // Subtract the double-precision camera location BEFORE conversion to GPU float.
    // Render axes: (J2000 X, J2000 Z, J2000 Y); unit size must be positive.
    astro::Vec3 cameraRelativeRenderUnits(int target,
        const astro::Vec3& cameraPositionKm, double kmPerUnit) const;
private:
    int originId_;
    double epochTdbSeconds_;
    std::vector<BodyPosition> bodies_;
};
} // namespace atlas::universe
