#pragma once
#include "marsh_leech_gait.hpp"
#include "sprite_mesh_stream.hpp"
#include "generated/marsh_melee_data.hpp"
#include "marsh_death_pose.hpp"

namespace marsh_art::leech {
constexpr int Species=MarshLeech-PeatToad, Bearings=128, Phases=24, Parts=29, Paints=4;
struct Box {std::uint16_t x,y,w,h;};
struct Part {
 std::array<Vector2,4> corners;
 float shade;
 std::uint16_t paint,upper,lower,segment;
};
struct Key {float x,y,c,s,a,b,k;};
static_assert(sizeof(Box)==8&&sizeof(Part)==44&&sizeof(Key)==28);
struct Pass {int part;bool upper;};
inline std::array<Box,Paints> boxes{};
inline std::array<Part,Parts> parts{};
inline std::array<Pass,2*Parts> passes{};
inline std::vector<Key> keys;
inline std::vector<unsigned char> alpha;
inline Texture2D ink{};

inline bool ready(){return ink.id!=0;}
inline void unload(){
 if(ink.id)UnloadTexture(ink);
 ink={};keys.clear();alpha.clear();
}
inline void load(){
 constexpr const char* base="assets/media/mokradla-obrot/leech-crawl.bin";
 if(!FileExists(base))return;
 int size=0;
 auto* data=LoadFileData(base,&size);
 constexpr int count=Bearings*Phases*Parts;
 constexpr int header=12, offset=header+sizeof(boxes)+sizeof(parts);
 std::uint16_t shape[4]{};
 if(data&&size>=header)std::memcpy(shape,data+4,sizeof(shape));
 const bool legacy=data&&size>=header&&std::memcmp(data,"MLC1",4)==0;
 const bool tracked=data&&size>=header&&std::memcmp(data,"MLC2",4)==0;
 if(!data||size!=offset+count*int(sizeof(Key))||(!legacy&&!tracked)||
    shape[0]!=Parts||shape[1]!=Bearings||shape[2]!=Phases||shape[3]!=Paints){
  if(data)UnloadFileData(data);
  return;
 }
 std::memcpy(boxes.data(),data+header,sizeof(boxes));
 std::memcpy(parts.data(),data+header+sizeof(boxes),sizeof(parts));
 keys.resize(count);
 std::memcpy(keys.data(),data+offset,count*sizeof(Key));
 UnloadFileData(data);
 if(legacy){
  int index=0;
  for(int ring=0;ring<marsh_leech::Rings;ring++){
   parts[index++].segment=ring;
   if(ring%2==0&&ring<marsh_leech::Rings-2)parts[index++].segment=ring;
  }
  parts[index].segment=marsh_leech::Rings;
 }
 std::array<bool,2*Parts> used{};
 for(int i=0;i<Parts;i++){
  const auto& part=parts[i];
  if(part.paint>=Paints||part.upper>=passes.size()||part.lower>=part.upper||
     used[part.lower]||used[part.upper]||part.segment>marsh_leech::Rings||
     !(part.shade>0.f&&part.shade<=1.f)){
   unload();return;
  }
  if(!std::all_of(part.corners.begin(),part.corners.end(),[](Vector2 p){
       return std::abs(p.x)<100.f&&std::abs(p.y)<100.f;
      })){unload();return;}
  used[part.lower]=used[part.upper]=true;
  passes[part.lower]={i,false};passes[part.upper]={i,true};
 }
 if(!std::all_of(keys.begin(),keys.end(),[](const Key& k){
     return std::abs(k.x)<120.f&&std::abs(k.y)<120.f&&std::abs(std::hypot(k.c,k.s)-1.f)<.001f&&
            std::abs(k.a)<=1.001f&&std::abs(k.b)<=1.001f&&std::abs(k.k)<=1.001f;
    })){unload();return;}
 Image source=LoadImage("assets/media/mokradla-obrot/leech-parts.png");
 if(!source.data){unload();return;}
 const bool valid=source.width<=2048&&source.height<=2048&&
  std::all_of(boxes.begin(),boxes.end(),[&](Box r){
   return r.w>1&&r.h>1&&r.x>0&&r.y>0&&r.x+r.w<source.width&&r.y+r.h<source.height;
  });
 if(valid){
  ImageFormat(&source,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  ink=LoadTextureFromImage(source);
  if(ink.id){
   SetTextureFilter(ink,TEXTURE_FILTER_BILINEAR);
   const auto* pixels=static_cast<const Color*>(source.data);
   alpha.resize(source.width*source.height);
   std::transform(pixels,pixels+alpha.size(),alpha.begin(),[](Color px){return px.a;});
  }
 }
 UnloadImage(source);
 if(!ink.id)unload();
}

inline Key mix(Key a,Key b,float t){
 const auto i=[&](float x,float y){return x+(y-x)*t;};
 return {i(a.x,b.x),i(a.y,b.y),i(a.c,b.c),i(a.s,b.s),i(a.a,b.a),i(a.b,b.b),i(a.k,b.k)};
}
inline std::array<Key,Parts> pose(float facing,float phase,float weight=1.f,const marsh_leech::Spine* spine=nullptr){
 const int step=int(std::floor(phase*Phases));
 const float phaseBlend=phase*Phases-step;
 const auto row=[&](int b,int t){
  return &keys[((b+Bearings)%Bearings*Phases+(t+Phases)%Phases)*Parts];
 };
 std::array<Key,Parts> result{};
 constexpr float RadiansToKeys=Bearings/(2.f*AnimationPi);
 constexpr float ActorScale=marsh_leech::PaintScale/1.51f;
 for(int i=0;i<Parts;i++){
  const auto* joint=spine&&parts[i].segment<marsh_leech::Rings?&spine->rings[parts[i].segment]:nullptr;
  const float direction=joint?joint->yaw*RadiansToKeys:facing;
  const int bearing=int(std::floor(direction));
  const float yawBlend=direction-bearing;
  const Key *a=row(bearing,step),*b=row(bearing,step+1),*c=row(bearing+1,step),*d=row(bearing+1,step+1);
  auto k=mix(mix(a[i],b[i],phaseBlend),mix(c[i],d[i],phaseBlend),yawBlend);
  if(weight<1.f)k=mix(mix(row(bearing,0)[i],row(bearing+1,0)[i],yawBlend),k,weight);
  if(joint){
   const auto base=marsh_leech::project(joint->local.x,joint->local.y,marsh_leech::axis(joint->yaw));
   k.x+=(joint->point.x-base.x)/ActorScale;
   k.y+=(joint->point.y-base.y)/ActorScale;
  }
  const float norm=std::hypot(k.c,k.s);
  k.c/=norm;k.s/=norm;result[i]=k;
 }
 return result;
}

inline void bite(std::array<Key,Parts>& shape,float facing,float phase,float amount=1.f){
 const float key=std::clamp(phase,0.f,1.f)*(std::size(melee_data::Leech)-1);
 const int i=std::min(int(key),int(std::size(melee_data::Leech))-2);
 const auto a=melee_data::Leech[i],b=melee_data::Leech[i+1];
 const float t=key-i;
 const float squeeze=a.squeeze+(b.squeeze-a.squeeze)*t;
 const float reach=a.reach+(b.reach-a.reach)*t;
 const float lift=a.lift+(b.lift-a.lift)*t;
 const auto axis=marsh_leech::axis(facing*(2.f*AnimationPi/Bearings));
 constexpr float PaintToRig=1.51f,tail=-28.f*PaintToRig;
 for(int j=0;j<Parts;j++){
  const int ring=parts[j].segment;
  const bool mouth=ring==marsh_leech::Rings;
  const float station=mouth?0.f:float(ring)/(marsh_leech::Rings-1);
  const float forward=mouth?31.f*PaintToRig:marsh_leech::ringLocal(station,0.f).x*
                                            (PaintToRig/marsh_leech::PaintScale);
  // Move the ring joints toward the planted tail, then drive the mouth out.
  // The painted plates retain their size and their UVs.
  const auto offset=marsh_leech::project(squeeze*(tail-forward)+reach*(1.f-station),0.f,axis);
  shape[j].x+=amount*offset.x;
  shape[j].y+=amount*(offset.y-lift*(1.f-station)*(1.f-station));
 }
}

inline ActorFacing fallOffset(float station,ActorFacing axis,float side,float curl){
 const float trailing=.72f*std::sin(AnimationPi*station)+.55f*station*station;
 return marsh_leech::project(.20f*curl*(station-.5f),side*curl*trailing,axis);
}

inline void settle(std::array<Key,Parts>& shape,float facing,float phase,float side){
 const auto [mouth,belly,curl]=fall::sample(fall::Leech,phase);
 const auto axis=marsh_leech::axis(facing*(2.f*AnimationPi/Bearings));
 const auto straight=marsh_leech::project(-91.f,0.f,axis);
 for(int i=0;i<Parts;i++){
  const int ring=parts[i].segment;
  const float station=ring==marsh_leech::Rings?0.f:float(ring)/(marsh_leech::Rings-1);
  const auto drift=fallOffset(station,axis,side,curl);
  const float slope=.72f*AnimationPi*std::cos(AnimationPi*station)+1.10f*station;
  const auto tangent=marsh_leech::project(-91.f+.20f*curl,side*curl*slope,axis);
  const float angle=std::clamp(std::atan2(straight.x*tangent.y-straight.y*tangent.x,
                                        straight.x*tangent.x+straight.y*tangent.y),-.32f,.32f);
  const float c=std::cos(angle),s=std::sin(angle),head=1.f-station;
  auto& k=shape[i];
  const float oldCos=k.c;
  k.c=c*oldCos-s*k.s;
  k.s=s*oldCos+c*k.s;
  k.x+=drift.x;
  k.y+=drift.y+mouth*head*head+belly*std::sin(AnimationPi*station);
 }
}
constexpr Vector2 UV[]={{0,0},{0,1},{1,1},{1,0}};
struct Vertex {Vector2 point,uv;};

template<class Project>inline void draw(const std::array<Key,Parts>& pose,Color tint,int mode,Project project){
 rlCheckRenderBatchLimit(12*int(passes.size()));
 sprite_stream::beginTriangles(ink.id);
 for(const auto pass:passes){
  const auto& part=parts[pass.part];
  const auto& k=pose[pass.part];
  const auto distance=[&](Vector2 uv){
   const float v=k.a*uv.x+k.b*(1.f-uv.y)+k.k;
   return pass.upper?v:-v;
  };
  const float shade=mode==0?part.shade:1.f;
  rlColor4ub(static_cast<unsigned char>(tint.r*shade),static_cast<unsigned char>(tint.g*shade),
             static_cast<unsigned char>(tint.b*shade),tint.a);
  const auto box=boxes[part.paint];
  const auto emit=[&](Vertex v){
   const auto p=project(Vector2{k.x+k.c*v.point.x-k.s*v.point.y,k.y+k.s*v.point.x+k.c*v.point.y});
   rlTexCoord2f((box.x+box.w*v.uv.x)/ink.width,(box.y+box.h*v.uv.y)/ink.height);
   rlVertex2f(p.x,p.y);
  };
  // Clipping each source triangle keeps the same UV mapping on both sides.
  for(int diagonal:{1,2}){
   const int indices[]={0,diagonal,diagonal+1};
   std::array<Vertex,4> polygon{};
   int count=0;
   for(int side=0;side<3;side++){
    const int i=indices[side],j=indices[(side+1)%3];
    const float a=distance(UV[i]),b=distance(UV[j]);
    if(a>=0.f)polygon[count++]={part.corners[i],UV[i]};
    if((a<0.f&&b>0.f)||(a>0.f&&b<0.f)){
     const float t=a/(a-b);
     const auto mix2=[&](Vector2 x,Vector2 y){return Vector2{x.x+(y.x-x.x)*t,x.y+(y.y-x.y)*t};};
     polygon[count++]={mix2(part.corners[i],part.corners[j]),mix2(UV[i],UV[j])};
    }
   }
   for(int i=1;i+1<count;i++){emit(polygon[0]);emit(polygon[i]);emit(polygon[i+1]);}
  }
 }
 rlEnd();rlSetTexture(rlGetTextureIdDefault());
}

inline bool hit(const std::array<Key,Parts>& pose,Vector2 point){
 std::array<float,2*Parts> coverage{};
 for(int i=0;i<Parts;i++){
  const auto& k=pose[i];
  const float dx=point.x-k.x,dy=point.y-k.y;
  const Vector2 q{k.c*dx+k.s*dy,-k.s*dx+k.c*dy};
  const auto& part=parts[i];
  const auto box=boxes[part.paint];
  for(int j:{1,2}){
   const auto a=part.corners[0],b=part.corners[j],c=part.corners[j+1];
   const float bx=b.x-a.x,by=b.y-a.y,cx=c.x-a.x,cy=c.y-a.y;
   const float det=bx*cy-by*cx,x=q.x-a.x,y=q.y-a.y;
   const float u=(x*cy-y*cx)/det,v=(bx*y-by*x)/det;
   if(u<0.f||v<0.f||u+v>1.f)continue;
   const float sx=u*UV[j].x+v*UV[j+1].x,sy=u*UV[j].y+v*UV[j+1].y;
   const float tx=box.x+box.w*sx-.5f,ty=box.y+box.h*sy-.5f;
   const int x0=int(tx),y0=int(ty);
   const float fx=tx-x0,fy=ty-y0;
   const auto at=[&](int x,int y){return alpha[y*ink.width+x]/255.f;};
   const float top=at(x0,y0)*(1.f-fx)+at(x0+1,y0)*fx;
   const float bottom=at(x0,y0+1)*(1.f-fx)+at(x0+1,y0+1)*fx;
   coverage[k.a*sx+k.b*(1.f-sy)+k.k>=0.f?part.upper:part.lower]=top*(1.f-fy)+bottom*fy;
   break;
  }
 }
 float opacity=0.f;
 for(float a:coverage)opacity=a*a+opacity*(1.f-a);
 return opacity>=8.f/255.f;
}
}
