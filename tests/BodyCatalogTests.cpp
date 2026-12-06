#include "universe/BodyCatalog.hpp"
#include "astronomy/SpiceEphemeris.hpp"
#include <set>
#include <iostream>
#include <stdexcept>
using namespace atlas::universe;
int main(){
 try{
  const auto bodies=solarSystemCatalog();
  if(bodies.size()!=10||solarSystemTargetIds().size()!=9)throw std::runtime_error("catalog count");
  std::set<int> ids;
  for(const auto& b:bodies){
   if(!ids.insert(b.id).second||!findBody(b.parentId)||b.englishName.empty()||b.chineseName.empty())
    throw std::runtime_error("invalid body hierarchy");
  }
  if(findBody(301)->parentId!=399||findBody(399)->kind!=BodyKind::PlanetCenter||
     findBody(5)->kind!=BodyKind::PlanetSystemBarycenter||findBody(599))
   throw std::runtime_error("body center and barycenter must be distinct");
  atlas::astro::SpiceEphemeris unloaded;
  std::string error;
  auto targets=solarSystemTargetIds();
  if(unloaded.sampleSnapshot(10,targets,{},error)||error.empty())throw std::runtime_error("missing kernel failure");
  std::cout<<"Body catalog PASS\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
