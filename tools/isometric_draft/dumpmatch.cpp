#include "core/MatchSetup.hpp"
#include "core/WorldRules.hpp"
#include <cstdio>
#include <set>
#include <string>
using namespace gm;
int main(){ std::set<std::uint64_t> seen;
 for(int h=0;h<4;++h){ MatchOptions o; o.mGalaxySeed=20261227U; o.mHomeworldType=static_cast<PlanetType>(h); WorldRules r; WorldState w; std::string e; if(!r.initializeMatch(w,createMatchSetup(o),e)){puts(e.c_str());return 1;}
  for(const Planet&p:w.mGalaxy.planets()){ const PlanetMap&m=w.mPlanetMaps.at(p.mId); std::uint64_t k=1469598103934665603ULL; auto add=[&](std::uint64_t v){k=(k^v)*1099511628211ULL;}; add((int)p.mType);add(m.mSize); for(int y=0;y<m.mSize;++y)for(int x=0;x<m.mSize;++x)add(m.at(x,y).mSurfaceTileIndex);
   if(!seen.insert(k).second)continue; printf("P %016llx %d %d %zu",(unsigned long long)k,(int)p.mType,m.mSize,m.mSites.size()); for(auto&s:m.mSites)printf(" %d %d",s.mTileX,s.mTileY); puts(""); for(int y=0;y<m.mSize;++y){for(int x=0;x<m.mSize;++x)printf("%d ",m.at(x,y).mSurfaceTileIndex);puts("");}}}}
