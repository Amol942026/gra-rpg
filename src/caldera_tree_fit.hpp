#pragma once
#include "shadow_math.hpp"

namespace caldera_tree_fit {
constexpr int Type=VolcanoDecorationStart+1;
constexpr Vector2 Collar{85.5f,194.f};
inline bool supports(int type){
 return volcanoSceneryProp(type)||(type>=VolcanoDecorationStart&&type<MarshPropStart);
}
// The painted contact plane in a 180 x 230 cell. The two piers of the arch
// stand at different depths, on opposite sides of its transparent opening.
inline Vector2 anchor(int type){
 if(volcanoSceneryProp(type))return {90,202};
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

inline Mount mount(const Prop& p,Vector2 base){
 const Vector2 a=anchor(p.type);
 Mount m{base,a,terrain_height::gradient(WorldLocation::Volcano,p.pos),propArtSize(p),p.type,
         {0,30,60,a.x,120,150,180},{0,a.y-62,a.y-19,a.y,230}};
 // The sun mask is drawn on a flat map, then bent by terrain_surface once.
 if(flatGroundProjection)return m;
 const float centre=terrain_height::pixels(WorldLocation::Volcano,p.pos);
 // Leave the upright part rigid. Sample the curved ground at the footprint
 // and follow its depth only in the short skirt of ash below the object.
 for(int i=0;i<m.Cols;++i){
  const float dx=(m.xs[i]-a.x)*m.size;
  const float pier=p.type==VolcanoDecorationStart+4?-.28f*dx:0.f;
  const auto height=[&](float dy){
   const V offset{dx/80+dy/40,dy/40-dx/80};
   return terrain_height::pixels(WorldLocation::Volcano,p.pos+offset)-centre;
  };
  m.rise[3][i]=height(pier);
  m.rise[2][i]=m.rise[3][i]*.81f;
  m.rise[4][i]=height(pier+(230-a.y)*m.size);
 }
 return m;
}

template<class Emit>
inline void strips(const Mount& m,bool upright,bool caster,Emit emit,Rectangle uv={0,0,1,1}){
 const auto tex=[&](int i,int j){
  const float v=m.ys[j]/230;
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

inline void contact(const Mount& m){
 const auto pocket=[&](float x,float y,float radius,unsigned char alpha){
  const Vector2 p=m.vertex(x,y);
  const float shear=(m.vertex(x+8,y).y-m.vertex(x-8,y).y)/(16*m.size);
  const float projected[]={1,shear,0,0,0,.33f,0,0,0,0,1,0,p.x,p.y,0,1};
  rlPushMatrix();rlMultMatrixf(projected);
  DrawCircleGradient(0,0,radius*m.size,{20,15,18,alpha},{20,15,18,0});
  rlPopMatrix();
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
