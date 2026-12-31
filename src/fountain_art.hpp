#pragma once
// Keep a level pool above a stone skirt that sits on the local slope.
namespace fountain_art {
inline std::array<Texture2D,FountainCount> atlas{},dry{},volcanoAtlas{},volcanoDry{};
inline std::array<std::array<std::vector<unsigned char>,FountainCount>,2> masks;
constexpr int CellWidth=128,CellHeight=160;
inline Texture2D marshMasonry{};
inline Shader liquid{};
inline int flow=-1;
constexpr float Foot=133.f;
inline Rectangle bounds(Vector2 p){return {p.x-64,p.y-Foot,CellWidth,CellHeight};}
inline caldera_tree_fit::Foundation support(int id,Vector2 p){
 return {game.fountains()[id],p,bounds(p),10};
}
inline void load(){
 liquid=LoadShader(nullptr,"assets/shaders/zrodla.fs");
 if(liquid.id)flow=GetShaderLocation(liquid,"flow");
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
 const auto p=screen(game.fountains()[id]);
 point=support(id,p).unproject(point);
 int x=int(std::floor(point.x-p.x+64)),y=int(std::floor(point.y-p.y+Foot));
 const auto& mask=masks[game.inVolcano()||game.inMarsh()][id];
 return x>=0&&x<CellWidth&&y>=0&&y<CellHeight&&!mask.empty()&&mask[y*CellWidth+x];
}
inline void draw(int id,bool active=true){
 Vector2 p=screen(game.fountains()[id]);if(p.x<-90||p.x>WorldW+90||p.y<-30||p.y>WorldH+165)return;
 bool full=active&&(!game.fountainSpent(id)||game.fountainDraining(id)>0);
 if(active&&hovered.kind==HoverKind::Fountain&&hovered.index==id)ellipseOutline(p.x,p.y,58,23,game.fountainSpent(id)?Muted:id==0?Blue:rgb(238,123,123));
 const bool swamp=game.inMarsh()&&marshMasonry.id;
 const bool basalt=game.inVolcano()||game.inMarsh();
 const auto base=support(id,p);
 const auto stone=(basalt?volcanoDry:dry)[id];
 const bool animate=full&&flow>=0&&stone.id;
 const bool fallback=full&&!animate;
 if(!swamp||fallback){
  const Texture2D tex=fallback?(basalt?volcanoAtlas:atlas)[id]:stone;
  const int f=fallback?frame(id):0;
  if(tex.id)base.paint(tex,{float(f%8*CellWidth),float(f/8*CellHeight),CellWidth,CellHeight},WHITE);
 }
 if(swamp)base.paint(marshMasonry,{float(id*CellWidth),fallback?float(CellHeight):0,CellWidth,CellHeight},WHITE);
 if(animate){
  const float fill=game.fountainSpent(id)?std::clamp(game.fountainDraining(id)/FountainDrainDuration,0.f,1.f):1.f;
  const float pulse=observatory_motion::at(observatory_motion::tide,std::fmod(game.time,8.f)/8);
  const Vector4 settings={game.time,float(id),fill,pulse};
  BeginShaderMode(liquid);
  SetShaderValue(liquid,flow,&settings,SHADER_UNIFORM_VEC4);
  DrawTexturePro(stone,{0,0,CellWidth,CellHeight},bounds(p),{},0,WHITE);
  EndShaderMode();
 }
}
inline void unload(){
 if(liquid.id)UnloadShader(liquid);
 liquid={};flow=-1;
 for(auto* group:{&atlas,&dry,&volcanoAtlas,&volcanoDry})for(auto& t:*group){if(t.id)UnloadTexture(t);t={};}
 if(marshMasonry.id)UnloadTexture(marshMasonry);
 marshMasonry={};
}
}
