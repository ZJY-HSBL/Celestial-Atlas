#include "universe/BodyCatalog.hpp"
#include <array>
#include <algorithm>
namespace atlas::universe {
namespace {
constexpr std::array<CelestialBody,10> catalog{{
 {10,10,"Sun","太阳",BodyKind::Star},
 {1,10,"Mercury barycenter","水星系统质心",BodyKind::PlanetSystemBarycenter},
 {2,10,"Venus barycenter","金星系统质心",BodyKind::PlanetSystemBarycenter},
 {399,10,"Earth","地球中心",BodyKind::PlanetCenter},
 {301,399,"Moon","月球中心",BodyKind::NaturalSatellite},
 {4,10,"Mars barycenter","火星系统质心",BodyKind::PlanetSystemBarycenter},
 {5,10,"Jupiter barycenter","木星系统质心",BodyKind::PlanetSystemBarycenter},
 {6,10,"Saturn barycenter","土星系统质心",BodyKind::PlanetSystemBarycenter},
 {7,10,"Uranus barycenter","天王星系统质心",BodyKind::PlanetSystemBarycenter},
 {8,10,"Neptune barycenter","海王星系统质心",BodyKind::PlanetSystemBarycenter}
}};
}
std::span<const CelestialBody> solarSystemCatalog() noexcept {return catalog;}
const CelestialBody* findBody(int id) noexcept {
 const auto it=std::find_if(catalog.begin(),catalog.end(),[id](const auto& b){return b.id==id;});
 return it==catalog.end()?nullptr:&*it;
}
std::vector<int> solarSystemTargetIds() {
 std::vector<int> result;
 for(const auto& b:catalog)if(b.id!=10)result.push_back(b.id);
 return result;
}
}
