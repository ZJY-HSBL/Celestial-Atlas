#include "universe/UniverseSnapshot.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace atlas::universe {
namespace {
bool finite(const astro::Vec3& v) {
    return std::all_of(v.begin(), v.end(), [](double n){return std::isfinite(n);});
}
}
UniverseSnapshot::UniverseSnapshot(int originId, double epochTdbSeconds,
                                   std::vector<BodyPosition> bodies)
    : originId_(originId), epochTdbSeconds_(epochTdbSeconds), bodies_(std::move(bodies)) {
    if (!std::isfinite(epochTdbSeconds_)) throw std::invalid_argument("Invalid TDB epoch");
    bodies_.push_back({originId_, {0,0,0}});
    std::sort(bodies_.begin(), bodies_.end(), [](const auto& a, const auto& b){return a.id < b.id;});
    for (std::size_t i=0; i<bodies_.size(); ++i) {
        if (!finite(bodies_[i].positionKm)) throw std::invalid_argument("Non-finite J2000 position");
        if (i && bodies_[i-1].id == bodies_[i].id) throw std::invalid_argument("Duplicate NAIF body ID");
    }
}
const astro::Vec3& UniverseSnapshot::positionKm(int id) const {
    const auto it = std::lower_bound(bodies_.begin(), bodies_.end(), id,
        [](const auto& body, int key){ return body.id < key; });
    if (it == bodies_.end() || it->id != id) throw std::out_of_range("Body position unavailable");
    return it->positionKm;
}
astro::Vec3 UniverseSnapshot::relativeKm(int target, int observer) const {
    const auto& t = positionKm(target);
    const auto& o = positionKm(observer);
    const astro::Vec3 result{t[0]-o[0], t[1]-o[1], t[2]-o[2]};
    if (!finite(result)) throw std::overflow_error("Relative position overflow");
    return result;
}
astro::Vec3 UniverseSnapshot::cameraRelativeRenderUnits(int target,
    const astro::Vec3& cameraPositionKm, double kmPerUnit) const {
    if (!finite(cameraPositionKm) || !std::isfinite(kmPerUnit) || kmPerUnit <= 0)
        throw std::invalid_argument("Invalid camera position or scale");
    const auto& p = positionKm(target);
    const astro::Vec3 result{(p[0]-cameraPositionKm[0])/kmPerUnit,
                             (p[2]-cameraPositionKm[2])/kmPerUnit,
                             (p[1]-cameraPositionKm[1])/kmPerUnit};
    if (!finite(result)) throw std::overflow_error("Render coordinate overflow");
    return result;
}
} // namespace atlas::universe
