#pragma once
#include "tower_atmosphere.hpp"

namespace tower_hearth {
inline Texture2D fuel{};
inline Shader flame{};
inline int timeLoc=-1,motionLoc=-1;

inline bool ready(){return fuel.id&&timeLoc>=0&&motionLoc>=0;}

inline void load(){
 fuel=tower_atmosphere::texture("kominek.png");
 if(!fuel.id)return;
 flame=LoadShader(nullptr,"assets/shaders/kominek.fs");
 if(!IsShaderValid(flame)||flame.id==rlGetShaderIdDefault())return;
 motionLoc=GetShaderLocation(flame,"breath");
 timeLoc=GetShaderLocation(flame,"flowTime");
}
inline void unload(){
 if(fuel.id)UnloadTexture(fuel);
 if(flame.id&&flame.id!=rlGetShaderIdDefault())UnloadShader(flame);
 fuel={};flame={};timeLoc=motionLoc=-1;
}

inline Rectangle flameBounds(Vector2 base){return {base.x-61.f,base.y-110.f,110.f,104.f};}

inline void draw(Vector2 base,float time){
 if(!ready())return;
 using namespace tower_atmosphere_motion;
 const auto pulse=tower_atmosphere::sample(Hearth,time,HearthPeriod);
 const float cycle=std::fmod(time,40.f);
 const float intensity=.66f+.34f*pulse.w;
 intro_art::glow(base.x-7,base.y-35,65,58,Fade(rgb(252,132,52),.18f*intensity));
 DrawTexturePro(fuel,{0,0,192,208},{base.x-43,base.y-82,72,76},{},0,
                rgb(246+9*pulse.w,229+18*pulse.w,215+21*pulse.w));
 BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
 BeginShaderMode(flame);
 SetShaderValue(flame,motionLoc,&pulse,SHADER_UNIFORM_VEC4);
 SetShaderValue(flame,timeLoc,&cycle,SHADER_UNIFORM_FLOAT);
 DrawTexturePro(fuel,{0,0,float(fuel.width),float(fuel.height)},flameBounds(base),{},0,WHITE);
 EndShaderMode();
 native_world::endBlendMode();
 for(int i=0;i<5;++i){
  const float age=std::fmod(time*(.64f+.082f*i)+.245f*i,1.f);
  const float strength=std::min(age*9.f,1.f)*std::pow(1.f-age,2.f)*pulse.w;
  const auto point=Vector2{base.x-15.f+i*4.3f+std::sin(age*4.f+i)*6.f,
                           base.y-39.f-age*(53.f+i*3.f)};
  DrawCircleV(point,1.3f-.60f*age,Fade(rgb(255,168+i*8,77),strength*.78f));
 }
}
}
