#pragma once
#include "tower_atmosphere.hpp"
#include "observatory_deck.hpp"

namespace tower_balcony {
Texture2D valley{},effects{},back{},front{};
Shader flowShader{};
int effectsLoc=-1,motionLoc=-1,clockLoc=-1,riverLoc=-1;
void load(){
 valley=tower_atmosphere::texture("dolina.png");
 effects=tower_atmosphere::texture("dolina-efekty.png");
 if(valley.id&&effects.id){
  flowShader=LoadShader(nullptr,"assets/shaders/dolina-ruch.fs");
  if(IsShaderValid(flowShader)&&flowShader.id!=rlGetShaderIdDefault()){
   effectsLoc=GetShaderLocation(flowShader,"effects");
   motionLoc=GetShaderLocation(flowShader,"motion");
   clockLoc=GetShaderLocation(flowShader,"clock");
   riverLoc=GetShaderLocation(flowShader,"riverMotion");
  }
 }
 if(effectsLoc<0||motionLoc<0||clockLoc<0||riverLoc<0){
  if(valley.id)UnloadTexture(valley);
  valley=LoadTexture("assets/sprites/tower-valley.png");
 }
 if(!observatory_deck::load()){
  back=LoadTexture("assets/sprites/tower-balcony-back.png");
  front=LoadTexture("assets/sprites/tower-balcony-front.png");
 }
 for(auto texture:{valley,back,front})if(texture.id)SetTextureFilter(texture,TEXTURE_FILTER_BILINEAR);
}
void unload(){
 observatory_deck::unload();
 for(auto texture:{valley,effects,back,front})if(texture.id)UnloadTexture(texture);
 if(flowShader.id&&flowShader.id!=rlGetShaderIdDefault())UnloadShader(flowShader);
 valley=effects=back=front={};flowShader={};effectsLoc=motionLoc=clockLoc=riverLoc=-1;
}
void birds(float time){
 using namespace tower_atmosphere_motion;
 struct Flock {float period,offset,altitude,size;int count;};
 constexpr Flock flocks[]={{25.f,8.35f,206.f,1.f,5},{34.f,17.4f,299.f,1.30f,4}};
 for(const auto& flock:flocks){
  const float clock=std::fmod(time+flock.offset,flock.period);
  if(clock>=19.f)continue;
  for(int i=0;i<flock.count;++i){
   const float phase=clock/19.f;
   const float x=-111.f+1325.f*phase-i*(19.f+3.f*(i%2));
   if(x<-22||x>WorldW+22)continue;
   const float y=flock.altitude+std::sin(phase*6.f+.69f*i)*10.f+(i%2?7.f:-6.f)*i+15.f*phase;
   const auto pose=tower_atmosphere::sample(Wings,time+.137f*i,WingsPeriod);
   const float scale=flock.size*(.86f+.09f*(i%3));
   const float flap=pose.x*scale;
   const Color ink=rgb(33+i*2,42+i*2,49+i*2,218);
   const auto at=[&](float dx,float dy){return Vector2{x+dx*scale,y+dy*scale};};
   poly({at(5.8f,-.5f),at(1.f,-1.7f),at(-5.4f,-.5f+pose.z),at(-2.2f,1.4f),at(2.4f,1.f)},ink);
   poly({at(1.0f,-.7f),at(-1.0f,-3.3f-flap*3.4f),at(-4.4f*pose.y,-4.2f-flap*5.f),
         at(-3.2f,-1.2f-flap*2.f),at(-2.7f,1.f)},ink);
   poly({at(.4f,.3f),at(-.9f,2.1f+flap*3.2f),at(-4.3f*pose.y,4.0f+flap*5.f),at(-3.2f,1.2f),at(-2.f,-.35f)},ink);
  }
 }
}
void panorama(float time,bool withBirds=true){
 if(!valley.id)return;
 const bool live=effectsLoc>=0&&motionLoc>=0&&clockLoc>=0&&riverLoc>=0;
 if(live){
  using namespace tower_atmosphere_motion;
  const auto gust=tower_atmosphere::sample(Valley,time,ValleyPeriod);
  const auto current=tower_atmosphere::sample(River,time,RiverPeriod);
  const Vector3 clock{std::fmod(412.f+time*15.3f,1370.f),std::fmod(62.f+time*8.6f,1184.f),
                      std::fmod(time,24.f)/24.f};
  BeginShaderMode(flowShader);
  SetShaderValueTexture(flowShader,effectsLoc,effects);
  SetShaderValue(flowShader,motionLoc,&gust,SHADER_UNIFORM_VEC4);
  SetShaderValue(flowShader,clockLoc,&clock,SHADER_UNIFORM_VEC3);
  SetShaderValue(flowShader,riverLoc,&current,SHADER_UNIFORM_VEC4);
 }
 DrawTexturePro(valley,backdropCrop(valley),{0,0,WorldW,WorldH},{0,0},0,WHITE);
 if(live)EndShaderMode();
 if(withBirds)birds(time);
}
void terrace(bool foreground){
 Vector2 anchor=screen(towerBalconyPoint(6.1f));
 if(observatory_deck::layers[foreground].id){observatory_deck::draw(anchor,foreground);return;}
 auto texture=foreground?front:back;if(!texture.id)return;
 DrawTexturePro(texture,{0,0,480,320},{anchor.x-64,anchor.y-160,480,320},{0,0},0,WHITE);
}
}
