#pragma once
#include "astronomy/MoonGeometry.hpp"
#include <optional>
namespace atlas::universe {
inline constexpr double auKm=149597870.7;
struct ProjectedPoint {double x,y,depthAu;};
class OrbitCamera {
public:
 double yawDeg=35,pitchDeg=55,distanceAu=90;
 astro::Vec3 focusKm{};
 std::optional<ProjectedPoint> project(const astro::Vec3& pointKm)const noexcept;
 void rotate(double yawDelta,double pitchDelta)noexcept;
 void zoom(double steps)noexcept;
};
}
