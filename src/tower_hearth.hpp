#pragma once
#include "tower_atmosphere.hpp"

namespace tower_hearth {
inline Texture2D fuel{};
inline Shader flame{};
inline int timeLoc=-1,motionLoc=-1;
constexpr Rectangle ApertureSlot{584,8,160,262};

inline bool ready(){return fuel.id&&fuel.width==768&&fuel.height==288&&timeLoc>=0&&motionLoc>=0;}

inline void load(){
 fuel=tower_atmosphere::texture("kominek.png");
 if(!fuel.id)return;
 flame=startup_shaders::files("hearth",nullptr,"assets/shaders/kominek.fs");
 if(!IsShaderValid(flame)||flame.id==rlGetShaderIdDefault())return;
 motionLoc=GetShaderLocation(flame,"breath");
 timeLoc=GetShaderLocation(flame,"flowTime");
}
inline void unload(){
 if(fuel.id)UnloadTexture(fuel);
 if(flame.id&&flame.id!=rlGetShaderIdDefault())UnloadShader(flame);
 fuel={};flame={};timeLoc=motionLoc=-1;
}

inline Rectangle flameBounds(Vector2 base){
 // Align the centre of the glowing logs with the new pointed arch.
 return {base.x-44.f,base.y-120.f,ApertureSlot.width*.5f,ApertureSlot.height*.5f};
}

inline void draw(Vector2 base,float time){
 if(!ready())return;
 using namespace tower_atmosphere_motion;
 const auto pulse=tower_atmosphere::sample(Hearth,time,HearthPeriod);
 const float cycle=std::fmod(time,48.f);
 BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
 BeginShaderMode(flame);
 SetShaderValue(flame,motionLoc,&pulse,SHADER_UNIFORM_VEC4);
 SetShaderValue(flame,timeLoc,&cycle,SHADER_UNIFORM_FLOAT);
 DrawTexturePro(fuel,{0,0,float(fuel.width),float(fuel.height)},flameBounds(base),{},0,WHITE);
 EndShaderMode();
 native_world::endBlendMode();
}
}
