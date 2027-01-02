#pragma once
#include "generated/charmer_motion.hpp"

namespace charmer_art {
inline Texture2D body{};
inline std::vector<unsigned char> coverage;
constexpr int Width=224,Height=340,Pitch=232;
constexpr float Scale=.28f;
inline void load(){
 Image sheet=LoadImage("assets/media/samir/samir-idle.png");
 if(!sheet.data)return;
 if(sheet.width==Pitch*4&&sheet.height==Height+8){
  ImageFormat(&sheet,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  body=LoadTextureFromImage(sheet);
  coverage.resize(sheet.width*sheet.height);
  for(size_t i=0;i<coverage.size();i++)coverage[i]=static_cast<const Color*>(sheet.data)[i].a;
  GenTextureMipmaps(&body);SetTextureFilter(body,TEXTURE_FILTER_TRILINEAR);
  rlTextureParameters(body.id,RL_TEXTURE_MIPMAP_BIAS_RATIO,-48);
 }
 UnloadImage(sheet);
}
inline void unload(){if(body.id)UnloadTexture(body);body={};coverage.clear();}
// Four rigid plates. Transform, picking and shadow all share the same clock.
struct Pose {
 Vector2 center[4];
 float angle[4]{};
 Pose(Vector2 foot,float time){
  constexpr auto& frames=charmer_motion::Idle;
  const float f=std::fmod(std::max(0.f,time),4.8f)*64/4.8f;
  const int i=std::min(63,int(f));
  auto at=[&](int k){return frames[i][k]+(frames[i+1][k]-frames[i][k])*(f-i);};
  center[0]={foot.x+13*Scale,foot.y-151*Scale};
  for(int n=1;n<4;++n){
   const int k=3*n-3;
   center[n]={center[0].x+at(k)*Scale,center[0].y+at(k+1)*Scale};
   angle[n]=at(k+2);
  }
 }
};
inline bool contains(Vector2 foot,Vector2 point,float time){
 if(!body.id)return false;
 Pose pose(foot,time);
 for(int n=0;n<4;n++){
  const float x=(point.x-pose.center[n].x)/Scale,y=(point.y-pose.center[n].y)/Scale;
  const float a=pose.angle[n]*DEG2RAD,c=std::cos(a),s=std::sin(a);
  const int u=int(std::floor(Width/2+c*x+s*y)),v=int(std::floor(Height/2+c*y-s*x));
  if(u>=0&&v>=0&&u<Width&&v<Height&&coverage[(4+v)*body.width+n*Pitch+4+u]>=40)return true;
 }
 return false;
}
inline void draw(Vector2 foot,float time){
 if(!body.id)return;
 Pose pose(foot,time);
 for(int n=0;n<4;++n){
  const Rectangle r{pose.center[n].x,pose.center[n].y,Width*Scale,Height*Scale};
  DrawTexturePro(body,{float(4+n*Pitch),4,Width,Height},r,{r.width/2,r.height/2},pose.angle[n],WHITE);
 }
}
}
