#pragma once
#include "astronomy/SpiceEphemeris.hpp"
namespace atlas::universe {
struct BodyTrail{int id;std::vector<astro::Vec3> positionsKm;};
struct EphemerisTrails{
 std::chrono::system_clock::time_point startUtc,endUtc;
 std::vector<BodyTrail> bodies;
};
std::optional<EphemerisTrails> sampleTrails(const astro::SpiceEphemeris& provider,
 std::chrono::system_clock::time_point endUtc,std::span<const int> ids,
 int days,int intervals,std::string& error);
}
