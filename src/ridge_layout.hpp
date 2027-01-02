#pragma once
#include "generated/field_motion.hpp"
#include "generated/observatory_motion.hpp"
// The same signed distances define the walk surface, the painted coast and the minimap.
namespace ridge {
inline constexpr V Arrival{27,112},Portal{23,114},Refuge{24,109},PineShelf{37,101};
inline constexpr V StairFoot{37,101},StairHead{48,85},Pass{54,79},BridgeA{56,76},BridgeB{70,64};
inline constexpr V Fork{78,59},Gate{90,47},VaultDoor{87,72},Vault{100,83},Arena{107,31};
inline constexpr V Dome{107,24},Roost{109,28};
inline constexpr V StairStart{39,98};
inline constexpr float StairPostRadius=.32f;
inline V stairPost(int index){
 const V forward=normalized(StairHead-StairStart),side{-forward.y,forward.x};
 return StairStart+(StairHead-StairStart)*(index/2?.955f:.035f)+side*((index%2?1.f:-1.f)*2.12f);
}
inline constexpr std::array<V,3> Mirrors={V{37,102.8f},V{77.5f,56.9f},V{103.4f,33.2f}};
struct Span{V a,b;float width;};
inline constexpr float DeckHalfWidth=1.58f;
inline constexpr Span Trail[]={
 {Arrival,StairFoot,4.7f},{StairFoot,StairHead,3.15f},{StairHead,Pass,5.f},
 {Pass,BridgeA,3.f},{BridgeA,BridgeB,DeckHalfWidth},{BridgeB,Fork,4.5f},
 {Fork,Gate,3.6f},{Gate,Arena,4.f},{Fork,VaultDoor,3.1f},{VaultDoor,Vault,3.8f}
};
struct Shelf{V center;float rx,ry;};
inline constexpr Shelf Shelves[]={{Arrival,11.3f,9.3f},{PineShelf,6.1f,5.1f},
 {Pass,6.8f,6.8f},{Fork,8.f,7.2f},{Vault,8.4f,7.1f},{Arena,13.4f,12.4f}};
inline float dot(V a,V b){return a.x*b.x+a.y*b.y;}
inline float along(V p,V a,V b){const V d=b-a;return std::clamp(dot(p-a,d)/dot(d,d),0.f,1.f);}
inline float segment(V p,V a,V b){return distance(p,a+(b-a)*along(p,a,b));}
inline float bridge(V p){return segment(p,BridgeA,BridgeB);}
inline bool bridgeDeck(V p){
 const float t=along(p,BridgeA,BridgeB);
 return t>.002f&&t<.998f&&bridge(p)<=DeckHalfWidth;
}
inline float landMargin(V p,float* otherEdge=nullptr){
 float edge=-1000,other=-1000;
 auto include=[&](float d){
  if(otherEdge)other=std::max(other,std::min(d,edge));
  edge=std::max(edge,d);
 };
 for(const auto& shelf:Shelves){
  V d=p-shelf.center;
  const float u=d.x/shelf.rx,v=d.y/shelf.ry;
  include((1-std::sqrt(u*u+v*v))*std::min(shelf.rx,shelf.ry));
 }
 for(const auto& span:Trail)if(span.width!=DeckHalfWidth)
  include(span.width-segment(p,span.a,span.b));
 const float rim=.42f*std::sin(p.x*.62f+p.y*.27f)+.29f*std::sin(p.y*1.03f-p.x*.21f);
 if(otherEdge)*otherEdge=other+rim;
 return edge+rim;
}
inline float margin(V p){
 return std::max(landMargin(p),DeckHalfWidth-bridge(p));
}
inline bool nearDeckBounds(V p){
 constexpr float reach=DeckHalfWidth+.001f;
 return p.x>=BridgeA.x-reach&&p.x<=BridgeB.x+reach&&p.y>=BridgeB.y-reach&&p.y<=BridgeA.y+reach;
}
inline bool outsideLand(V p,float required){
 // The deck is a capsule. Check it independently so a point on the
 // bridge never needs to scan the shore of every island. Use the same
 // subtraction as margin(), including the inclusive boundary.
 if(nearDeckBounds(p)&&DeckHalfWidth-bridge(p)>=required)return false;
 // Each shelf and trail distance changes by at most one per tile.
 // The two rim waves add at most .42*|(.62,.27)|+.29*|(-.21,1.03)|.
 // From a cell centre to its corner the combined change is below 1.13.
 // Keep the exact calculation throughout this band, including narrow ledges.
 if(required>=0&&p.x>=0&&p.x<MapSize&&p.y>=0&&p.y<MapSize){
  static const auto centres=[]{
   std::array<float,MapSize*MapSize> values{};
   for(int y=0;y<MapSize;++y)for(int x=0;x<MapSize;++x)
    values[y*MapSize+x]=landMargin({x+.5f,y+.5f});
   return values;
  }();
  const float centre=centres[int(p.y)*MapSize+int(p.x)];
  if(centre>required+1.14f)return false;
  if(centre<required-1.14f)return true;
 }
 return required<0?margin(p)<required:landMargin(p)<required;
}
inline float road(V p){
 float nearest=100;
 for(const auto& span:Trail)nearest=std::min(nearest,segment(p,span.a,span.b));
 return nearest;
}
struct StairFlight {float first,last;int steps;};
inline constexpr StairFlight Flights[]={{.092f,.248f,5},{.337f,.517f,6},{.615f,.822f,7}};
inline constexpr float Riser=5.6f;
inline float stairRise(float u){
 float height=0;
 for(const auto& f:Flights)height+=f.steps*Riser*std::clamp((u-f.first)/(f.last-f.first),0.f,1.f);
 return height;
}
inline float stairBlend(float lo,float hi,float t){
 const float u=std::clamp((t-lo)/(hi-lo),0.f,1.f);return u*u*(3.f-2.f*u);
}
// The pitch changes abruptly between flat landings and sloping flights.
// A deflection at a post can carry the feet to either side of the join.
inline bool nearLanding(V p,float distance){
 if(p.x<30-distance||p.x>65+distance||p.y<65-distance||p.y>106+distance)return false;
 const V d=p-StairStart;
 const float u=((9*d.x-13*d.y)/250.f+.025f)/1.05f;
 const float reach=distance/(15.8113883f*1.05f);
 for(const auto& f:Flights)
  if(std::abs(u-f.first)<=reach||std::abs(u-f.last)<=reach)return true;
 return false;
}
inline float stairLift(V p){
 if(p.x<30||p.x>65||p.y<65||p.y>106)return 0;
 const V d=p-StairStart;
 const float u=((9*d.x-13*d.y)/250.f+.025f)/1.05f;
 if(u<=Flights[0].first||u>=1.64f)return 0;
 const float lateral=std::abs(13*d.x+9*d.y)/15.8113883f;
 return stairRise(u)*(1-stairBlend(1.02f,1.64f,u))*(1-stairBlend(2.55f,8.6f,lateral));
}
// The walking surface follows the rope bridge. Its painted center drops
// about 24 logical pixels between the fixed landings. Screen X is constant
// along an isometric picking ray, including at the edges of the deck.
inline constexpr float BridgeSag=24.f;
inline float bridgeDrop(V p){
 const float u=((p.x-p.y)-(BridgeA.x-BridgeA.y))/((BridgeB.x-BridgeB.y)-(BridgeA.x-BridgeA.y));
 if(u<=.04f||u>=.96f)return 0;
 const float lateral=std::abs(p.x+p.y-(BridgeA.x+BridgeA.y+u*((BridgeB.x+BridgeB.y)-(BridgeA.x+BridgeA.y))));
 if(lateral>=6.f)return 0;
 const float t=(u-.04f)/.92f;
 return BridgeSag*4*t*(1-t)*(1-stairBlend(2.4f,6.f,lateral));
}
inline float surfaceLift(V p){return stairLift(p)-bridgeDrop(p);}
inline float elevation(V p){return (p.x-27)*.011f+(112-p.y)*.035f+surfaceLift(p)/32.f;}
// Registration of the painted deck (1536 x 375). The walking strip alone
// misses both high rope posts and the brackets below their landings.
// Keep the painted timbers and their solid bases together. The clear lane
// between each pair has to fit an ibex with room to turn onto the deck.
inline constexpr float BridgePostX=53,BridgePostSpan=1430,BridgeDeckRow=229,BridgeArtHeight=1.065f;
inline V projection(V p){return {(p.x-p.y)*40,(p.x+p.y)*20-elevation(p)*32};}
// The two pairs of posts do not line up along an isometric normal. Register
// the foot of each one to the same sloping painted deck used by the renderer.
inline constexpr float BridgePostRadius=.49f,BridgeBraceRadius=.29f;
struct BridgePost {
 float x,footRow;
 V center,base,brace;
 V low{},high{};
 bool front()const{return footRow>BridgeDeckRow;}
};
inline V bridgePoint(float x,float row){
 const float u=(x-BridgePostX)/BridgePostSpan;
 const V line=BridgeA+(BridgeB-BridgeA)*u;
 const float y=projection(BridgeA).y+(projection(BridgeB).y-projection(BridgeA).y)*u+
               (row-BridgeDeckRow)*BridgeArtHeight;
 // Moving both map coordinates together preserves screen X. Include the
 // local slope in the inverse, just as for the refuge on the lower shelf.
 return line+V{1,1}*((y-projection(line).y)/40.768f);
}
inline const std::array<BridgePost,4>& bridgePosts(){
 static const auto posts=[]{
  std::array<BridgePost,4> result{{{99,190,{},{},{}},{57,265,{},{},{}},{1433,190,{},{},{}},{1475,265,{},{},{}}}};
  for(auto& post:result){
   post.center=bridgePoint(post.x,post.footRow);
   // The front timber continues down the bank, with a diagonal strut
   // supporting the deck. Both overlap otherwise traversable rock.
   post.base=post.front()?bridgePoint(post.x,352):post.center;
   post.brace=post.front()?bridgePoint(post.x<768?150:1380,282):post.center;
   // Enclose the post and both slanted struts, also when the artwork
   // puts the base below the trail. Keep a margin for float rounding.
   constexpr float bound=BridgePostRadius+.001f;
   post.low={std::min({post.center.x,post.base.x,post.brace.x})-bound,
             std::min({post.center.y,post.base.y,post.brace.y})-bound};
   post.high={std::max({post.center.x,post.base.x,post.brace.x})+bound,
              std::max({post.center.y,post.base.y,post.brace.y})+bound};
  }
  return result;
 }();
 return posts;
}
inline bool nearBridgeLanding(V p,float pad){
 const float range=4.5f+pad;
 return (std::abs(p.x-BridgeA.x)<range&&std::abs(p.y-BridgeA.y)<range)||
        (std::abs(p.x-BridgeB.x)<range&&std::abs(p.y-BridgeB.y)<range);
}
// Signed distance to the closest upright or strut. The same geometry
// governs walking, rolls, enemy separation and old save recovery.
inline float bridgePostDistance(V p,float pad,V* normal=nullptr,bool frontOnly=false,bool contactOnly=false){
 if(!nearBridgeLanding(p,pad))return 1000;
 float nearest=1000;
 for(const auto& post:bridgePosts()){
  if(contactOnly&&(p.x<post.low.x-pad||p.x>post.high.x+pad||p.y<post.low.y-pad||p.y>post.high.y+pad))continue;
  auto test=[&](V contact,float radius){
   const V delta=p-contact;
   const float d=length(delta);
   if(d-radius>=nearest)return;
   nearest=d-radius;
   if(normal)*normal=d>.0001f?delta*(1.f/d):normalized((post.x<768?BridgeA:BridgeB)-post.center);
  };
  if(!post.front()){if(!frontOnly)test(post.center,BridgePostRadius);continue;}
  auto closest=[&](V end){return post.base+(end-post.base)*along(p,post.base,end);};
  test(closest(post.center),BridgePostRadius);
  test(closest(post.brace),BridgeBraceRadius);
 }
 return nearest;
}
inline bool bridgePostBlocked(V p,float pad,bool frontOnly=false){
 return bridgePostDistance(p,pad,nullptr,frontOnly,true)<pad;
}
inline float separateBridgePosts(V& p,float radius){
 const V start=p;
 for(int step=0;step<4;++step){
  V normal{};
  const float depth=radius+.002f-bridgePostDistance(p,radius,&normal);
  if(depth<=0)break;
  p=p+normal*depth;
 }
 return distance(start,p);
}
inline bool sceneryOverBridge(V pos,int type,float size){
 if(type!=RidgeCairn&&type!=RidgeSchist&&type!=RidgeJuniper)return false;
 const auto a=projection(BridgeA),b=projection(BridgeB),rock=projection(pos);
 const float dx=(b.x-a.x)/BridgePostSpan,dy=(b.y-a.y)/BridgePostSpan;
 const float x=(rock.x-a.x)/dx+BridgePostX;
 // Bounds relative to the painted footing. The juniper leans far to the right.
 const bool shrub=type==RidgeJuniper;
 const float extent=type==RidgeCairn?57.f:53.f;
 const float left=x-((shrub?50.f:extent)*size+12.f)/dx;
 const float right=x+((shrub?89.f:extent)*size+12.f)/dx;
 if(right<0||left>1536)return false;
 const float top=rock.y-(shrub?65.f:type==RidgeCairn?75.f:100.f)*size-12;
 const float bottom=rock.y+(shrub?15.f:21.f)*size+12;
 // Conservative upper and lower opaque rows of each 64-pixel-wide slice.
 constexpr int upper[]={101,29,65,88,102,122,132,144,150,158,160,164,164,159,157,149,144,130,121,102,87,53,29,101};
 constexpr int lower[]={368,368,318,308,305,317,317,315,324,317,325,318,317,324,315,321,312,309,314,302,305,319,368,367};
 for(int i=std::max(0,int(left/64));i<=std::min(23,int(right/64));i++){
  const float y=a.y+(i*64+32-BridgePostX)*dy,pad=32*std::abs(dy);
  if(top<=y+(lower[i]-BridgeDeckRow)*BridgeArtHeight+pad&&bottom>=y+(upper[i]-BridgeDeckRow)*BridgeArtHeight-pad)return true;
 }
 return false;
}
struct Barrier{V center,forward;};
inline constexpr Barrier Barriers[]={{{42.5f,93.f},{.56653f,-.82404f}},{Gate,{.707107f,-.707107f}},{VaultDoor,{.56921f,.82219f}}};
inline const V SolarArch=Gate+Barriers[1].forward*3.25f+V{-1.45f,-1.45f};
struct IceSpan {float lo,hi;V front;};
inline const IceSpan& iceSpan(int index){
 static const auto spans=[]{
  std::array<IceSpan,3> result{};
  for(int i=0;i<3;i++){
   const auto& b=Barriers[i];const V side{-b.forward.y,b.forward.x};
   auto edge=[&](float sign){
    float hi=.25f;
    while(hi<24.f&&landMargin(b.center+side*(hi*sign))>0)hi+=.25f;
    float lo=hi-.25f;
    for(int k=0;k<12;k++){float m=(lo+hi)*.5f;if(landMargin(b.center+side*(m*sign))>0)lo=m;else hi=m;}
    return (lo+hi)*.5f*sign;
   };
   const float lo=edge(-1),hi=edge(1);
   const V a=b.center+side*lo,c=b.center+side*hi;
   result[i]={lo,hi,projection(c).y>projection(a).y?c:a};
  }
  return result;
 }();
 return spans[index];
}
inline bool sceneryOverSolarIce(V pos,int type,float size){
 if(type!=RidgeSchist&&type!=RidgeCairn&&type!=RidgeJuniper)return false;
 const auto& b=Barriers[1];const V at=projection(pos),center=projection(b.center);
 const float left=(type==RidgeJuniper?50.f:57.f)*size,right=(type==RidgeJuniper?89.f:57.f)*size;
 if(at.x+right<center.x-46||at.x-left>center.x+46)return false;
 const auto& span=iceSpan(1);const V side{-b.forward.y,b.forward.x};
 const float back=projection(b.center+side*span.lo).y,front=projection(span.front).y;
 return at.y+(type==RidgeJuniper?15.f:21.f)*size>back-54&&at.y-(type==RidgeSchist?100.f:75.f)*size<front+10;
}
inline bool across(V p,int index,float padding){
 const auto& b=Barriers[index];
 const V d=p-b.center;
 if(std::abs(dot(d,b.forward))>=.85f+padding)return false;
 const auto& span=iceSpan(index);const float cross=dot(d,{-b.forward.y,b.forward.x});
 return cross>=span.lo-padding-.25f&&cross<=span.hi+padding+.25f;
}
// Entry time for a segment in the local coordinates of a wall. The two
// axes share one interval, including hits near either end of a seal.
inline float stripContact(V start,V delta,V normal,float halfWidth,float lo,float hi){
 float enter=0,leave=1;
 auto clip=[&](V axis,float low,float high){
  const float p=dot(start,axis),v=dot(delta,axis);
  if(v==0)return p>=low&&p<=high;
  float a=(low-p)/v,b=(high-p)/v;
  if(a>b)std::swap(a,b);
  enter=std::max(enter,a);leave=std::min(leave,b);
  return enter<=leave;
 };
 return clip(normal,-halfWidth,halfWidth)&&clip({-normal.y,normal.x},lo,hi)?enter:2.f;
}
inline constexpr float RefugeScale=1.92f,RefugeFoot=186.5f;
// Footprints traced on the 720 by 920 painting. Invert the local ground slope
// as well as isometric projection; the porch stairs form an open indentation.
inline V refugePoint(float x,float y){
 constexpr float scale=1.76f*RefugeScale/4.f;
 const float difference=(x-360)*scale/40.f;
 const float dy=((y-4*RefugeFoot)*scale-19.648f*difference)/40.768f;
 return Refuge+V{difference+dy,dy};
}
inline const std::array<V,13>& refugeWalls(){
 static const std::array<V,13> walls={{
  refugePoint(66,737),refugePoint(80,650),refugePoint(348,567),refugePoint(612,622),
  refugePoint(681,747),refugePoint(608,769),refugePoint(559,779),refugePoint(542,737),
  refugePoint(455,757),refugePoint(453,787),refugePoint(346,816),refugePoint(256,812),refugePoint(154,784)
 }};
 return walls;
}
inline float refugeDistance(V p,float pad,V* normal=nullptr){
 const V local=p-Refuge;
 if(std::abs(local.x)>8+pad||std::abs(local.y)>8+pad)return 100;
 const auto& walls=refugeWalls();
 float nearest=1000;V out{};bool inside=false;
 for(size_t i=0,j=walls.size()-1;i<walls.size();j=i++){
  const V a=walls[j],b=walls[i],edge=b-a;
  if((a.y>p.y)!=(b.y>p.y)&&p.x<a.x+(p.y-a.y)*edge.x/edge.y)inside=!inside;
  const V away=p-(a+edge*along(p,a,b));const float squared=dot(away,away);
  if(squared<nearest){nearest=squared;out=squared>1e-10f?away:V{edge.y,-edge.x};}
 }
 if(normal)*normal=normalized(out)*(inside&&nearest>1e-10f?-1.f:1.f);
 return (inside?-1.f:1.f)*std::sqrt(nearest);
}
inline bool refugeFoundation(V p,float pad){return refugeDistance(p,pad)<pad;}
inline float separateRefuge(V& p,float radius){
 V out{};const float depth=radius+.002f-refugeDistance(p,radius,&out);
 if(depth<=0)return 0;
 p=p+out*depth;return depth;
}
struct Light {
 bool steps=false,gate=false,vault=false;
 int fork=0,arena=0;
 float sealContact(V from,V delta,float pad)const{
  const bool open[]={steps,gate,vault};
  float first=2;
  for(int i=0;i<3;i++)if(!open[i]){
   const auto& b=Barriers[i];const auto& span=iceSpan(i);
   first=std::min(first,stripContact(from-b.center,delta,b.forward,.85f+pad,span.lo-pad-.25f,span.hi+pad+.25f));
  }
  return first;
 }
 // A projectile can cross the void, but not a wall, a post or unmelted ice.
 bool barrierBlocked(V p,float pad,float radius,bool frontOnly=false)const{
  if(bridgePostBlocked(p,radius,frontOnly)||refugeFoundation(p,radius))return true;
  return (!steps&&across(p,0,pad))||
         (!gate&&across(p,1,pad))||(!vault&&across(p,2,pad));
 }
 bool structureBlocked(V p,float pad,float bodyRadius=-1)const{
  if(p.x>35-pad&&p.x<52+pad&&p.y>81-pad&&p.y<102+pad)
   for(int i=0;i<4;i++)if(distance(p,stairPost(i))<StairPostRadius+pad)return true;
  return barrierBlocked(p,pad,bodyRadius<0?pad:bodyRadius);
 }
 bool blocked(V p,float pad=0,float bodyRadius=-1)const{
  return structureBlocked(p,pad,bodyRadius)||outsideLand(p,.12f+pad);
 }
 // A straight segment whose two ends fit the convex walking strip
 // cannot go over the side. The enlarged midpoint must also exclude
 // every post, strut or ice barrier for the whole sweep. Use the regular
 // terrain test at the banks and within floating-point noise of an edge.
 bool acrossDeck(V from,V delta,float radius)const{
  if(!nearDeckBounds(from))return false;
  const float limit=DeckHalfWidth-.12f-radius-.00004f;
  return bridge(from)<limit&&bridge(from+delta)<limit&&
         !structureBlocked(from+delta*.5f,radius+length(delta)*.5f+.00004f);
 }
 V beamEnd()const{
  constexpr V directions[]={{1,0},{0,-1},{-1,0},{0,1}};
  return Mirrors[2]+directions[arena]*12.f;
 }
};
inline constexpr float MeltDuration=1.75f;
inline constexpr float Lift=.64f,High=.76f,Dive=.38f,Land=2.f;
inline constexpr float OwlWhistlePhase=.70f,OwlWhistleTime=OwlWhistlePhase*High;
inline constexpr float OwlRecovery=.30f,OwlCooldown=1.35f;
inline constexpr float OwlSight=16.f,OwlLeash=20.f,OwlStrikeRange=5.8f,OwlCruiseSpeed=5.4f;
// The forward rush finishes above the target. The last part of the motion
// opens the talons and brakes the wings during the nearly vertical strike.
inline float diveRemaining(float t){return 1-field_motion::sample(field_motion::owlTravel,t);}
inline float divePose(float t){return field_motion::sample(field_motion::owlMotion,t);}
// The last stroke is vertical. Keep the approach high until the owl is
// above the locked target, then bring the toes all the way down to the snow.
inline constexpr float StaggerLanding=.26f,StaggerTakeoff=.80f;
inline float plungeWeight(float t){
 return observatory_motion::at(observatory_motion::plunge,(t-.49f)/.51f);
}
inline float reboundWeight(float t){
 return observatory_motion::at(observatory_motion::rebound,t);
}
inline float diveFraction(V p,V from,V target){
 const V path=target-from;
 if(dot(path,path)<.0001f)return 0;
 const float remaining=std::clamp(dot(target-p,path)/dot(path,path),0.f,1.f);
 if(remaining<=0)return 1;
 if(remaining>=1)return 0;
 float lo=0,hi=1;
 for(int i=0;i<16;++i){
  const float mid=(lo+hi)*.5f;
  if(diveRemaining(mid)>remaining)lo=mid;else hi=mid;
 }
 return (lo+hi)*.5f;
}
inline bool withinTalons(V player,V target,V direction,float tolerance=0){
 const float reach=.48f+tolerance;
 if(length(direction)<.001f)return distance(player,target)<=reach;
 const V forward=normalized(direction),span={-.23f*forward.y,.23f*forward.x};
 return segment(player,target-span,target+span)<=reach;
}
// The ten seconds start at full height. Telegraph and descent are harmless.
inline constexpr float StormDelay=5.f,StormCooldown=18.f,StormDuration=10.f;
inline constexpr float StormBaseSpeed=2.95f,StormSpeed=5.48f,StormRadius=.84f,StormHitInterval=.75f,StormDamage=23.f;
inline constexpr float StormLead=.14f;
inline float stormPace(float elapsed){
 // A two-second swell. The peak beats walking boots, but even a barefoot sprint can escape.
 const float gust=.5f-.5f*std::cos(AnimationPi*elapsed);
 return StormBaseSpeed+(StormSpeed-StormBaseSpeed)*gust;
}
inline constexpr float GustDelay=10.f,GustCooldown=21.f,GustDuration=5.f,GustReach=9.f;
enum class Flight{Watch,Rise,Above,Dive,Exposed,StormRise,Storm,Settle,Gust};
inline bool stormPhase(Flight phase){
 return phase==Flight::StormRise||phase==Flight::Storm||phase==Flight::Settle;
}
inline float duration(Flight phase){
 switch(phase){case Flight::Rise:return Lift;case Flight::Above:return High;case Flight::Dive:return Dive;
 case Flight::StormRise:return Lift;case Flight::Storm:return StormDuration;
 case Flight::Settle:return copper_owl_motion::SettleSeconds;
 case Flight::Gust:return GustDuration;
 case Flight::Exposed:return Land;default:return 1.f;}
}
}
