#include "universe/CameraFlight.hpp"
#include <cmath>
#include <stdexcept>
#include <iostream>
using namespace atlas::universe;
int main(){
 try{
  FlightPose a{{1e8,0,0},25000},b{{0,1e8,0},10000};
  auto x=flightPose(a,b,0),y=flightPose(a,b,1),m=flightPose(a,b,0.5);
  if(x.anchorKm!=a.anchorKm||y.anchorKm!=b.anchorKm||x.distanceKm!=a.distanceKm||y.distanceKm!=b.distanceKm||
     std::abs(m.anchorKm[0]-5e7)>1e-5||m.distanceKm<2e8)throw std::runtime_error("flight endpoints/midpoint");
  for(int i=1;i<100;++i){auto p=flightPose(a,b,i/100.0);if(!std::isfinite(p.distanceKm)||p.distanceKm<9999.999)throw std::runtime_error("invalid trajectory");}
  std::cout<<"Camera flight PASS\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
