#pragma once
#include "generated/ridge_paint_shapes.hpp"
#include "generated/ridge_puppet_tracks.hpp"
#include "generated/ridge_highland_motion.hpp"
#include "generated/ridge_highland_shapes.hpp"
#include "generated/ridge_highland_joints.hpp"
#include "generated/ridge_highland_gait.hpp"

namespace ridge_residents {
inline constexpr float IbexScale=.69f,MothScale=.74f;
enum Part { Barrel, Skull, Neck, Foreleg, Hindleg, Horn, Forewing, Hindwing, Antenna, MothBody, MothLeg, MothHead, MothAbdomen, ThroatTuft, AmberEye,
 LynxBody=16,LynxHead,CatLeg,Paw,Ear,EarTip,Tail,Cheek,HedgeBody,HedgeHead,HedgeFoot,Quartz,EarLeather,DarkFur,
 SmokyQuartz,CopperQuartz,LynxLeftFore,LynxRightFore,LynxLeftHind,LynxRightHind,
 HedgeLeftFore,HedgeRightFore,HedgeLeftHind,HedgeRightHind };
inline constexpr int HighlandAtlasHeight=1280;

inline float track(const float (&samples)[65],float t){
 const float pos=std::clamp(t,0.f,1.f)*64;
 const int i=static_cast<int>(pos);
 return samples[i]+(samples[std::min(i+1,64)]-samples[i])*(pos-i);
}
struct Pose{
 int kind=0,flank=1;
 float yaw=0,phase=0,gait=0,attack=0,hurt=0,bank=0,settle=0,fold=0,carry=1,fall=0,special=-1;
 float strikePhase=0,turn=0,breath=0,travelFore=1,travelSide=0;
 bool operator==(const Pose& p)const{
  return kind==p.kind&&flank==p.flank&&yaw==p.yaw&&phase==p.phase&&gait==p.gait&&
         attack==p.attack&&hurt==p.hurt&&bank==p.bank&&settle==p.settle&&fold==p.fold&&carry==p.carry&&fall==p.fall&&special==p.special&&
         strikePhase==p.strikePhase&&turn==p.turn&&breath==p.breath&&travelFore==p.travelFore&&travelSide==p.travelSide;
 }
};
inline Pose pose(const Enemy& e){
 const auto& a=e.dying()?e.deathMotion:e.animation;
 const float angle=a.facingInitialized?a.facingAngle:int(a.direction)*PI/4;
 Pose p;
 p.kind=e.type==EclipseMoth?1:e.type==FrostLynx?2:e.type==ShardHedgehog?3:0;
 p.flank=!e.alive&&length(e.deathDirection)>.01f?e.deathSide():((e.id%2)?-1:1);
 p.special=highlandBeast(e.type)?(e.alive?e.ridgeSpecialPose():e.deathSpecial):-1;
 p.yaw=std::atan2(std::sin(angle)/ActorGroundSquash,std::cos(angle));
 p.phase=p.kind==1?(e.alive?e.lunarWingPhase(game.time):std::max(0.f,e.deathSpecial)):a.phase;
 p.gait=std::clamp(a.moveBlend,0.f,1.f);
 const float action=std::max(0.f,e.alive?e.ridgeAttackPhase():e.deathAction);
 p.attack=track(ridge_tracks::Strike,action);
 if(highlandBeast(e.type)){
  p.strikePhase=p.special<0? action:0;
  p.turn=std::clamp(a.turnLean,-1.f,1.f);
  p.breath=std::sin(2*PI*(a.idleTime*(p.kind==2?.59f:.79f)+std::fmod(e.id*.137f,1.f)));
  if(a.travelAxis.x!=0||a.travelAxis.y!=0){
   const float c=std::cos(p.yaw),s=std::sin(p.yaw);
   p.travelFore=c*a.travelAxis.x+s*a.travelAxis.y;
   p.travelSide=c*a.travelAxis.y-s*a.travelAxis.x;
  }
 }
 const float flash=e.alive?e.flash:e.deathFlash;
 p.hurt=std::sin(PI*std::clamp(flash/enemyHitRecovery(e.type),0.f,1.f));
 if(!e.alive){
  const float time=e.corpseGrounded()?1.f:std::clamp(e.deathElapsed/enemy_death::groundContactTime(e.type),0.f,1.f);
  p.fall=time;
  p.bank=track(highland_motion::TipOver,time);p.settle=track(highland_motion::ChestDrop,time);
  p.fold=track(highland_motion::WingLand,time);p.carry=track(highland_motion::ReleaseLive,time);
  p.gait*=p.carry;p.attack*=p.carry;p.hurt*=p.carry;
  p.turn*=p.carry;p.breath*=p.carry;
  if(p.carry==0){p.phase=0;p.special=-1;p.strikePhase=0;p.travelFore=1;p.travelSide=0;}
 }
 return p;
}

// Coordinates belong to flat painted pieces. The forward and lateral axes give
// their foreshortening in the isometric view. Each mark keeps the same material UV.
struct Pin {float f,s,h;};
// An orthonormal placement keeps the painted torso and head at their original
// proportions. The paws can stay grounded while the two placements move above them.
struct PinFrame{
 Pin offset{},forward{1,0,0},side{0,1,0},up{0,0,1};
 Pin apply(Pin q)const{
  return {offset.f+forward.f*q.f+side.f*q.s+up.f*q.h,
          offset.s+forward.s*q.f+side.s*q.s+up.s*q.h,
          offset.h+forward.h*q.f+side.h*q.s+up.h*q.h};
 }
 static PinFrame around(Pin pivot,Pin dest,float pitch,float roll,float yaw=0){
  PinFrame m;
  const float c=std::cos(pitch),s=std::sin(pitch),cr=std::cos(roll),sr=std::sin(roll);
  const float cy=std::cos(yaw),sy=std::sin(yaw);
  m.forward={cy*c+sy*sr*s,sy*c-cy*sr*s,cr*s};
  m.side={-sy*cr,cy*cr,sr};
  m.up={-cy*s+sy*sr*c,-sy*s-cy*sr*c,cr*c};
  const auto at=m.apply(pivot);m.offset={dest.f-at.f,dest.s-at.s,dest.h-at.h};
  return m;
 }
};
inline float hoofAdvance(float phase){
 return track(ridge_tracks::HoofForward,phase)*(IbexStridePixels*ridge_tracks::Stance*.5f/IbexScale);
}
struct Point {Vector2 xy;float depth;};
struct Vertex {Vector2 xy,uv;float depth,light;};
struct Mesh {
 std::vector<Vertex> vertices;
 std::vector<std::array<unsigned short,4>> faces;
 Vector2 lo{},hi{};
 void reset(){vertices.clear();faces.clear();vertices.reserve(3800);faces.reserve(3300);lo={1e6f,1e6f};hi={-1e6f,-1e6f};}
 int add(Part part,Point p,float u,float v,float light){
  const int slot=int(part)%16;
  const bool joint=part>=LynxLeftFore;
  const float width=joint?122.f:part>=LynxBody?246.f:ridge_shapes::Slots[slot][0];
  const float height=part>=LynxBody?246.f:ridge_shapes::Slots[slot][1];
  const float x=joint?(part-LynxLeftFore)*128+3.5f:slot%4*256+5.5f;
  const float y=joint?1029.5f:slot/4*256+5.5f;
  const float tx=(x+(width-1)*std::clamp(u,0.f,1.f))/1024.f;
  const float ty=(y+(height-1)*std::clamp(v,0.f,1.f))/(part>=LynxBody?HighlandAtlasHeight:1024);
  lo={std::min(lo.x,p.xy.x),std::min(lo.y,p.xy.y)};hi={std::max(hi.x,p.xy.x),std::max(hi.y,p.xy.y)};
  vertices.push_back({p.xy,{tx,ty},p.depth,std::clamp(light,.45f,1.08f)});
  return int(vertices.size())-1;
 }
 void quad(int a,int b,int c,int d){
  const auto p=vertices[a].xy,q=vertices[b].xy,r=vertices[c].xy,t=vertices[d].xy;
  if((r.x-p.x)*(t.y-q.y)-(r.y-p.y)*(t.x-q.x)>0)std::swap(b,d);
  faces.push_back({(unsigned short)a,(unsigned short)b,(unsigned short)c,(unsigned short)d});
 }
};
inline Pin lerpPin(Pin a,Pin b,float t){return {a.f+(b.f-a.f)*t,a.s+(b.s-a.s)*t,a.h+(b.h-a.h)*t};}

struct Drawing {
 Mesh& mesh;const Pose& p;
 const PinFrame* mount=nullptr;
 float cy,sy,cr,sr,center,drop,bob,headC,headS,reach=0,bristle=0;
 Drawing(Mesh& dst,const Pose& pose):mesh(dst),p(pose){
  cy=std::cos(p.yaw);sy=std::sin(p.yaw);
  const float roll=(p.kind==1?.33f:p.kind==3?1.06f:1.35f)*p.bank*p.flank;cr=std::cos(roll);sr=std::sin(roll);
  center=p.kind==1?67.f:p.kind==2?43.f:p.kind==3?26.f:66.f;
  drop=(p.kind==1?55.f:p.kind==2?28.f:p.kind==3?11.f:40.f)*p.settle;
  bob=p.kind==1?(2.5f+2.8f*track(ridge_tracks::Wing,p.phase))*p.carry:
         2.f*track(ridge_tracks::Weight,p.phase)*p.gait;
  if(p.kind==2&&p.special>=0){bob+=track(highland_motion::PounceLift,p.special)*28*p.carry;reach=track(highland_motion::PounceReach,p.special)*p.carry;}
  if(p.kind==3&&p.special>=0)bristle=track(highland_motion::QuillLift,p.special)*p.carry;
  const float nod=-.55f*p.attack+.065f*p.hurt-.24f*track(highland_motion::NeckLag,p.fall);
  headC=std::cos(nod);headS=std::sin(nod);
 }
 Point project(Pin pin)const{
  if(mount)pin=mount->apply(pin);
  const float s=pin.s*cr-(pin.h-center)*sr;
  float h=center+(pin.h-center)*cr+pin.s*sr-drop;
  if(p.settle>0)h=std::max(h,1.1f*p.settle);
  const float near=pin.f*sy+s*cy;
  return {{pin.f*cy-s*sy,near*ActorGroundSquash-h},near+ActorGroundSquash*h};
 }
 Pin skull(Pin q)const{
  const float df=q.f-28,dh=q.h-96;
  return {28+headC*df-headS*dh+4*p.attack,q.s,96+headS*df+headC*dh+bob-4*p.hurt};
 }
 // The rows come from the painted silhouette, including the beard, belly and
 // shoulder. One continuous strip of pigment wraps around each painted section.
 void volume(Part part,Pin top,float width,float depth,float height,const float (*shape)[2],bool onHead=false,
             const std::array<unsigned,24>* openings=nullptr){
  constexpr int bands=24,sectors=24;
  struct Meridian{float x,y,u;};
  static const auto ring=[](){
   std::array<Meridian,sectors+1> a{};
   for(int i=0;i<=sectors;i++){
    const float u=float(i)/sectors,t=(u*2-1)*PI;
    a[i]={std::cos(t),std::sin(t),u};
   }
   a.back().x=a.front().x;a.back().y=a.front().y;return a;
  }();
  const int base=int(mesh.vertices.size());
  for(int j=0;j<=bands;j++){
   const float v=float(j)/bands;
   const float envelope=std::sqrt(std::max(0.f,4*v*(1-v)));
   float lo=shape?shape[j][0]:.5f-.5f*envelope,hi=shape?shape[j][1]:.5f+.5f*envelope;
   if(part==Neck){const float mid=.65f-.30f*v;lo=mid-.43f*envelope;hi=mid+.43f*envelope;}
   const float f=top.f+width*((lo+hi)*.5f-.5f);
   const float radius=width*(hi-lo)*.5f;
   const float flank=depth*std::sqrt(std::max(0.f,hi-lo))*envelope;
   for(const auto& m:ring){
    Pin q{f+radius*m.x,top.s+flank*m.y,top.h-height*v};
    if(part==MothBody||part==MothAbdomen||part==MothHead){q.f+=(part==MothAbdomen?19.f:4.f)*(.5f-v);q.h+=bob;}
    else if(onHead)q=skull(q);
    else q.h+=bob;
    const float near=m.x*sy+m.y*cy;
    const float sun=1.02f-.14f*v+.095f*(-m.x*cy+m.y*sy)+.045f*near;
    mesh.add(part,project(q),m.u,v,sun);
   }
   if(j)for(int i=0;i<sectors;i++){
    if(openings&&((*openings)[j-1]&(1u<<i)))continue;
    const int n=base+(j-1)*(sectors+1)+i;
    mesh.quad(n,n+1,n+sectors+2,n+sectors+1);
   }
  }
 }
 template<class Spine,class Width>void ribbon(Part part,int bands,Spine spine,Width radius,float light){
  constexpr int facets=8;
  static const auto ring=[](){
   std::array<Vector2,facets+1> values{};
   for(int i=0;i<facets;i++)values[i]={std::cos(i*2*PI/facets),std::sin(i*2*PI/facets)};
   values.back()=values.front();return values;
  }();
  const int base=int(mesh.vertices.size());
  for(int j=0;j<=bands;j++){
   const float t=float(j)/bands;
   const auto at=spine(t),a=spine(std::max(0.f,t-.015f)),b=spine(std::min(1.f,t+.015f));
   const float df=b.f-a.f,ds=b.s-a.s,dh=b.h-a.h;
   const float l=std::max(.0001f,std::hypot(df,dh)),len=std::max(.0001f,std::hypot(l,ds));
   const Pin axis{-dh/l,0,df/l},side{-df*ds/(l*len),l/len,-dh*ds/(l*len)};
   const float r=radius(t);
   for(auto m:ring){
    const float across=r*m.x,round=r*.85f*m.y;
    Pin pin{at.f+axis.f*across+side.f*round,at.s+side.s*round,at.h+axis.h*across+side.h*round};
    mesh.add(part,project(pin),.5f+.48f*m.x,t,light+.055f*(axis.h*m.x+side.h*m.y));
   }
   if(j)for(int i=0;i<facets;i++){const int n=base+(j-1)*(facets+1)+i;mesh.quad(n,n+1,n+facets+2,n+facets+1);}
  }
 }
 void leg(bool rear,int side){
  const auto* widths=rear?ridge_shapes::Hindleg:ridge_shapes::Foreleg;
  const float phase0=p.phase+(side<0?.5f:0.f)+(rear?.58f:0);
  const float phase=phase0-std::floor(phase0);
  const float advance=hoofAdvance(phase)*p.gait;
  const float lift=track(ridge_tracks::HoofLift,phase)*12.f*p.gait;
  const float f=rear?-35.f:33.f,s=side*15.3f;
  const float limb=track(rear?highland_motion::HindYield:highland_motion::ForeYield,p.fall);
  const float fold=limb*(side==p.flank?1.16f:.88f);
  const Pin hip{f,s,(rear?75.f:78.f)+bob};
  const Pin knee{f+(rear?8.f:-1.f)+advance*.27f+(rear?5.f:-4.f)*fold,s,44+bob*.35f+lift*.26f+5*fold};
  const Pin ankle{f+(rear?-9.f:-1.f)+advance*.83f-5*fold,s,15+lift*.85f+20*fold};
  const Pin toe{f+(rear?-3.f:4.f)+advance-13*fold,s+side*(4*fold+8*p.settle),1+lift+26*fold};
  ribbon(rear?Hindleg:Foreleg,24,[&](float t){
   if(t<.44f)return lerpPin(hip,knee,t/.44f);
   if(t<.80f)return lerpPin(knee,ankle,(t-.44f)/.36f);
   return lerpPin(ankle,toe,(t-.80f)/.2f);
  },[&](float t){const int j=std::clamp(int(t*24+.5f),0,24);return (rear?17.1f:13.6f)*std::max(.07f,widths[j][1]-widths[j][0]);},.84f+.075f*side*cy);
 }
 template<class Place>void cheekLayer(Part part,int side,Place place){
  const int base=int(mesh.vertices.size());
  for(int j=0;j<=4;j++)for(int i=0;i<=6;i++){
   const float u=i/6.f,v=j/4.f;
   mesh.add(part,project(skull(place(u,v))),u,v,.99f+.04f*side*cy);
   if(i&&j){const int n=base+(j-1)*7+i-1;mesh.quad(n,n+1,n+8,n+7);}
  }
 }
 void goat(){
  for(int side:{-1,1}){leg(false,side);leg(true,side);}
  volume(Barrel,{-7,0,101},111,27,64,ridge_shapes::Barrel);
  volume(Neck,{29,0,115},48,19.5f,63,ridge_shapes::Neck);
  volume(Skull,{49,0,125},52,17.1f,42,ridge_shapes::Skull,true);
  for(int side:{-1,1}){
   cheekLayer(ThroatTuft,side,[&](float u,float v){
    return Pin{48+(u-.5f)*22-1.6f*v,side*(3.3f+2.7f*std::sin(PI*u))*(1-.65f*v),101-24*v};
   });
   cheekLayer(AmberEye,side,[&](float u,float v){
    return Pin{57.8f+(u-.5f)*7.5f,side*(16.7f-3.4f*(u-.5f)+.6f*std::sin(PI*u)),113.5f-(v-.5f)*4.9f};
   });
   ribbon(Neck,8,[&](float t){return skull({35-13*t,side*(7+16*t),114+5*std::sin(t*PI)+8*t});},
    [](float t){return .48f+3.1f*std::sin(t*PI);},.93f);
   ribbon(Horn,24,[&](float t){
    return skull({46-53*t+3.1f*std::sin(t*PI),side*(8.4f+30.f*t+6.f*std::sin(t*PI)),
                  120+26*std::sin(t*PI)-11*t});
   },[](float t){return std::max(.32f,ridge_shapes::Horn[std::clamp(int(t*24+.5f),0,24)]*7.9f);},.98f+.045f*side*cy);
  }
  ribbon(Neck,9,[&](float t){return Pin{-45-10*t,0,83+bob-10*t+3*std::sin(t*PI)};},
   [](float t){return .35f+3.4f*std::sin(t*PI);},.92f);
 }
 Pin wingPin(Part part,int side,float u,float v)const{
  const bool fore=part==Forewing;
  const float imageX=fore?7+205*u:44+161*u,imageY=fore?84+130*v:194+135*v;
  const float span=(212-imageX)*.413f;
  const float length=(202-imageY)*.38f;
  const float wing=track(ridge_tracks::Wing,p.phase), tip=track(ridge_tracks::WingTip,p.phase);
  const float beat=wing+(tip-wing)*std::clamp(span/72.f,0.f,1.f);
  const float angle=(.10f+.61f*beat+.12f*p.attack)*p.carry+(.05f+.15f*std::abs(float(side)-p.flank))*p.fold;
  const float impulse=track(fore?highland_motion::WingCatch:highland_motion::WingTrail,p.fall);
  const float flutter=impulse*(side==p.flank?.25f:.39f)*(.42f+.58f*std::clamp(span/70.f,0.f,1.f));
  const float spread=1-.23f*p.fold;
  const float bow=5.8f*std::sin(PI*std::clamp(span/85.f,0.f,1.f));
  return {6+length*spread-.13f*span,side*(5+span*std::cos(angle+flutter)*spread),68+bob+.78f*length+span*std::sin(angle+flutter)+bow-(fore?0.f:3.f)};
 }
 void wing(Part part,int side){
  constexpr int across=7,along=5;const int base=int(mesh.vertices.size());
  for(int j=0;j<=along;j++)for(int i=0;i<=across;i++){
   const float u=float(i)/across,v=float(j)/along;
   const auto at=project(wingPin(part,side,u,v));
   mesh.add(part,at,u,v,.97f+.06f*(1-v)-.045f*side*cy);
   if(i&&j){const int n=base+(j-1)*(across+1)+i-1;mesh.quad(n,n+1,n+across+2,n+across+1);}
  }
 }
 void moth(){
  for(int side:{-1,1}){
   wing(Hindwing,side);wing(Forewing,side);
   for(int i=0;i<3;i++){
    const float root=8-8.f*i;
    ribbon(MothLeg,10,[&](float t){return Pin{root+3*std::sin(PI*t)-6*t,
       side*(6+(6+i)*std::sin(PI*t)+6*t),64+bob-30*t+13*p.fold*t};},
       [](float t){return 1.7f-1.08f*t;},.96f);
   }
   const int base=int(mesh.vertices.size());
   for(int j=0;j<=5;j++)for(int i=0;i<=7;i++){
    const float u=i/7.f,v=j/5.f;
    const float sourceX=149+77*u,sourceY=112+79*v;
    const float reach=(224-sourceX)*.37f;
    mesh.add(Antenna,project({17+reach*.31f,side*(3.4f+reach),79+bob+(187-sourceY)*.42f}),
             u,v,1.02f);
    if(i&&j){const int n=base+(j-1)*8+i-1;mesh.quad(n,n+1,n+9,n+8);}
   }
  }
  volume(MothAbdomen,{-15,0,70},22,8.2f,29,nullptr);
  volume(MothBody,{1,0,82},31,12,23,nullptr);
  volume(MothHead,{16,0,84},20,10.5f,16,nullptr);
 }
};
#include "ridge_highland_rig.hpp"
inline void build(Mesh& mesh,const Pose& p){
 mesh.reset();if(p.kind>=2){HighlandDrawing rig(mesh,p);rig.build();return;}
 Drawing rig(mesh,p);if(p.kind==1)rig.moth();else rig.goat();
}
}
