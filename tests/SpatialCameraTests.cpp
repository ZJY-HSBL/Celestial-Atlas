#include "universe/SpatialCamera.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace atlas::universe;
void require(bool b,const char* s){if(!b)throw std::runtime_error(s);}
int main(){
 try{
  SpatialCamera c;c.yawDeg=0;c.pitchDeg=0;c.distanceKm=10000;c.anchorKm={1e12,2e12,3e12};
  const auto center=c.viewPosition(c.anchorKm);
  require(center==atlas::astro::Vec3{0,0,-1},"anchor view");
  auto p=c.viewPosition({1e12,2e12+1,3e12+2});
  require(std::abs(p[0]-0.0001)<1e-12&&std::abs(p[1]-0.0002)<1e-12,"precision and axes");
  c.rotate(30,30);auto b=c.basis();
  for(int i=0;i<3;++i)for(int j=0;j<3;++j){double d=0;for(int k=0;k<3;++k)d+=b[i][k]*b[j][k];
   require(std::abs(d-(i==j?1:0))<1e-12,"orthonormal view basis");}
  c.zoom(1000,7000);require(c.distanceKm==7000,"surface bound");
  c.zoom(-1000,7000);require(c.distanceKm<=6e10,"max distance");
  std::cout<<"Spatial camera PASS\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
