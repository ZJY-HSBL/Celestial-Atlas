#include "universe/EphemerisTrails.hpp"
namespace atlas::universe {
std::optional<EphemerisTrails> sampleTrails(const astro::SpiceEphemeris& provider,
 std::chrono::system_clock::time_point endUtc,std::span<const int> ids,
 int days,int intervals,std::string& error){
 using namespace std::chrono;
 error.clear();
 if(days<1||days>3650||intervals<2||intervals>512||ids.empty()){
  error="Invalid trail interval or target set";return std::nullopt;
 }
 const auto end=floor<seconds>(endUtc);
 const auto span=seconds{static_cast<long long>(days)*86400};
 const auto start=end-span;
 EphemerisTrails result{start,end,{}};
 for(int id:ids){result.bodies.push_back({id,{}});result.bodies.back().positionsKm.reserve(intervals+1);}
 for(int i=0;i<=intervals;++i){
  const auto snapshot=provider.sampleSnapshot(sunId,ids,start+span*i/intervals,error);
  if(!snapshot)return std::nullopt;
  for(auto& trail:result.bodies)trail.positionsKm.push_back(snapshot->positionKm(trail.id));
 }
 return result;
}
}
