#pragma once
#include "shadow_math.hpp"

namespace tree_wind {inline bool moves(int type);}
namespace caldera_tree_fit {
// The hollow trunk runs diagonally away from the viewer. Trace the bark
// beneath the moss, rather than the tips of the leaves hanging over it.
// Coordinates are in the same 180 x 230 cell as the colour and picking data.
inline constexpr marsh_footprints::Foot logFeet[]={
 {45,201,15,8},{64,204,24,12},{90,193,31,16},{112,182,27,13},{135,168,18,9}
};
inline constexpr auto logProfile=marsh_footprints::profile(logFeet,.70f,0.f);
inline void logContact(const Prop& p,Vector2 at){
 const float size=propArtSize(p);
 const ground_support::Surface surface(p.pos,at);
 for(const auto& foot:logFeet){
  const float dx=(foot.x-90)*size,dy=(foot.y-propFootRow(p.type))*size;
  const V anchor=p.pos+V{dx/80+dy/40,dy/40-dx/80};
  ground_support::contact(anchor,surface.sample(dx,dy),foot.rx*size,foot.ry*size,185);
 }
}
constexpr int Type=VolcanoDecorationStart+1;
constexpr Vector2 Collar{85.5f,194.f};
inline bool supports(int type){
 if(volcanoSceneryProp(type)||(type>=VolcanoDecorationStart&&type<MarshPropStart))return true;
 // Animated plants, the portal and the mirrors have their own deformation
 // and opacity caches. The marsh has bespoke footprints on a flat plane.
 if(type==13||tree_wind::moves(type))return false;
 if(type>=RidgePropStart)return type!=RidgeMirror&&type!=RidgeRefuge&&type!=RidgeDome;
 return type<VolcanoDecorationStart;
}
// The painted contact plane in a 180 x 230 cell. The two piers of the arch
// stand at different depths, on opposite sides of its transparent opening.
inline Vector2 anchor(int type){
 if(volcanoSceneryProp(type))return {90,202};
 if(type<VolcanoDecorationStart||type>=MarshPropStart)return {90,propFootRow(type)};
 constexpr Vector2 feet[]={{90,199},Collar,{90,200},{90,198},{90,186},
                           {90,200},{90,200},{90,200},{94,204}};
 return feet[type-VolcanoDecorationStart];
}

struct Mount {
 Vector2 base{},foot{};
 V slope{};
 float size=1;
 int type=-1;
 static constexpr int Cols=7,Rows=5;
 float xs[Cols]{},ys[Rows]{};
 float rise[Rows][Cols]{};
 float height=230;
 Vector2 grid(int i,int j,bool caster)const{
  const float x=base.x+(xs[i]-foot.x)*size,y=base.y+(ys[j]-foot.y)*size-rise[j][i];
  if(!caster||j>=3)return {x,y};
  const auto p=shadow_math::billboard(x,y,base.y-rise[3][i]);
  return {p.x,p.y};
 }
 // Invert the very same two triangles as RL_QUADS, including the diagonal.
 static Vector2 lerp(Vector2 a,Vector2 b,float f){return {a.x+(b.x-a.x)*f,a.y+(b.y-a.y)*f};}
 int column(float x)const{return std::clamp(int(std::upper_bound(xs,xs+Cols,x)-xs)-1,0,Cols-2);}
 Vector2 sample(float x,float y,bool caster)const{
  const int i=column(x),j=std::clamp(int(std::upper_bound(ys,ys+Rows,y)-ys)-1,0,Rows-2);
  const float u=(x-xs[i])/(xs[i+1]-xs[i]),v=(y-ys[j])/(ys[j+1]-ys[j]);
  const auto a=grid(i,j,caster),b=grid(i+1,j+1,caster),c=u<v?grid(i,j+1,caster):grid(i+1,j,caster);
  const float f=std::min(u,v),g=std::abs(v-u);
  return {a.x+(b.x-a.x)*f+(c.x-a.x)*g,a.y+(b.y-a.y)*f+(c.y-a.y)*g};
 }
 Vector2 vertex(float x,float y)const{return sample(x,y,false);}
 Vector2 castPoint(float x,float y)const{return sample(x,y,true);}
 Vector2 local(Vector2 point)const{
  const float x=(point.x-base.x)/size+foot.x;
  if(x<0||x>=180)return {x,-1};
  const int i=column(x);
  const float u=(x-xs[i])/(xs[i+1]-xs[i]);
  float top=lerp(grid(i,0,false),grid(i+1,0,false),u).y;
  for(int j=0;j<Rows-1;j++){
   const float bottom=lerp(grid(i,j+1,false),grid(i+1,j+1,false),u).y;
   if(point.y>=top&&point.y<bottom){
    const float mid=lerp(grid(i,j,false),grid(i+1,j+1,false),u).y;
    const float t=point.y<mid?u*(point.y-top)/(mid-top):u+(1-u)*(point.y-mid)/(bottom-mid);
    return {x,ys[j]+(ys[j+1]-ys[j])*t};
   }
   top=bottom;
  }
  return {x,-1};
 }
};

// A single world sample per vertex, relative to the object rather than the
// camera. Only the bottom apron follows the depth of the ground, keeping the
// upper masonry rigid. Preserve row order even beside a steep stair edge.
inline void conform(Mount& m,V pos){
 const float centre=terrain_height::pixels(game.location,pos);
 if(m.type==ForestDecorationStart){
  // The cut end and the buried end stand at different depths. Move whole
  // cross sections together to preserve the diameter of the trunk.
  for(int i=0;i<Mount::Cols;i++){
   const float x=m.xs[i];
   const float dx=(x-m.foot.x)*m.size;
   const float dy=(marsh_footprints::groundRow(logProfile,x)-m.foot.y)*m.size;
   const float rise=terrain_height::pixels(game.location,pos+V{dx/80+dy/40,dy/40-dx/80})-centre;
   for(auto& row:m.rise)row[i]=rise;
  }
  return;
 }
 for(int i=0;i<Mount::Cols;++i){
  const float dx=(m.xs[i]-m.foot.x)*m.size;
  const float pier=m.type==VolcanoDecorationStart+4?-.28f*dx:0.f;
  const auto height=[&](float dy){
   const V offset{dx/80+dy/40,dy/40-dx/80};
   return terrain_height::pixels(game.location,pos+offset)-centre;
  };
  const float band=(m.ys[3]-m.ys[1])*m.size,depth=(m.height-m.foot.y)*m.size;
  m.rise[3][i]=std::clamp(height(pier),-band*.85f,band*.85f);
  m.rise[2][i]=m.rise[3][i]*(m.ys[2]-m.ys[1])/(m.ys[3]-m.ys[1]);
  m.rise[4][i]=std::min(height(pier+depth),m.rise[3][i]+.83f*depth);
 }
}

inline Mount mount(const Prop& p,Vector2 base){
 // The height field and the foot of a prop do not move with the camera.
 // Share those samples between the contact, colour and hit-test passes.
 // Compare the entire key so an occupied slot or a newly loaded game can
 // only cause a resample, never reuse another prop's footprint.
 struct Entry {V position{};Mount shape{};WorldLocation realm{};};
 static std::array<Entry,512> entries{};
 const unsigned slot=(unsigned(int(p.pos.x*8))*73856093u ^ unsigned(int(p.pos.y*8))*19349663u ^ unsigned(p.type)*83492791u);
 auto& entry=entries[(slot^(slot>>16))%entries.size()];
 const float size=propArtSize(p);
 if(!flatGroundProjection&&entry.realm==game.location&&entry.shape.type==p.type&&entry.shape.size==size&&
    entry.position.x==p.pos.x&&entry.position.y==p.pos.y){
  Mount m=entry.shape;m.base=base;return m;
 }
 const Vector2 a=anchor(p.type);
 Mount m{base,a,{},size,p.type,
         {0,30,60,a.x,120,150,180},{0,a.y-62,a.y-19,a.y,230}};
 if(p.type==ForestDecorationStart){
  static_assert(std::size(logFeet)==Mount::Cols-2);
  for(int i=1;i<Mount::Cols-1;i++)m.xs[i]=logFeet[i-1].x;
 }
 // The sun mask is drawn on a flat map, then bent by terrain_surface once.
 if(flatGroundProjection)return m;
 m.slope=terrain_height::gradient(game.location,p.pos);
 conform(m,p.pos);
 entry={p.pos,m,game.location};
 return m;
}

template<class Emit>
inline void strips(const Mount& m,bool upright,bool caster,Emit emit,Rectangle uv={0,0,1,1}){
 const auto tex=[&](int i,int j){
  const float v=m.ys[j]/m.height;
  return Vector2{uv.x+uv.width*m.xs[i]/180,uv.y+uv.height*(upright?v:1-v)};
 };
 for(int j=0;j<m.Rows-1;++j)for(int i=0;i<m.Cols-1;++i){
  emit(std::array<Vector2,4>{{m.grid(i,j,caster),m.grid(i,j+1,caster),m.grid(i+1,j+1,caster),m.grid(i+1,j,caster)}},
       std::array<Vector2,4>{{tex(i,j),tex(i,j+1),tex(i+1,j+1),tex(i+1,j)}});
 }
}
inline void draw(const Mount& m,Texture2D texture,bool upright,Color tint,Rectangle uv={0,0,1,1}){
 rlSetTexture(texture.id);rlBegin(RL_QUADS);rlColor4ub(tint.r,tint.g,tint.b,tint.a);
 strips(m,upright,false,[](const auto& points,const auto& uv){
  for(int i=0;i<4;++i){rlTexCoord2f(uv[i].x,uv[i].y);rlVertex2f(points[i].x,points[i].y);}
 },uv);
 rlEnd();rlSetTexture(0);
}

// Adapt the same two-triangle projection to atlas cells with a different
// aspect ratio. Inventory thumbnails and the flat sun mask bypass it.
struct Foundation {
 Rectangle rect;
 Mount m;
 bool raised;
 Foundation(V pos,Vector2 p,Rectangle area,float band):rect(area),raised(!flatGroundProjection&&!game.inMarsh()){
  if(!raised)return;
  m.base=p;m.size=rect.width/180;m.foot={90,(p.y-rect.y)/m.size};m.height=rect.height/m.size;
  for(int i=0;i<Mount::Cols;i++)m.xs[i]=i*30.f;
  m.ys[1]=m.foot.y-band/m.size;m.ys[2]=m.foot.y-band*.35f/m.size;
  m.ys[3]=m.foot.y;m.ys[4]=m.height;
  conform(m,pos);
 }
 Vector2 unproject(Vector2 point)const{
  if(!raised)return point;
  const Vector2 uv=m.local(point);
  return {rect.x+uv.x*m.size,rect.y+uv.y*m.size};
 }
 void paint(Texture2D tex,Rectangle frame,Color tint)const{
  if(!raised){DrawTexturePro(tex,frame,rect,{},0,tint);return;}
  draw(m,tex,true,tint,{frame.x/tex.width,frame.y/tex.height,frame.width/tex.width,frame.height/tex.height});
 }
};

// Same 36 triangles as DrawCircleGradient. The slope is a shear on
// screen, so all of the contact shadows can share the same batch.
inline void gradient(Vector2 center,float radius,float shear,unsigned char a){
 static const auto unit=[]{
  std::array<Vector2,37> ring;
  for(int i=0;i<=36;++i)ring[i]={std::cos((i*10)*DEG2RAD),std::sin((i*10)*DEG2RAD)};
  return ring;
 }();
 std::array<Vector2,37> rim;
 for(int i=0;i<=36;++i){
  const float x=unit[i].x*radius,y=unit[i].y*radius;
  rim[i]={x+center.x,(x*shear+y*.33f)+center.y};
 }
 rlBegin(RL_TRIANGLES);
 for(int i=0;i<36;++i){
  rlColor4ub(20,15,18,a);rlVertex2f(center.x,center.y);
  rlColor4ub(20,15,18,0);rlVertex2f(rim[i+1].x,rim[i+1].y);rlVertex2f(rim[i].x,rim[i].y);
 }
 rlEnd();
}
inline void contact(const Mount& m){
 const auto pocket=[&](float x,float y,float radius,unsigned char alpha){
  const Vector2 p=m.vertex(x,y);
  const float shear=(m.vertex(x+8,y).y-m.vertex(x-8,y).y)/(16*m.size);
  gradient(p,radius*m.size,shear,alpha);
 };
 if(m.type==VolcanoDecorationStart+4){
  pocket(55,196,33,193);pocket(126,177,30,187);
 }else{
  const float w=m.type==Type?30:m.type==VolcanoLandmarkStart+3?22:m.type>=VolcanoLandmarkStart?49:37;
  const auto a=m.foot;
  pocket(a.x,a.y,w,164);pocket(a.x-w*.53f,a.y+3,w*.8f,111);pocket(a.x+w*.59f,a.y+2,w*.87f,116);
  pocket(a.x+2,a.y+8,w*.64f,83);
  // The lantern has a narrow plinth with a projecting front lip.
  if(m.type==VolcanoLandmarkStart+3)pocket(a.x,a.y+3,19,150);
 }
}
}
