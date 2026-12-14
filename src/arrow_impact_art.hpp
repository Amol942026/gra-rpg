#pragma once
#include "arrow_impact_motion.hpp"

// The Blender layers share a single atlas and the hit's projected anchor.
// Sample the curves between frames. Never blend two copies of a graphic.
namespace arrow_impact_art {
using namespace arrow_impact_motion;
static_assert(EnchantedImpactLife==float(Frames-1)/Rate);
inline Texture2D atlas{};
constexpr int Cell=256;

inline void load(){
 if(atlas.id)return;
 inventory_icons::loadAtlas(atlas,"assets/media/arrow-impacts/impact.png",3*Cell,Cell);
 if(atlas.id){GenTextureMipmaps(&atlas);SetTextureFilter(atlas,TEXTURE_FILTER_TRILINEAR);}
}
inline void unload(){if(atlas.id)UnloadTexture(atlas);atlas={};}

inline Pose sample(int layer,float t){
 const float frame=std::clamp(t,0.f,1.f)*(Frames-1);
 const int i=std::min(int(frame),Frames-2);
 const auto& a=Keys[i][layer];const auto& b=Keys[i+1][layer];
 auto mix=[f=frame-i](float x,float y){return x+(y-x)*f;};
 return {mix(a.x,b.x),mix(a.y,b.y),mix(a.w,b.w),mix(a.h,b.h),mix(a.angle,b.angle),mix(a.alpha,b.alpha)};
}

inline void layers(Vector2 p,int cell,int first,int count,float t,float scale,float turn){
 if(!atlas.id)return;
 const float c=std::cos(turn),s=std::sin(turn);
 for(int layer=first;layer<first+count;++layer){
  const auto k=sample(layer,t);
  if(k.alpha<.004f)continue;
  const float w=k.w*scale,h=k.h*scale;
  const Rectangle dst{p.x+(c*k.x-s*k.y)*scale,p.y+(c*k.y+s*k.x)*scale,w,h};
  const bool leftWing=layer==5;
  DrawTexturePro(atlas,{float(cell*Cell),0,leftWing?-float(Cell):float(Cell),Cell},
                 dst,{w*.5f,h*.5f},k.angle+turn*RAD2DEG,Fade(WHITE,k.alpha));
 }
}
inline void halo(Vector2 p,float size,Color tint,float opacity){
 if(ridge_art::glow.id&&opacity>.003f)ridge_art::radiance(p,size,size,Fade(tint,opacity));
}
inline void bramble(Vector2 p,float t,float scale,float heading){
 const float turn=.24f*std::cos(heading);
 layers(p,0,0,3,t,scale,turn);
 // Detached leaves swing around their midrib before drifting below the stems.
 for(int i=0;i<10;++i){
  float u=(t-.028f*(i%5))/(1.f-.028f*(i%5));
  if(u<=0)continue;
  const float a=turn+i*2.4f, travel=(11+u*(2-u)*(29+5*(i%4)))*scale;
  const float x=p.x+std::cos(a)*travel+3*std::sin(7*u+i);
  const float y=p.y+std::sin(a)*travel*.73f+(47*u*u-34*u)*scale;
  const float curl=a+u*(i%2?-6:5),c=std::cos(curl),s=std::sin(curl);
  const float r=(3.f+i%3)*scale*(1-.38f*u),w=r*(.18f+.36f*std::abs(std::cos(i+9*u)));
  const float alpha=std::min(1.f,4*u)*(1-u*u);
  const Vector2 tip{x+c*r,y+s*r},base{x-c*r,y-s*r};
  poly({base,{x+s*w,y-c*w},tip},Fade(rgb(208,248,80),alpha));
  poly({base,{x-s*w,y+c*w},tip},Fade(rgb(103,173,39),alpha));
 }
}
inline void moonlight(Vector2 p,float t,float scale,float heading){
 const float turn=heading+.45f;
 layers(p,1,3,2,t,scale,turn);
 // Stars follow the rotating outside edge and wink out independently.
 for(int i=0;i<8;i++){
  const float u=(t-.052f*i)/.63f;
  if(u<=0||u>=1)continue;
  const float a=turn+1.32f+i*.91f+.91f*u;
  const float radius=(22+4*(i%3)+16*u)*scale;
  const Vector2 q{p.x+radius*std::cos(a),p.y+radius*std::sin(a)};
  const float pulse=std::sin(PI*u),r=(3.f+(i%3)*1.5f)*pulse*scale;
  halo(q,r*4,rgb(62,185,255),pulse*.82f);
  const Color white=Fade(rgb(210,250,255),pulse);
  diamond(q.x,q.y,r,1.f,white);diamond(q.x,q.y,1.f,r*1.35f,white);
 }
}
inline void phoenix(Vector2 p,float t,float scale){
 layers(p,2,5,2,t,scale,0);
 // Fire sheds embers in two different fans while the wings rise.
 for(int i=0;i<20;i++){
  const float delay=(i%7)*.043f,u=(t-delay)/(1-delay);
  if(u<=0)continue;
  const float x=(i%2?1.f:-1.f)*((9+(i*13)%47)*u*(2-u)+3*std::sin(i+6*u));
  const float y=5-u*(25+(i*19)%45)-7*u*u;
  const Vector2 q{p.x+x*scale,p.y+y*scale};
  const float alpha=std::min(1.f,u*6)*(1-u*u),r=(1.f+(i%4)*.36f)*scale;
  halo(q,6*r,rgb(255,73,11),alpha*.7f);
  diamond(q.x,q.y,r*.65f,r*(2-u),Fade(i%3?rgb(255,176,45):rgb(255,244,142),alpha));
 }
}
inline void draw(const CombatImpact& impact,Vector2 p,float heading,float t){
 const float scale=impact.critical?1.12f:1.f;
 const Kind kind=impact.ammunition;
 const Color tint=kind==Kind::ThornArrow?rgb(172,236,48):kind==Kind::MoonArrow?rgb(84,193,255):rgb(255,106,16);
 const float glow=(1-t)*(1-t);
 halo(p,82*scale,tint,.66f*glow);
 if(kind==Kind::ThornArrow)bramble(p,t,scale,heading);
 else if(kind==Kind::MoonArrow)moonlight(p,t,scale,heading);
 else if(kind==Kind::PhoenixArrow)phoenix(p,t,scale);
 const float flash=std::max(0.f,1.f-4*t);
 if(flash>0){
  halo(p,34*scale,tint,flash);
  diamond(p.x,p.y,5*flash,9*flash,Fade(rgb(255,255,214),flash));
 }
}
}
