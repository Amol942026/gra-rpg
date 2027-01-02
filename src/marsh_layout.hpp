#pragma once
namespace marsh {
inline constexpr V Arrival{17,118},Portal{15,119},Guardian{114,27};
inline constexpr V Village{74,76},Ferry{44,100},Reedbed{28,54},Isle{61,23},Mill{109,100},Peat{70,128};
inline constexpr V CausewayLantern{32.25f,46.f},MillSluice{110.75f,91.f};
// Mana on the way to the belfry, health at the reedbed clearing.
inline constexpr std::array<V,FountainCount> Fountains={{{103,38},{31,58}}};
inline bool nearFountain(V p,float padding=0){for(V f:Fountains)if(distance(p,f)<FountainRadius+padding)return true;return false;}
struct Route{V a,b;};
inline constexpr Route Routes[]={{Arrival,Ferry},{Ferry,Village},{Village,{92,52}},{{92,52},Guardian},{Ferry,Reedbed},{Reedbed,Isle},{Isle,Guardian},{Village,Mill},{Mill,Peat},{Peat,Arrival}};
struct Pool{V center,extent;};
inline constexpr Pool Pools[]={{{30,84},{16,13}},{{51,73},{12,22}},{{58,47},{22,10}},{{92,34},{17,12}},{{88,94},{17,12}},{{42,124},{15,8}},{{118,61},{16,21}},{{16,22},{10,15}},{{113,122},{15,8}},
 {{40,108},{8,7}},{{81,79},{7,6}},{{115,98},{6.5f,8.5f}},{{22,124},{5,6}},{{121,26},{6,7}}};
inline V roadOffset(V p,const Route& route){
 const V d=route.b-route.a,v=p-route.a;
 const float t=std::clamp((v.x*d.x+v.y*d.y)/(d.x*d.x+d.y*d.y),0.f,1.f);
 return v-d*t;
}
// Every point belongs to a two-tile square. Only a road within two
// half-diagonals of the nearest one at the center can win inside it.
// For pools the original six-tile cutoff still applies at the point.
struct ShoreIndex {
 static_assert(std::size(Routes)<=255&&std::size(Pools)<=255);
 static constexpr int Side=(MapSize+1)/2;
 struct Nearby {
  unsigned char roads[std::size(Routes)],pools[std::size(Pools)];
  unsigned char roadCount=0,poolCount=0;
 };
 std::array<Nearby,Side*Side> cells{};
 ShoreIndex(){
  for(int y=0;y<Side;y++)for(int x=0;x<Side;x++){
   auto& cell=cells[y*Side+x];
   const V center{2*x+1.f,2*y+1.f};
   float best=1e6f;
   float gap[std::size(Routes)];
   for(size_t i=0;i<std::size(Routes);i++){
    gap[i]=length(roadOffset(center,Routes[i]));
    best=std::min(best,gap[i]);
   }
   for(size_t i=0;i<std::size(Routes);i++)
    if(gap[i]<=best+2.83f)cell.roads[cell.roadCount++]=static_cast<unsigned char>(i);
   for(size_t i=0;i<std::size(Pools);i++){
    const V d=center-Pools[i].center;
    if(std::abs(d.x)<=Pools[i].extent.x+7.001f&&std::abs(d.y)<=Pools[i].extent.y+7.001f)
     cell.pools[cell.poolCount++]=static_cast<unsigned char>(i);
   }
  }
 }
};
inline const ShoreIndex::Nearby* shoreCell(V p){
 if(!(p.x>=0&&p.x<MapSize&&p.y>=0&&p.y<MapSize))return nullptr;
 static const ShoreIndex index;
 return &index.cells[(int(p.y)/2)*ShoreIndex::Side+int(p.x)/2];
}
inline float road(V p,V* inward=nullptr){
 float best=10000;
 const auto* cell=shoreCell(p);
 const int count=cell?cell->roadCount:int(std::size(Routes));
 for(int i=0;i<count;i++){
  const V off=roadOffset(p,Routes[cell?cell->roads[i]:i]);
  const float squared=off.x*off.x+off.y*off.y;
  if(squared<best){
   best=squared;
   if(inward)*inward=off*-1.f;
  }
 }
 return std::sqrt(best);
}
struct FishingPlot{V pos;float size;};
inline constexpr FishingPlot FishingHuts[]={
 {{17,36.5f},.98f},{{23,96},1.03f},{{29,129.5f},1.03f},{{71,87.5f},1.16f},
 {{91.5f,46},1.03f},{{135,57.5f},.98f},{{114.5f,130.5f},1.16f}
};
inline constexpr V HutPorch{1.6f,2.25f};
constexpr float HutArtScale=2.04f;
// The same factor moves the painted supports and their collision disks in existing saves.
constexpr float BellArtScale=1.48f;
inline float hutArtSize(float size){return std::clamp(size,.98f,1.04f)*HutArtScale;}
struct BoatLanding{V pos;float size;int bankSide;};
// First the three largest connected lakes, then the ferry, mill and village boats.
inline constexpr BoatLanding BoatLandings[]={
 {{59.75f,60.5f},1.04f,1},{{105.75f,67.25f},1.10f,-1},{{35.75f,86},.98f,1},
 {{46,108},1.10f,1},{{113.75f,101.75f},.95f,-1},{{62.5f,72.5f},1.02f,1}
};
inline constexpr int LargestLakeBoatCount=3;
// Waterline of the painted hull relative to its scenery pivot, in isometric tiles.
inline constexpr V BoatStern{-1.16f,.21f},BoatBow{-.91f,-2.24f},BoatKeel{-1.04f,-1.f};
constexpr float BoatHalfBeam=.53f,BoatSearchRadius=7.5f;
inline bool belongsToLanding(V pos,float size,const BoatLanding& site){
 return std::abs(size-site.size)<.001f&&distance(pos,site.pos)<=BoatSearchRadius;
}
// Signed shore distance in tiles. The raised causeways cut dry passages across the meres.
inline float poolShore(V p,V* slope=nullptr){
 float best=20;
 if(slope)*slope={};
 const auto* cell=shoreCell(p);
 const int count=cell?cell->poolCount:int(std::size(Pools));
 for(int i=0;i<count;i++){
  const auto& pool=Pools[cell?cell->pools[i]:i];
  const V d=p-pool.center;if(std::abs(d.x)>pool.extent.x+6||std::abs(d.y)>pool.extent.y+6)continue;
  const float x=d.x/pool.extent.x,y=d.y/pool.extent.y;
  const float norm=std::sqrt(x*x+y*y),scale=std::min(pool.extent.x,pool.extent.y);
  const float gap=(norm-1)*scale;
  if(gap>=best)continue;
  best=gap;
  if(slope&&norm>0)*slope=V{x/pool.extent.x,y/pool.extent.y}*(scale/norm);
 }
 if(best>6)return best;
 if(slope){
  const float wave=.60f*std::cos(p.x*.56f+p.y*.19f);
  *slope=*slope+V{wave*.56f,wave*.19f+.42f*.72f*std::cos(p.y*.72f)};
 }
 return best+.60f*std::sin(p.x*.56f+p.y*.19f)+.42f*std::sin(p.y*.72f);
}
inline constexpr float CausewayRadius=2.25f;
inline float naturalShore(V p){
 const float bank=poolShore(p);
 return bank>6?bank:std::max(bank,CausewayRadius-road(p));
}
inline bool nearCausewayJoin(V p,float span,float radius){
 const float edge=radius-.55f;
 return std::abs(poolShore(p)-edge)<1.7f*span+.0005f&&
        std::abs(CausewayRadius-road(p)-edge)<span+.0005f;
}
inline float causewayShore(V p,V& gradient,bool& onRoad){
 V roadAxis{};
 const float water=poolShore(p,&gradient);
 const float path=CausewayRadius-road(p,&roadAxis);
 onRoad=path>water;
 if(onRoad)gradient=roadAxis;
 return std::max(path,water);
}
inline float shore(V p){
 float best=naturalShore(p);
 // Raised peat at the two pinched banks. The water mask, minimap and
 // collision checks all use this contour, including the ends of the banks.
 auto bank=[&](V a,V b,float width){
  const V v=b-a,d=p-a;
  const float u=std::clamp((v.x*d.x+v.y*d.y)/(v.x*v.x+v.y*v.y),0.f,1.f);
  best=std::max(best,width-length(d-v*u));
 };
 if(p.x>69&&p.x<81&&p.y>34&&p.y<46)bank({73.5f,38.2f},{76.7f,41.6f},1.26f);
 if(p.x>21&&p.x<33&&p.y>117&&p.y<133){
  bank({27.8f,121.3f},{27.8f,126.8f},1.34f);
  bank({27.8f,126.8f},{24.4f,127.8f},1.24f);
 }
 return best;
}
// Lower bound on the shore over a whole tile. For each ellipse take the
// closest point in the tile, allowing both bank waves their full height.
// A path is at most half a tile diagonal farther away than at the center.
// The two raised banks only increase the clearance. Close to the shoreline
// the exact contour still decides the result, even for very short sweeps.
struct DryTiles {
 std::array<float,MapSize*MapSize> clearance{};
 DryTiles(){
  for(int y=0;y<MapSize;++y)for(int x=0;x<MapSize;++x){
   const V center{x+.5f,y+.5f};
   float bank=6;
   for(const auto& pool:Pools){
    const V d=center-pool.center;
    const float dx=std::max(0.f,std::abs(d.x)-.5f)/pool.extent.x;
    const float dy=std::max(0.f,std::abs(d.y)-.5f)/pool.extent.y;
    bank=std::min(bank,(std::sqrt(dx*dx+dy*dy)-1)*std::min(pool.extent.x,pool.extent.y));
   }
   clearance[y*MapSize+x]=std::max(bank-(.60f+.42f),CausewayRadius-road(center)-.708f)+.549f;
  }
 }
};
inline bool dryTile(V p,float radius){
 if(!(p.x>=0&&p.y>=0&&p.x<MapSize&&p.y<MapSize))return false;
 static const DryTiles tiles;
 return radius<=tiles.clearance[int(p.y)*MapSize+int(p.x)];
}
inline bool deep(V p,float radius=0){return !dryTile(p,radius)&&shore(p)<-.55f+radius;}
// The dry causeway and the natural bank can meet at a very sharp angle.
// Advance by a safe fraction of the clearance instead of stepping over a
// thin tongue of water that later stops the walker's physical substep.
inline bool crossesWater(V from,V to,float radius){
 // Use identical samples for both directions at grazing contacts.
 if(from.x>to.x||(from.x==to.x&&from.y>to.y))std::swap(from,to);
 if(dryTile(to,radius)){
  if(from.x>=0&&from.y>=0&&from.x<MapSize&&from.y<MapSize&&int(from.x)==int(to.x)&&int(from.y)==int(to.y))return false;
 }else if(shore(to)<-.55f+radius)return true;
 const V delta=to-from;
 const float span=length(delta);
 if(span==0)return false;
 const V dir=delta*(1.f/span);
 for(float at=0;at<span;){
  const float clearance=shore(from+dir*at)-(-.55f+radius);
  if(clearance<0)return true;
  // The ellipse and the raised paths have slopes <= 1. The two shore
  // waves add at most .66. Bound long skips outside the pool cutoffs.
  at+=std::clamp(clearance/1.7f,.001f,2.5f);
 }
 return false;
}
inline bool mooringAt(const BoatLanding& site,float along,V& pivot){
 const V towardBank{float(site.bankSide),0};
 const V start=site.pos+V{0,along};
 const V gunwale=start+(BoatKeel+towardBank*BoatHalfBeam)*site.size;
 // At this contour the terrain shader first shows exposed wet peat beside the hull.
 constexpr float waterline=-1.1f;
 float lo=-3.5f,hi=3.5f;
 if(shore(gunwale+towardBank*lo)>waterline||shore(gunwale+towardBank*hi)<waterline)return false;
 for(int i=0;i<11;++i){
  const float mid=(lo+hi)*.5f;
  if(shore(gunwale+towardBank*mid)<waterline)lo=mid;else hi=mid;
 }
 pivot=start+towardBank*((lo+hi)*.5f);
 const V keel=pivot+BoatKeel*site.size;
 return shore(pivot+BoatStern*site.size)<-.77f&&shore(pivot+BoatBow*site.size)<-.77f&&
        shore(keel)<-1.18f&&shore(keel-towardBank*site.size)<-1.7f&&shore(keel+towardBank*(1.9f*site.size))>-.38f;
}
}
