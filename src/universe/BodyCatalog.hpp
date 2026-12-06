#pragma once
#include <span>
#include <string_view>
#include <vector>
namespace atlas::universe {
enum class BodyKind { Star, PlanetCenter, PlanetSystemBarycenter, NaturalSatellite };
struct CelestialBody {
 int id;
 int parentId;
 std::string_view englishName;
 std::string_view chineseName;
 BodyKind kind;
};
// Navigation hierarchy, not an assertion of orbital dynamics. All IDs are NAIF IDs.
std::span<const CelestialBody> solarSystemCatalog() noexcept;
const CelestialBody* findBody(int id) noexcept;
std::vector<int> solarSystemTargetIds();
}
