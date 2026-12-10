#pragma once
// The same signed distances define the walk surface, the painted coast and the minimap.
namespace ridge {
inline constexpr V Arrival{27,112},Portal{23,114},Refuge{24,109},PineShelf{37,101};
inline constexpr V StairFoot{37,101},StairHead{48,85},Pass{54,79},BridgeA{56,76},BridgeB{70,64};
inline constexpr V Fork{78,59},Gate{90,47},VaultDoor{87,72},Vault{100,83},Arena{107,31};
inline constexpr V Dome{107,24},Roost{109,28};
inline constexpr V StairStart{39,98};
inline V stairPost(int index){
 const V forward=normalized(StairHead-StairStart),side{-forward.y,forward.x};
 return StairStart+(StairHead-StairStart)*(index/2?.955f:.035f)+side*((index%2?1.f:-1.f)*2.12f);
}
inline constexpr std::array<V,3> Mirrors={V{37,102.8f},V{77.5f,56.9f},V{103.4f,33.2f}};
struct Span{V a,b;float width;};
inline constexpr Span Trail[]={
 {Arrival,StairFoot,4.7f},{StairFoot,StairHead,3.15f},{StairHead,Pass,5.f},
 {Pass,BridgeA,3.f},{BridgeA,BridgeB,1.58f},{BridgeB,Fork,4.5f},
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
 return t>.002f&&t<.998f&&bridge(p)<=1.58f;
}
inline float landMargin(V p){
 float edge=-1000;
 for(const auto& shelf:Shelves){
  V d=p-shelf.center;
  const float u=d.x/shelf.rx,v=d.y/shelf.ry;
  edge=std::max(edge,(1-std::sqrt(u*u+v*v))*std::min(shelf.rx,shelf.ry));
 }
 for(const auto& span:Trail)if(span.width!=1.58f)
  edge=std::max(edge,span.width-segment(p,span.a,span.b));
 edge+=.42f*std::sin(p.x*.62f+p.y*.27f)+.29f*std::sin(p.y*1.03f-p.x*.21f);
 return edge;
}
inline float margin(V p){
 return std::max(landMargin(p),1.58f-bridge(p));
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
inline float stairLift(V p){
 if(p.x<30||p.x>65||p.y<65||p.y>106)return 0;
 const V d=p-StairStart;
 const float u=((9*d.x-13*d.y)/250.f+.025f)/1.05f;
 if(u<=Flights[0].first||u>=1.64f)return 0;
 const float lateral=std::abs(13*d.x+9*d.y)/15.8113883f;
 return stairRise(u)*(1-stairBlend(1.02f,1.64f,u))*(1-stairBlend(2.55f,8.6f,lateral));
}
inline float elevation(V p){return (p.x-27)*.011f+(112-p.y)*.035f+stairLift(p)/32.f;}
struct Barrier{V center,forward;};
inline constexpr Barrier Barriers[]={{{42.5f,93.f},{.56653f,-.82404f}},{Gate,{.707107f,-.707107f}},{VaultDoor,{.56921f,.82219f}}};
inline bool across(V p,const Barrier& b,float padding){
 const V d=p-b.center;
 return std::abs(dot(d,b.forward))<.85f+padding&&std::abs(d.x*b.forward.y-d.y*b.forward.x)<5.4f+padding;
}
struct Light {
 bool steps=false,gate=false,vault=false;
 int fork=0,arena=0;
 bool blocked(V p,float pad=0)const{
  if(p.x>35&&p.x<52&&p.y>81&&p.y<102)
   for(int i=0;i<4;i++)if(distance(p,stairPost(i))<.32f+pad)return true;
  return margin(p)<.12f+pad||(!steps&&across(p,Barriers[0],pad))||
         (!gate&&across(p,Barriers[1],pad))||(!vault&&across(p,Barriers[2],pad));
 }
 V beamEnd()const{
  constexpr V directions[]={{1,0},{0,-1},{-1,0},{0,1}};
  return Mirrors[2]+directions[arena]*12.f;
 }
};
inline constexpr float Lift=.64f,High=.76f,Dive=.54f,Land=2.65f;
inline constexpr float OwlRecovery=.47f,OwlCooldown=1.35f;
// Horizontal velocity rises from zero and dies away over the target. During the
// last third of the dive most of the remaining movement is straight down.
inline float diveRemaining(float t){
 const float u=1-std::clamp(t,0.f,1.f),square=u*u;
 return square*square*u*(6-5*u);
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
inline bool withinTalons(V player,V target,V direction){
 if(length(direction)<.001f)return distance(player,target)<=.48f;
 const V forward=normalized(direction),span={-.23f*forward.y,.23f*forward.x};
 return segment(player,target-span,target+span)<=.48f;
}
enum class Flight{Watch,Rise,Above,Dive,Exposed};
inline float duration(Flight phase){
 switch(phase){case Flight::Rise:return Lift;case Flight::Above:return High;case Flight::Dive:return Dive;
 case Flight::Exposed:return Land;default:return 1.f;}
}
}
