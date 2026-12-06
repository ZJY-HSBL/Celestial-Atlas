#pragma once
#include "astronomy/MoonGeometry.hpp"
#include <array>
namespace atlas::universe {
// Independent double-precision camera. The view basis is right-handed J2000.
// Camera distances and positions are in km; normalized view units use distanceKm.
class SpatialCamera {
public:
 double yawDeg=35, pitchDeg=22, distanceKm=25000;
 astro::Vec3 anchorKm{};
 std::array<astro::Vec3,3> basis() const;
 astro::Vec3 viewPosition(const astro::Vec3& worldKm) const;
 astro::Vec3 viewDirection(const astro::Vec3& worldDirection) const;
 void rotate(double yaw,double pitch);
 void zoom(double steps,double minimumKm);
};
}
