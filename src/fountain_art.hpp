#pragma once
// Preloaded restoration fountains. Marsh stone and moss share the existing water animation.
namespace fountain_art {
inline std::array<Texture2D,FountainCount> atlas{},dry{},volcanoAtlas{},volcanoDry{};
inline std::array<std::array<std::vector<unsigned char>,FountainCount>,2> masks;
constexpr int CellWidth=128,CellHeight=160;
inline Texture2D marshMasonry{};
inline void load(){
 for(int realm=0;realm<2;realm++)for(int i=0;i<FountainCount;i++){
  const std::string name=std::string(realm==0?"assets/sprites/fountain-":"assets/sprites/fountain-volcano-")+(i==0?"mana":"health");
  auto& wet=(realm==0?atlas:volcanoAtlas)[i];auto& empty=(realm==0?dry:volcanoDry)[i];
  wet=LoadTexture((name+".png").c_str());empty=LoadTexture((name+"-empty.png").c_str());
  if(wet.id)SetTextureFilter(wet,TEXTURE_FILTER_BILINEAR);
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
 Vector2 p=screen(game.fountains()[id]);int x=int(std::floor(point.x-p.x+64)),y=int(std::floor(point.y-p.y+148));
 const auto& mask=masks[game.inVolcano()||game.inMarsh()][id];
 return x>=0&&x<CellWidth&&y>=0&&y<CellHeight&&!mask.empty()&&mask[y*CellWidth+x];
}
inline void draw(int id,bool active=true){
 Vector2 p=screen(game.fountains()[id]);if(p.x<-90||p.x>WorldW+90||p.y<-30||p.y>WorldH+165)return;
 bool full=active&&(!game.fountainSpent(id)||game.fountainDraining(id)>0);
 if(active&&hovered.kind==HoverKind::Fountain&&hovered.index==id)ellipseOutline(p.x,p.y,58,23,game.fountainSpent(id)?Muted:id==0?Blue:rgb(238,123,123));
 const Rectangle destination={p.x-64,p.y-148,CellWidth,CellHeight};
 const bool swamp=game.inMarsh()&&marshMasonry.id;
 const bool basalt=game.inVolcano()||game.inMarsh();
 if(!swamp||full){
  const Texture2D tex=full?(basalt?volcanoAtlas:atlas)[id]:(basalt?volcanoDry:dry)[id];
  const int f=full?frame(id):0;
  if(tex.id)DrawTexturePro(tex,{float(f%8*CellWidth),float(f/8*CellHeight),CellWidth,CellHeight},destination,{},0,WHITE);
 }
 if(swamp)DrawTexturePro(marshMasonry,{float(id*CellWidth),full?float(CellHeight):0,CellWidth,CellHeight},destination,{},0,WHITE);
}
inline void unload(){
 for(auto* group:{&atlas,&dry,&volcanoAtlas,&volcanoDry})for(auto& t:*group){if(t.id)UnloadTexture(t);t={};}
 if(marshMasonry.id)UnloadTexture(marshMasonry);
 marshMasonry={};
}
}
