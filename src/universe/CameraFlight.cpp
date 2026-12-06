#include "universe/CameraFlight.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace atlas::universe {
FlightPose flightPose(const FlightPose& from,const FlightPose& to,double progress){
 if(!(std::isfinite(progress)&&std::isfinite(from.distanceKm)&&from.distanceKm>0&&
      std::isfinite(to.distanceKm)&&to.distanceKm>0))throw std::invalid_argument("invalid flight");
 for(int i=0;i<3;++i)if(!std::isfinite(from.anchorKm[i])||!std::isfinite(to.anchorKm[i]))throw std::invalid_argument("invalid anchor");
 const double t=std::clamp(progress,0.0,1.0);
 if(t==0)return from;
 if(t==1)return to;
 const double separation=std::hypot(to.anchorKm[0]-from.anchorKm[0],to.anchorKm[1]-from.anchorKm[1],to.anchorKm[2]-from.anchorKm[2]);
 const double cruise=std::max({from.distanceKm,to.distanceKm,separation*1.6});
 auto smooth=[](double u){return u*u*(3-2*u);};
 auto logMix=[](double a,double b,double u){return std::exp(std::lerp(std::log(a),std::log(b),u));};
 if(t<0.3)return {from.anchorKm,logMix(from.distanceKm,cruise,smooth(t/0.3))};
 if(t>0.7)return {to.anchorKm,logMix(cruise,to.distanceKm,smooth((t-0.7)/0.3))};
 const double u=smooth((t-0.3)/0.4);
 astro::Vec3 anchor{};for(int i=0;i<3;++i)anchor[i]=std::lerp(from.anchorKm[i],to.anchorKm[i],u);
 return {anchor,cruise};
}
}
