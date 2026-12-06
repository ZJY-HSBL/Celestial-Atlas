#include "universe/UniverseSnapshot.hpp"
#include "astronomy/SpiceEphemeris.hpp"
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
using namespace atlas::universe;
namespace {
void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}
template<class Exception, class Fn> void expect(Fn fn) {
    try { fn(); } catch (const Exception&) { return; }
    throw std::runtime_error("Expected rejection was not raised");
}
}
int main() {
    try {
        const UniverseSnapshot snapshot(earthId, 123.0, {
            {moonId,{384400,20,30}}, {sunId,{150000000,100,200}}
        });
        require(snapshot.originId()==earthId && snapshot.epochTdbSeconds()==123.0, "metadata");
        require(snapshot.bodies().size()==3, "origin inserted");
        require(snapshot.relativeKm(moonId,earthId)==atlas::astro::Vec3{384400,20,30}, "Earth to Moon");
        require(snapshot.relativeKm(earthId,moonId)==atlas::astro::Vec3{-384400,-20,-30}, "inverse");
        require(snapshot.relativeKm(sunId,moonId)==atlas::astro::Vec3{149615600,80,170}, "Moon to Sun");
        require(snapshot.relativeKm(moonId,moonId)==atlas::astro::Vec3{0,0,0}, "same body");
        const UniverseSnapshot distant(0, 0, {{earthId,{1e12+0.25,2e12+0.5,3e12+0.75}}});
        const auto p=distant.cameraRelativeRenderUnits(earthId,{1e12,2e12,3e12},1);
        require(p==atlas::astro::Vec3{0.25,0.75,0.5}, "subtract before float conversion and axis mapping");
        require(distant.cameraRelativeRenderUnits(earthId,{1e12,2e12,3e12},0.25)==
                atlas::astro::Vec3{1,3,2}, "scale");
        expect<std::out_of_range>([&]{snapshot.positionKm(999);});
        expect<std::invalid_argument>([&]{snapshot.cameraRelativeRenderUnits(moonId,{0,0,0},0);});
        expect<std::invalid_argument>([&]{snapshot.cameraRelativeRenderUnits(moonId,{0,0,0},-1);});
        expect<std::invalid_argument>([]{UniverseSnapshot x(earthId,0,{{earthId,{0,0,0}}});});
        expect<std::invalid_argument>([]{UniverseSnapshot x(0,0,{{10,{0,0,0}},{10,{1,0,0}}});});
        expect<std::invalid_argument>([]{UniverseSnapshot x(0,std::numeric_limits<double>::quiet_NaN(),{});});
        expect<std::invalid_argument>([]{UniverseSnapshot x(0,0,{{10,{std::numeric_limits<double>::infinity(),0,0}}});});
        atlas::astro::SpiceEphemeris unloaded;
        atlas::astro::GeometricState state;
        state.targetId=42;
        std::string error;
        require(!unloaded.sampleState(301,399,{},state,error) && !error.empty() && state.targetId==42,
                "unloaded provider must fail without mutating output");
        std::cout << "Universe snapshot PASS\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
