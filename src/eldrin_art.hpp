#pragma once
#include "tower_atmosphere.hpp"

namespace eldrin_art {
inline Texture2D paint{};
inline std::vector<unsigned char> opacity;
constexpr float Scale=.316f;
constexpr Vector2 Pivot{154.f,402.f};

inline void load(){
 paint=tower_atmosphere::texture("eldrin.png",true);
 if(!paint.id)return;
 const auto image=LoadImageFromTexture(paint);
 if(!image.data)return;
 Color* pixels=LoadImageColors(image);
 if(pixels){
  opacity.resize(size_t(paint.width)*paint.height);
  for(size_t i=0;i<opacity.size();++i)opacity[i]=pixels[i].a;
  UnloadImageColors(pixels);
 }
 UnloadImage(image);
}
inline void unload(){
 if(paint.id)UnloadTexture(paint);
 paint={};opacity.clear();
}
inline Rectangle bounds(Vector2 foot,float size){
 const float scale=size*Scale;
 return {foot.x-Pivot.x*scale,foot.y-Pivot.y*scale,paint.width*scale,paint.height*scale};
}
inline void draw(Vector2 foot,float size,float time,float casting,bool light=true){
 if(!paint.id){intro_art::mage(foot.x,foot.y,size,time,casting);return;}
 DrawTexturePro(paint,{0,0,float(paint.width),float(paint.height)},bounds(foot,size),{},0,WHITE);
 if(!light||casting<.01f)return;
 const Vector2 crystal{foot.x-33.f*size,foot.y-110.f*size};
 intro_art::glow(crystal.x,crystal.y,27*size,31*size,Fade(rgb(201,150,255),casting*.42f));
 for(int i=0;i<7;++i){
  const float a=time*(1.9f+.075f*i)+i*2.39f,spread=11.f+19.f*casting;
  const Vector2 p{crystal.x+std::cos(a)*spread,crystal.y+std::sin(a)*(spread*.69f)};
  intro_art::star(p.x,p.y,i%2?1.1f:1.75f,Fade(rgb(225,189,255),casting*.75f));
 }
}
inline bool contains(Vector2 foot,Vector2 point){
 if(opacity.empty()){
  const float dx=(point.x-foot.x+4)/30,dy=(point.y-foot.y+62)/62;
  return dx*dx+dy*dy<=1||CheckCollisionPointRec(point,{foot.x-47,foot.y-112,12,112});
 }
 const auto b=bounds(foot,1);
 const int x=int(std::floor((point.x-b.x)/Scale)),y=int(std::floor((point.y-b.y)/Scale));
 for(int dy:{-4,0,4})for(int dx:{-4,0,4}){
  const int u=x+dx,v=y+dy;
  if(u>=0&&u<paint.width&&v>=0&&v<paint.height&&opacity[v*paint.width+u]>=124)return true;
 }
 return false;
}
}
