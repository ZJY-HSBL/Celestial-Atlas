#include "universe/SpatialCamera.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>
namespace atlas::universe {
namespace {
double dot(const astro::Vec3& a,const astro::Vec3& b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
}
std::array<astro::Vec3,3> SpatialCamera::basis() const{
 constexpr auto rad=std::numbers::pi/180.0;
 const double a=yawDeg*rad,b=pitchDeg*rad;
 return {{{-std::sin(a),std::cos(a),0},
          {-std::sin(b)*std::cos(a),-std::sin(b)*std::sin(a),std::cos(b)},
          {std::cos(b)*std::cos(a),std::cos(b)*std::sin(a),std::sin(b)}}};
}
astro::Vec3 SpatialCamera::viewDirection(const astro::Vec3& v)const{
 const auto b=basis();return {dot(b[0],v),dot(b[1],v),dot(b[2],v)};
}
astro::Vec3 SpatialCamera::viewPosition(const astro::Vec3& p)const{
 if(!(std::isfinite(distanceKm)&&distanceKm>0))throw std::invalid_argument("invalid camera distance");
 const astro::Vec3 offset{(p[0]-anchorKm[0])/distanceKm,(p[1]-anchorKm[1])/distanceKm,(p[2]-anchorKm[2])/distanceKm};
 auto v=viewDirection(offset);v[2]-=1;return v;
}
void SpatialCamera::rotate(double a,double b){
 if(!std::isfinite(a)||!std::isfinite(b))return;
 yawDeg=std::remainder(yawDeg+std::remainder(a,360.0),360.0);
 pitchDeg=std::clamp(pitchDeg+b,-89.0,89.0);
}
void SpatialCamera::zoom(double steps,double minimumKm){
 if(!std::isfinite(steps)||!std::isfinite(minimumKm)||minimumKm<=0)return;
 distanceKm=std::clamp(distanceKm*std::exp(-0.18*std::clamp(steps,-100.0,100.0)),minimumKm,6e10);
}
}
