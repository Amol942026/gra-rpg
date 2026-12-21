#pragma once
#include "fountain_liquid.hpp"
// Masonry, picking and shadows all use the same anchored stone foot.
namespace fountain_art {
inline std::array<Texture2D,FountainCount> atlas{},dry{},volcanoAtlas{},volcanoDry{};
inline std::array<std::array<std::vector<unsigned char>,FountainCount>,2> masks;
constexpr int CellWidth=128,CellHeight=160;
inline Texture2D marshMasonry{};
// The 128x160 cells share a stone foot from x=9 to 119. Its front toe
// ends on row 153. The actual centre of its ground ellipse is row 126.
inline constexpr float Pivot=126,RadiusX=55,RadiusY=27;
struct Foundation {float drop=0,grade=0;};
inline Foundation measure(WorldLocation realm,V position){
 const auto height=[&](float x,float y){
  return terrain_surface::supportHeight(realm,position+V{(x+2*y)/80,(2*y-x)/80});
 };
 const float middle=height(0,0),left=height(-RadiusX,0),right=height(RadiusX,0);
 float lowest=middle;
 // Rest the rigid, level bowl on the low side of the footprint.
 for(int i=0;i<12;i++){
  const float a=i*PI/6;
  lowest=std::min(lowest,height(RadiusX*std::cos(a),RadiusY*std::sin(a)));
 }
 return {middle-lowest+1.f,std::clamp((left-right)/(2*RadiusX),-.25f,.25f)};
}
inline const Foundation& support(int id){
 // The six fountain sites and their height maps are static.
 static const auto sites=[]{
  std::array<std::array<Foundation,FountainCount>,3> table{};
  for(int n=0;n<FountainCount;n++){
   table[0][n]=measure(WorldLocation::Desert,DesertFountains[n]);
   table[1][n]=measure(WorldLocation::Volcano,VolcanoFountains[n]);
   table[2][n]=measure(WorldLocation::Swamp,marsh::Fountains[n]);
  }
  return table;
 }();
 return sites[game.inDesert()?0:game.inVolcano()?1:2][id];
}
inline Vector2 anchor(int id){
 auto p=screen(game.fountains()[id]);
 p.y+=std::round(support(id).drop*renderScale)/renderScale;
 return p;
}
inline Rectangle bounds(Vector2 p){return {p.x-CellWidth*.5f,p.y-Pivot,CellWidth,CellHeight};}
inline void contact(int id){
 const auto p=anchor(id);
 if(p.x<-85||p.x>WorldW+85||p.y<-50||p.y>WorldH+50)return;
 const auto base=support(id);
 rlPushMatrix();
 rlTranslatef(p.x,p.y+2.f,0);
 rlRotatef(std::atan(base.grade)*RAD2DEG,0,0,1);
 intro_art::glow(0,0,78,40,game.inDesert()?rgb(64,34,11,155):rgb(10,9,13,170));
 rlPopMatrix();
 // Ground contact stays directly beneath the lowest course of stone,
 // independently of the long cast shadow and the water state.
 intro_art::glow(p.x,p.y+4,62,31,rgb(20,14,12,222));
}
inline void load(){
 fountain_liquid::load();
 for(int realm=0;realm<2;realm++)for(int i=0;i<FountainCount;i++){
  const std::string name=std::string(realm==0?"assets/sprites/fountain-":"assets/sprites/fountain-volcano-")+(i==0?"mana":"health");
  auto& wet=(realm==0?atlas:volcanoAtlas)[i];auto& empty=(realm==0?dry:volcanoDry)[i];
  if(!fountain_liquid::ready()){
   wet=LoadTexture((name+".png").c_str());
   if(wet.id)SetTextureFilter(wet,TEXTURE_FILTER_BILINEAR);
  }
  empty=LoadTexture((name+"-empty.png").c_str());
  if(empty.id){
   SetTextureFilter(empty,TEXTURE_FILTER_BILINEAR);Image im=LoadImageFromTexture(empty);Color* pixels=LoadImageColors(im);
   auto& mask=masks[realm][i];mask.resize(im.width*im.height);for(int p=0;p<im.width*im.height;p++)mask[p]=pixels[p].a>=80;
   UnloadImageColors(pixels);UnloadImage(im);
  }
 }
 marshMasonry=LoadTexture("assets/media/mokradla-fontanny/misy.png");
 if(marshMasonry.id)SetTextureFilter(marshMasonry,TEXTURE_FILTER_BILINEAR);
}
inline int frame(int id){
 if(!game.fountainSpent(id))return int(game.time*24)%24;
 return 24+std::clamp(int((1-game.fountainDraining(id)/FountainDrainDuration)*24),0,23);
}
inline bool contains(int id,Vector2 point){
 const auto dst=bounds(anchor(id));
 const int x=int(std::floor(point.x-dst.x)),y=int(std::floor(point.y-dst.y));
 const auto& mask=masks[game.inVolcano()||game.inMarsh()][id];
 return x>=0&&x<CellWidth&&y>=0&&y<CellHeight&&!mask.empty()&&mask[y*CellWidth+x];
}
inline void draw(int id,bool active=true){
 const auto p=anchor(id);if(p.x<-90||p.x>WorldW+90||p.y<-42||p.y>WorldH+145)return;
 bool full=active&&(!game.fountainSpent(id)||game.fountainDraining(id)>0);
 if(active&&hovered.kind==HoverKind::Fountain&&hovered.index==id)ellipseOutline(p.x,p.y,59,30,game.fountainSpent(id)?Muted:id==0?Blue:rgb(238,123,123));
 const auto destination=bounds(p);
 const bool swamp=game.inMarsh()&&marshMasonry.id;
 const bool basalt=game.inVolcano()||game.inMarsh();
 if(fountain_liquid::ready()){
  const auto stone=swamp?marshMasonry:(basalt?volcanoDry:dry)[id];
  const Rectangle source{swamp?float(id*CellWidth):0.f,0,CellWidth,CellHeight};
  if(stone.id)DrawTexturePro(stone,source,destination,{},0,WHITE);
  if(full)fountain_liquid::paint(id,destination,game.time,
    game.fountainSpent(id)?1.f-game.fountainDraining(id)/FountainDrainDuration:0.f);
  return;
 }
 if(!swamp||full){
  const Texture2D tex=full?(basalt?volcanoAtlas:atlas)[id]:(basalt?volcanoDry:dry)[id];
  const int f=full?frame(id):0;
  if(tex.id)DrawTexturePro(tex,{float(f%8*CellWidth),float(f/8*CellHeight),CellWidth,CellHeight},destination,{},0,WHITE);
 }
 if(swamp)DrawTexturePro(marshMasonry,{float(id*CellWidth),full?float(CellHeight):0,CellWidth,CellHeight},destination,{},0,WHITE);
}
inline void unload(){
 fountain_liquid::unload();
 for(auto* group:{&atlas,&dry,&volcanoAtlas,&volcanoDry})for(auto& t:*group){if(t.id)UnloadTexture(t);t={};}
 if(marshMasonry.id)UnloadTexture(marshMasonry);
 marshMasonry={};
}
}
