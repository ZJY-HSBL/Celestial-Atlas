#include "universe/OrbitCamera.hpp"
#include "universe/EphemerisTrails.hpp"
#include <iostream>
#include <stdexcept>
using namespace atlas::universe;
void require(bool b,const char* s){if(!b)throw std::runtime_error(s);}
int main(){
 try{
  OrbitCamera c;c.yawDeg=0;c.pitchDeg=0;c.distanceAu=10;
  auto center=c.project({0,0,0}),right=c.project({0,auKm,0}),up=c.project({0,0,auKm});
  require(center&&center->x==0&&center->y==0&&center->depthAu==10,"focus");
  require(right&&right->x>0&&right->y==0&&up&&up->y>0,"axes");
  auto near=c.project({5*auKm,auKm,0});
  require(near&&near->x>right->x,"perspective");
  require(!c.project({11*auKm,0,0}),"behind camera");
  c.focusKm={1e12,2e12,3e12};auto offset=c.project({1e12,2e12+1000,3e12});
  require(offset&&offset->x>0,"double precision");
  c.rotate(720,1000);require(c.pitchDeg==89,"pitch clamp");
  c.zoom(1000);require(c.distanceAu>=0.00005,"zoom clamp");
  atlas::astro::SpiceEphemeris unloaded;std::string error;const int ids[]={399};
  require(!sampleTrails(unloaded,{},ids,30,16,error)&&!error.empty(),"missing kernels");
  require(!sampleTrails(unloaded,{},ids,0,16,error)&&!error.empty(),"invalid interval");
  std::cout<<"Orbit camera PASS\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
