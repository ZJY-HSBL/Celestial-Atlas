#pragma once
#include "universe/SpatialCamera.hpp"
namespace atlas::universe {
struct FlightPose {astro::Vec3 anchorKm;double distanceKm;};
// Retreat, translate, approach. Visual camera navigation, not physical flight.
FlightPose flightPose(const FlightPose& from,const FlightPose& to,double progress);
}
