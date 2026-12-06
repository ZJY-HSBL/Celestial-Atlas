#include "astronomy/SpiceEphemeris.hpp"
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <mutex>
#include <string>
#include <utility>
#include <algorithm>
#include <cmath>
#ifndef ATLAS_HAS_CSPICE
#define ATLAS_HAS_CSPICE 0
#endif
#if ATLAS_HAS_CSPICE
#include <SpiceUsr.h>
#endif
namespace atlas::astro {
namespace {
#if ATLAS_HAS_CSPICE
std::mutex& spiceMutex(){static std::mutex mutex;return mutex;}
std::string spiceError(){
 if(!failed_c())return {};
 char message[1841]{};
 getmsg_c("LONG",1840,message);
 reset_c();
 return std::string(message);
}
std::string isoUtc(std::chrono::system_clock::time_point instant){
 using namespace std::chrono;
 auto seconds=floor<std::chrono::seconds>(instant);
 auto day=floor<days>(seconds);
 const year_month_day date{day};
 const hh_mm_ss clock{seconds-day};
 char result[80];
 std::snprintf(result,sizeof(result),"%04d-%02u-%02u %02lld:%02lld:%02lld UTC",
  int(date.year()),unsigned(date.month()),unsigned(date.day()),
  static_cast<long long>(clock.hours().count()),
  static_cast<long long>(clock.minutes().count()),
  static_cast<long long>(clock.seconds().count()));
 return result;
}
#endif
}
SpiceEphemeris::SpiceEphemeris()=default;
SpiceEphemeris::~SpiceEphemeris(){
#if ATLAS_HAS_CSPICE
 std::lock_guard guard(spiceMutex());
 if(ready_)kclear_c();
#endif
}
bool SpiceEphemeris::builtWithSpice(){return ATLAS_HAS_CSPICE!=0;}
bool SpiceEphemeris::loadKernels(const std::string& lsk,const std::string& spk,std::string& error){
 error.clear();
#if ATLAS_HAS_CSPICE
 std::lock_guard guard(spiceMutex());
 if(!std::filesystem::is_regular_file(lsk)||!std::filesystem::is_regular_file(spk)){
  error="SPICE LSK/SPK kernel files do not exist";ready_=false;return false;
 }
 // CSPICE maintains a global kernel pool. Our application deliberately owns
 // it through this single provider instance; do not use SPICE concurrently.
 char action[]="RETURN";
 erract_c("SET",0,action);
 kclear_c();ready_=false;moonOrientationReady_=false;
 furnsh_c(lsk.c_str());
 if(failed_c()){error=spiceError();kclear_c();return false;}
 furnsh_c(spk.c_str());
 if(failed_c()){error=spiceError();kclear_c();return false;}
 ready_=true;moonOrientationReady_=false;return true;
#else
 (void)lsk;(void)spk;
 error="CSPICE is not enabled in this build; ephemerides unavailable";
 return false;
#endif
}
bool SpiceEphemeris::sample(std::chrono::system_clock::time_point utc,
 SolarLunarSample& value,std::string& error)const{
 error.clear();
#if ATLAS_HAS_CSPICE
 std::lock_guard guard(spiceMutex());
 if(!ready_){error="No valid SPICE kernels loaded";return false;}
 double et=0.0;
 const std::string timestamp=isoUtc(utc);
 str2et_c(timestamp.c_str(),&et);
 if(failed_c()){error=spiceError();return false;}
 SpiceDouble sun[6],moon[6],lightTime=0.0;
 // Geometric states at the same epoch. No LT/S aberration correction.
 spkezr_c("SUN",et,"J2000","NONE","EARTH",sun,&lightTime);
 if(failed_c()){error=spiceError();return false;}
 spkezr_c("MOON",et,"J2000","NONE","EARTH",moon,&lightTime);
 if(failed_c()){error=spiceError();return false;}
 SolarLunarSample computed;
 computed.ephemerisTimeTdbSeconds=et;
 for(int i=0;i<3;++i){computed.earthToSunJ2000Km[i]=sun[i];computed.earthToMoonJ2000Km[i]=moon[i];}
 try{computed.lunar=computeMoonGeometry(computed.earthToSunJ2000Km,computed.earthToMoonJ2000Km);}
 catch(const std::exception& ex){error=ex.what();return false;}
 value=computed;return true;
#else
 (void)utc;(void)value;
 error="CSPICE is not enabled in this build; lunar ephemeris unavailable";
 return false;
#endif
}
bool SpiceEphemeris::sampleState(int targetId,int observerId,std::chrono::system_clock::time_point utc,
 GeometricState& value,std::string& error) const {
 error.clear();
#if ATLAS_HAS_CSPICE
 std::lock_guard guard(spiceMutex());
 if(!ready_){error="No valid SPICE kernels loaded";return false;}
 SpiceDouble et=0, state[6]{}, lt=0;
 const auto stamp=isoUtc(utc);
 str2et_c(stamp.c_str(),&et);
 if(failed_c()){error=spiceError();return false;}
 spkez_c(targetId,et,"J2000","NONE",observerId,state,&lt);
 if(failed_c()){error=spiceError();return false;}
 if(!std::isfinite(et)||!std::all_of(state,state+6,[](double n){return std::isfinite(n);})){
  error="Non-finite geometric SPICE state";return false;
 }
 GeometricState result;
 result.targetId=targetId;result.observerId=observerId;result.epochTdbSeconds=et;
 for(int i=0;i<3;++i){result.positionKm[i]=state[i];result.velocityKmPerSecond[i]=state[i+3];}
 value=result;return true;
#else
 (void)targetId;(void)observerId;(void)utc;(void)value;
 error="CSPICE not enabled; geometric J2000 state unavailable";return false;
#endif
}
std::optional<universe::UniverseSnapshot> SpiceEphemeris::sampleSnapshot(int originId,
 std::span<const int> targets,std::chrono::system_clock::time_point utc,std::string& error) const {
 error.clear();
#if ATLAS_HAS_CSPICE
 std::lock_guard guard(spiceMutex());
 if(!ready_){error="No valid SPICE kernels loaded";return std::nullopt;}
 SpiceDouble et=0;
 const auto stamp=isoUtc(utc);
 str2et_c(stamp.c_str(),&et);
 if(failed_c()){error=spiceError();return std::nullopt;}
 std::vector<universe::BodyPosition> positions;
 positions.reserve(targets.size());
 for(const int id:targets){
  if(id==originId){error="Snapshot targets must exclude the origin";return std::nullopt;}
  SpiceDouble state[6]{},lt=0;
  spkez_c(id,et,"J2000","NONE",originId,state,&lt);
  if(failed_c()){error=spiceError();return std::nullopt;}
  positions.push_back({id,{state[0],state[1],state[2]}});
 }
 try {return universe::UniverseSnapshot(originId,et,std::move(positions));}
 catch(const std::exception& e){error=e.what();return std::nullopt;}
#else
 (void)originId;(void)targets;(void)utc;
 error="CSPICE not enabled; solar-system snapshot unavailable";return std::nullopt;
#endif
}
bool SpiceEphemeris::loadPlanetConstants(const std::string& path,std::string& error){
 error.clear();
#if ATLAS_HAS_CSPICE
 std::lock_guard guard(spiceMutex());
 if(!ready_||!std::filesystem::is_regular_file(path)){error="Planetary PCK unavailable";return false;}
 furnsh_c(path.c_str());if(failed_c()){error=spiceError();return false;}return true;
#else
 (void)path;error="CSPICE unavailable";return false;
#endif
}
bool SpiceEphemeris::sampleBodyRotation(const std::string& frame,std::chrono::system_clock::time_point utc,
 std::array<double,9>& rotation,std::string& error)const{
 error.clear();
#if ATLAS_HAS_CSPICE
 std::lock_guard guard(spiceMutex());
 if(!ready_){error="SPICE unavailable";return false;}
 SpiceDouble et=0,r[3][3];const auto stamp=isoUtc(utc);
 str2et_c(stamp.c_str(),&et);if(failed_c()){error=spiceError();return false;}
 pxform_c(frame.c_str(),"J2000",et,r);if(failed_c()){error=spiceError();return false;}
 std::array<double,9> result{};
 for(int i=0;i<3;++i)for(int j=0;j<3;++j)result[3*i+j]=r[i][j];
 rotation=result;return true;
#else
 (void)frame;(void)utc;(void)rotation;error="CSPICE unavailable";return false;
#endif
}
bool SpiceEphemeris::loadMoonOrientation(const std::string& frameKernel,const std::string& lunarPck,
 std::string& error){
 error.clear();
#if ATLAS_HAS_CSPICE
 std::lock_guard guard(spiceMutex());
 if(!ready_){error="Load a valid NAIF LSK and JPL SPK first";return false;}
 if(!std::filesystem::is_regular_file(frameKernel)||!std::filesystem::is_regular_file(lunarPck)){
  error="Required lunar MOON_ME frame and binary PCK files are missing";return false;
 }
 moonOrientationReady_=false;
 furnsh_c(frameKernel.c_str());
 if(failed_c()){error=spiceError();return false;}
 furnsh_c(lunarPck.c_str());
 if(failed_c()){error=spiceError();return false;}
 // Fail closed if a valid MOON_ME transform is not obtainable at J2000 epoch.
 // Runtime time coverage is separately validated on each sample.
 SpiceDouble rot[3][3];
 pxform_c("J2000","MOON_ME",0.0,rot);
 if(failed_c()){error=spiceError();return false;}
 moonOrientationReady_=true;
 return true;
#else
 (void)frameKernel;(void)lunarPck;
 error="CSPICE not enabled; lunar body-fixed orientation is unavailable";
 return false;
#endif
}
bool SpiceEphemeris::sampleMoonBodyFrame(std::chrono::system_clock::time_point utc,
 LunarBodyFrame& value,std::string& error)const{
 error.clear();
#if ATLAS_HAS_CSPICE
 std::lock_guard guard(spiceMutex());
 if(!ready_||!moonOrientationReady_){
  error="Precise MOON_ME orientation unavailable; load FK and binary lunar PCK";
  return false;
 }
 const auto timeString=isoUtc(utc);
 SpiceDouble et=0.0;
 str2et_c(timeString.c_str(),&et);
 if(failed_c()){error=spiceError();return false;}
 SpiceDouble sunState[6],earthState[6],lt=0,rot[3][3];
 spkezr_c("SUN",et,"J2000","NONE","MOON",sunState,&lt);
 if(failed_c()){error=spiceError();return false;}
 spkezr_c("EARTH",et,"J2000","NONE","MOON",earthState,&lt);
 if(failed_c()){error=spiceError();return false;}
 pxform_c("J2000","MOON_ME",et,rot);
 if(failed_c()){error=spiceError();return false;}
 const auto transform=[&](const SpiceDouble state[6]){
  Vec3 direction{};
  for(int row=0;row<3;++row){
   for(int col=0;col<3;++col)direction[row]+=rot[row][col]*state[col];
  }
  const double norm=std::hypot(direction[0],direction[1],direction[2]);
  if(!(norm>0.0&&std::isfinite(norm)))return Vec3{};
  for(auto& coordinate:direction)coordinate/=norm;
  return direction;
 };
 LunarBodyFrame result;
 result.moonToEarthMe=transform(earthState);
 result.moonToSunMe=transform(sunState);
 SpiceDouble lunarRotation[3][3];
 pxform_c("MOON_ME","J2000",et,lunarRotation);
 if(failed_c()){error=spiceError();return false;}
 for(int row=0;row<3;++row)
  for(int col=0;col<3;++col)
   result.meToJ2000[row*3+col]=lunarRotation[row][col];
 auto angles=[](const Vec3& direction){
  constexpr double radToDeg=180.0/3.14159265358979323846;
  return std::pair{std::atan2(direction[1],direction[0])*radToDeg,
   std::asin(std::clamp(direction[2],-1.0,1.0))*radToDeg};
 };
 const auto earth=angles(result.moonToEarthMe);
 const auto sun=angles(result.moonToSunMe);
 result.subEarthLongitudeDeg=earth.first;
 result.subEarthLatitudeDeg=earth.second;
 result.subSolarLongitudeDeg=sun.first;
 result.subSolarLatitudeDeg=sun.second;
 result.ephemerisTimeTdbSeconds=et;
 if(!std::isfinite(result.subEarthLongitudeDeg)||!std::isfinite(result.subSolarLongitudeDeg)){
  error="Non-finite MOON_ME lunar orientation";return false;
 }
 value=result;
 return true;
#else
 (void)utc;(void)value;
 error="CSPICE not enabled; lunar orientation unavailable";
 return false;
#endif
}
} // namespace atlas::astro
