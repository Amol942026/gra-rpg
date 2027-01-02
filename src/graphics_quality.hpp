#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <sstream>
#include <string>

namespace graphics {
enum class Mode { Auto, Low, Medium, High, Ultra };
struct Detail {
 int shadowDivisor,plantStep,weatherLayers,particlePercent,waterLayers;
 bool contactShadows;
};
// The top two profiles keep silhouettes at the world resolution. Gameplay, combat
// cues and the animation clock never depend on these budgets.
inline constexpr Detail presets[]={
 {3,25,1, 35,1,true},
 {2,20,2, 55,2,false},
 {1,10,2, 80,3,false},
 {1, 5,3,100,3,false}
};
inline constexpr std::array<int,5> scales{100,90,82,75,68};
struct Settings {
 Mode mode=Mode::Ultra;
 bool dynamic=false;
 Mode initialDetail()const{return mode==Mode::Auto?Mode::High:mode;}
 std::string encode()const{
  return "graphics-v1 "+std::to_string(int(mode))+" "+std::to_string(int(dynamic))+"\n";
 }
 static Settings decode(const std::string& data){
  std::istringstream input(data);
  std::string version,extra;int choice=0,adaptive=0;
  if(!(input>>version>>choice>>adaptive)||version!="graphics-v1"||choice<0||choice>4||
     (adaptive!=0&&adaptive!=1)||(input>>extra))return {};
  return {Mode(choice),adaptive!=0};
 }
};

struct Controller {
 Settings settings{};
 Mode active=settings.initialDetail();
 int scaleStep=0;
 int frames=0,slow=0,spare=0,comfortable=0;
 double elapsed=0,settle=0;
 int width=0;
 const Detail& detail()const{return presets[int(active)-1];}
 int percent()const{return settings.dynamic?scales[scaleStep]:100;}
 bool adaptive()const{return settings.mode==Mode::Auto||settings.dynamic;}
 void resetSamples(){
  frames=slow=spare=comfortable=0;elapsed=0;settle=.45;
 }
 void select(Settings next){
  settings=next;active=next.initialDetail();
  scaleStep=0;resetSamples();
 }
 // Width on the reference 7:6 playfield. Its scale is applied uniformly to
 // the full visible map. Keep at least 700 x 600 pixels at the smallest size.
 int worldWidth(float nativeScale,int step)const{
  if(!settings.dynamic||step==0)return 0;
  int units=std::max(100,int(std::lround(150*nativeScale*scales[step]/100.f)));
  return units>=150*nativeScale?0:units*7;
 }
 void resize(int pixels){
  if(width==pixels)return;
  width=pixels;scaleStep=0;resetSamples();
 }
 bool reduce(float nativeScale){
  const bool automatic=settings.mode==Mode::Auto;
  // Reduce decorative work first, retaining full-resolution characters.
  if(automatic&&active>Mode::Medium){active=Mode(int(active)-1);return true;}
  if(automatic&&active==Mode::Medium&&(!settings.dynamic||scaleStep>=2)){active=Mode::Low;return true;}
  if(settings.dynamic&&scaleStep+1<int(scales.size())&&
     worldWidth(nativeScale,scaleStep+1)!=worldWidth(nativeScale,scaleStep)){++scaleStep;return true;}
  if(automatic&&active==Mode::Medium){active=Mode::Low;return true;}
  return false;
 }
 bool improve(){
  if(scaleStep>0){--scaleStep;return true;}
  if(settings.mode==Mode::Auto&&active<Mode::Ultra){active=Mode(int(active)+1);return true;}
  return false;
 }
 // Measure completed work separately from V-sync. A single stall, alt-tab
 // or scene load cannot lower quality. Recovery needs several good windows.
 bool sample(double workMs,double frameMs,double budgetMs,float nativeScale){
  if(!adaptive()||frameMs<=0||frameMs>250||workMs<0||!std::isfinite(workMs)||!std::isfinite(frameMs))return false;
  const double seconds=frameMs*.001;
  if(settle>0){settle-=seconds;return false;}
  ++frames;elapsed+=seconds;
  const bool late=frameMs>budgetMs*1.17;
  slow+=workMs>budgetMs*.97||(late&&workMs>budgetMs*.72);
  spare+=!late&&workMs<budgetMs*.64;
  if(elapsed<.85||frames<8)return false;
  const bool overloaded=slow*5>=frames*2;
  comfortable=spare*10>=frames*9?comfortable+1:0;
  frames=slow=spare=0;elapsed=0;
  if(overloaded?reduce(nativeScale):comfortable>=6&&improve()){
   resetSamples();return true;
  }
  return false;
 }
};
}
