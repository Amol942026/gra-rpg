#pragma once
#include "shadow_math.hpp"

namespace caldera_tree_fit {
constexpr int Type=VolcanoDecorationStart+1;
// Painted root collar in the 180 x 230 logical sprite, where bark meets ash.
constexpr Vector2 Collar{85.5f,194.f};
constexpr float Rows[]={0,168,188,Collar.y,205,230};

struct Mount {
 Vector2 base{};
 V slope{};
 float size=1;

 Vector2 vertex(float x,float y)const{
  const float dx=(x-Collar.x)*size,dy=(y-Collar.y)*size;
  const V offset{dx/80+dy/40,dy/40-dx/80};
  const float weight=std::clamp((y-168.f)/37.f,0.f,1.f);
  const float rise=terrain_height::PixelsPerUnit*(slope.x*offset.x+slope.y*offset.y);
  return {base.x+dx,base.y+dy-weight*rise};
 }
 Vector2 castVertex(float x,float y)const{
  const auto point=vertex(x,y);
  if(y>=Collar.y)return point;
  const float root=vertex(x,Collar.y).y;
  const auto cast=shadow_math::billboard(point.x,point.y,root);
  return {cast.x,cast.y};
 }
 Vector2 castPoint(float x,float y)const{
  const float* end=std::end(Rows);
  const float* next=std::clamp(std::upper_bound(std::begin(Rows),end,y),std::begin(Rows)+1,end-1);
  const Vector2 a=castVertex(x,next[-1]),b=castVertex(x,*next);
  const float t=(y-next[-1])/(*next-next[-1]);
  return {a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t};
 }

 Vector2 local(Vector2 point)const{
  const float x=(point.x-base.x)/size+Collar.x;
  float first=vertex(x,Rows[0]).y;
  for(size_t row=1;row<std::size(Rows);++row){
   const float second=vertex(x,Rows[row]).y;
   if(point.y>=first&&point.y<second)
    return {x,Rows[row-1]+(Rows[row]-Rows[row-1])*(point.y-first)/(second-first)};
   first=second;
  }
  return {x,-1};
 }
};

inline Mount mount(const Prop& tree,Vector2 base){
 return {base,terrain_height::gradient(WorldLocation::Volcano,tree.pos),propArtSize(tree)};
}

template<class Emit>
inline void strips(const Mount& fitted,bool upright,bool caster,Emit emit){
 const auto position=[&](float x,float y){
  return caster?fitted.castVertex(x,y):fitted.vertex(x,y);
 };
 const auto v=[&](float y){return upright?y/230.f:1.f-y/230.f;};
 for(size_t row=1;row<std::size(Rows);++row){
  const float top=Rows[row-1],bottom=Rows[row];
  emit(std::array<Vector2,4>{{position(0,top),position(0,bottom),position(180,bottom),position(180,top)}},
       std::array<Vector2,4>{{{0,v(top)},{0,v(bottom)},{1,v(bottom)},{1,v(top)}}});
 }
}

inline void draw(const Mount& fitted,Texture2D texture,bool upright,Color tint){
 rlSetTexture(texture.id);rlBegin(RL_QUADS);rlColor4ub(tint.r,tint.g,tint.b,tint.a);
 strips(fitted,upright,false,[](const auto& points,const auto& uv){
  for(int i=0;i<4;++i){rlTexCoord2f(uv[i].x,uv[i].y);rlVertex2f(points[i].x,points[i].y);}
 });
 rlEnd();rlSetTexture(0);
}

inline void contact(const Mount& fitted){
 // Low, uneven occlusion where the roots disappear into the ash.
 const Vector4 pockets[]={{83,194,30,120},{63,198,23,84},{109,198,28,92},{91,207,16,76}};
 const float shear=(fitted.slope.y-fitted.slope.x)*terrain_height::PixelsPerUnit/80;
 for(Vector4 pocket:pockets){
  const Vector2 p=fitted.vertex(pocket.x,pocket.y);
  const float projected[]={1,shear,0,0,0,.33f,0,0,0,0,1,0,p.x,p.y,0,1};
  rlPushMatrix();rlMultMatrixf(projected);
  DrawCircleGradient(0,0,pocket.z*fitted.size,{22,16,18,static_cast<unsigned char>(pocket.w)},{22,16,18,0});
  rlPopMatrix();
 }
}
}
