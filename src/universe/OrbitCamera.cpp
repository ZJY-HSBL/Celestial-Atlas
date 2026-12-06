#include "universe/OrbitCamera.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>
namespace atlas::universe {
namespace {
double dot(const astro::Vec3& a,const astro::Vec3& b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
}
std::optional<ProjectedPoint> OrbitCamera::project(const astro::Vec3& p)const noexcept{
 if(!(std::isfinite(distanceAu)&&distanceAu>0))return std::nullopt;
 constexpr double rad=std::numbers::pi/180.0;
 const double a=yawDeg*rad,b=pitchDeg*rad;
 const astro::Vec3 eye{std::cos(b)*std::cos(a),std::cos(b)*std::sin(a),std::sin(b)};
 const astro::Vec3 right{-std::sin(a),std::cos(a),0};
 const astro::Vec3 up{-std::sin(b)*std::cos(a),-std::sin(b)*std::sin(a),std::cos(b)};
 const astro::Vec3 v{(p[0]-focusKm[0])/auKm,(p[1]-focusKm[1])/auKm,(p[2]-focusKm[2])/auKm};
 const double d=distanceAu-dot(v,eye);
 if(!(d>std::max(1e-10,distanceAu*1e-5)&&std::isfinite(d)))return std::nullopt;
 constexpr double focal=2.414213562373095;
 const double x=focal*dot(v,right)/d,y=focal*dot(v,up)/d;
 if(!std::isfinite(x)||!std::isfinite(y))return std::nullopt;
 return ProjectedPoint{x,y,d};
}
void OrbitCamera::rotate(double a,double b)noexcept{
 if(!std::isfinite(a)||!std::isfinite(b))return;
 yawDeg=std::remainder(yawDeg+std::remainder(a,360.0),360.0);
 pitchDeg=std::clamp(pitchDeg+b,-89.0,89.0);
}
void OrbitCamera::zoom(double steps)noexcept{
 if(!std::isfinite(steps))return;
 distanceAu=std::clamp(distanceAu*std::exp(-0.17*std::clamp(steps,-100.0,100.0)),0.00005,300.0);
}
}
