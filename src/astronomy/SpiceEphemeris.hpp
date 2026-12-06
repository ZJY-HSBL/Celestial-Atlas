#pragma once
#include "astronomy/MoonGeometry.hpp"
#include "universe/UniverseSnapshot.hpp"
#include <optional>
#include <span>
#include <chrono>
#include <string>
namespace atlas::astro {
// Orthogonal Moon_ME body frame directions at a chosen ET/TDB instant.
struct LunarBodyFrame {
 Vec3 moonToEarthMe{}; // SPICE axes +X 0E, +Y 90E, +Z north
 Vec3 moonToSunMe{};
 // 3x3 row-major MOON_ME -> J2000 rotation matrix from official lunar PCK/FK.
 std::array<double,9> meToJ2000{};
 double subEarthLongitudeDeg=0.0;
 double subEarthLatitudeDeg=0.0;
 double subSolarLongitudeDeg=0.0;
 double subSolarLatitudeDeg=0.0;
 double ephemerisTimeTdbSeconds=0.0;
};
struct SolarLunarSample {
 MoonGeometry lunar;
 Vec3 earthToSunJ2000Km{};
 Vec3 earthToMoonJ2000Km{};
 double ephemerisTimeTdbSeconds=0.0;
};
// A geometric J2000 target relative to an observer (NAIF IDs), km and km/s.
struct GeometricState {
 int targetId=0;
 int observerId=0;
 Vec3 positionKm{};
 Vec3 velocityKmPerSecond{};
 double epochTdbSeconds=0.0;
};
// Only reports real JPL SPK samples when built with ATLAS_ENABLE_CSPICE and
// after valid user-provided LSK/SPK kernels are explicitly loaded.
class SpiceEphemeris final {
public:
 SpiceEphemeris();
 ~SpiceEphemeris();
 SpiceEphemeris(const SpiceEphemeris&)=delete;
 SpiceEphemeris& operator=(const SpiceEphemeris&)=delete;
 static bool builtWithSpice();
 bool loadKernels(const std::string& lsk,const std::string& spk,std::string& error);
 bool sample(std::chrono::system_clock::time_point utc,SolarLunarSample& value,std::string& error) const;
 // Returns false without changing value if kernels or the requested state are unavailable.
 bool sampleState(int targetId,int observerId,std::chrono::system_clock::time_point utc,
                  GeometricState& value,std::string& error) const;
 // All targets share one locked kernel pool, origin and epoch. Failure returns no snapshot.
 std::optional<universe::UniverseSnapshot> sampleSnapshot(int originId,std::span<const int> targets,
     std::chrono::system_clock::time_point utc,std::string& error) const;
 bool loadPlanetConstants(const std::string& path,std::string& error);
 bool sampleBodyRotation(const std::string& frame,std::chrono::system_clock::time_point utc,
                         std::array<double,9>& rotation,std::string& error)const;
 bool loadMoonOrientation(const std::string& frameKernel,const std::string& lunarPck,std::string& error);
 bool sampleMoonBodyFrame(std::chrono::system_clock::time_point utc,LunarBodyFrame& value,std::string& error) const;
 bool lunarOrientationReady()const{return moonOrientationReady_;}
 bool ready()const{return ready_;}
private:
 bool ready_=false;
 bool moonOrientationReady_=false;
};
} // namespace atlas::astro
