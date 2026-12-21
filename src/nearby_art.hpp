#pragma once
// One living pose per species, captured once from the same renderer as the
// battlefield. Only the small health indicator changes during play.
namespace nearby_art {
constexpr int Columns=10,Width=110,Height=78;
inline RenderTexture2D atlas{};
inline std::array<bool,EnemyTypeCount> ready{};
inline Rectangle cell(int type){
 return {float((type%Columns)*Width),float((type/Columns)*Height),Width,Height};
}
inline void unload(){
 if(atlas.id)UnloadRenderTexture(atlas);
 atlas={};ready={};
}
inline void init(){
 if(atlas.id)return;
 constexpr int rows=(EnemyTypeCount+Columns-1)/Columns;
 static_assert(rows*Height<=2048);
 atlas=render_targets::colorOnly(Width*Columns,Height*rows);
 if(!atlas.id)return;
 auto sample=LoadRenderTexture(460,358);
 if(!sample.id){unload();return;}
 SetTextureFilter(sample.texture,TEXTURE_FILTER_BILINEAR);
 SetTextureFilter(atlas.texture,TEXTURE_FILTER_BILINEAR);
 BeginTextureMode(atlas);ClearBackground(BLANK);EndTextureMode();
 const bool depth=actor_art::sceneDepth;
 actor_art::sceneDepth=false;
 for(int type=0;type<EnemyTypeCount;type++){
  Enemy actor{0,type,{},{},100,100};
  actor.animation.direction=Direction::SW;
  BeginTextureMode(sample);ClearBackground(BLANK);
  native_world::beginOpaqueFrame();
  actor_art::drawEnemy(actor,230,282);
  native_world::finishOpaqueBackground();
  EndTextureMode();
  Image image=LoadImageFromTexture(sample.texture);
  if(!image.data)continue;
  auto source=GetImageAlphaBorder(image,.08f);
  UnloadImage(image);
  if(source.width<=0||source.height<=0)continue;
  const auto frame=cell(type);
  const float scale=std::min((Width-6)/source.width,(Height-6)/source.height);
  const float w=source.width*scale,h=source.height*scale;
  source.height=-source.height;
  BeginTextureMode(atlas);
  rlSetBlendFactors(RL_ONE,RL_ZERO,RL_FUNC_ADD);BeginBlendMode(BLEND_CUSTOM);
  DrawTexturePro(sample.texture,source,{frame.x+(Width-w)*.5f,frame.y+Height-3-h,w,h},{},0,WHITE);
  EndBlendMode();EndTextureMode();
  ready[type]=true;
 }
 actor_art::sceneDepth=depth;
 UnloadRenderTexture(sample);
}
inline void draw(const Enemy& actor,Rectangle box,bool focus){
 const Color accent=enemyBoss(actor.type)?Gold:rgb(224,112,85);
 DrawRectangleLinesEx(box,1,focus?Gold:Fade(accent,.48f));
 if(ready[actor.type]){
  auto src=cell(actor.type);
  src.y=atlas.texture.height-src.y-src.height;src.height=-src.height;
  BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
  DrawTexturePro(atlas.texture,src,{box.x+1,box.y+1,box.width-2,box.height-5},{},0,WHITE);
  native_world::endBlendMode();
 }else center("!",box.x+box.width*.5f,box.y+9,20,accent);
 const float fraction=std::clamp(float(actor.hp)/std::max(1,int(actor.maxHp)),0.f,1.f);
 rect(box.x+4,box.y+box.height-5,box.width-8,3,Ink);
 rect(box.x+4,box.y+box.height-5,(box.width-8)*fraction,3,accent);
}
}
