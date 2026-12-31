#pragma once
#include "sprite_outline.hpp"

// Bake one neutral view per species at load time. The living pose never
// depends on the frame, altitude, hit flash or facing of the actor in combat.
namespace nearby_portraits {
constexpr int Columns=6,Rows=(EnemyTypeCount+Columns-1)/Columns;
constexpr int Width=(LootWidth-2)*2,Height=(LootHeight-6)*2;
inline RenderTexture2D atlas{};
inline std::array<bool,EnemyTypeCount> ready{};
inline Rectangle cell(int type){
 return {float(type%Columns*Width),float(type/Columns*Height),float(Width),float(Height)};
}
inline void unload(){
 if(atlas.id)UnloadRenderTexture(atlas);
 atlas={};ready.fill(false);
}
inline void init(){
 unload();
 atlas=render_targets::colorOnly(Columns*Width,Rows*Height);
 if(!atlas.id)return;
 SetTextureFilter(atlas.texture,TEXTURE_FILTER_BILINEAR);
 BeginTextureMode(atlas);ClearBackground(BLANK);EndTextureMode();
 // Keep a depth buffer for layered creatures. The small final atlas only needs colour.
 auto pose=LoadRenderTexture(384,320);
 if(!pose.id){unload();return;}
 SetTextureFilter(pose.texture,TEXTURE_FILTER_BILINEAR);
 for(int type=0;type<EnemyTypeCount;++type){
  Enemy actor=game.makeEnemy(0,type,{});
  actor.animation.face(1,0);
  BeginTextureMode(pose);ClearBackground(BLANK);
  native_world::beginOpaqueFrame();
  actor_art::drawEnemy(actor,192,244);
  native_world::finishOpaqueBackground();EndTextureMode();
  Image pixels=LoadImageFromTexture(pose.texture);
  if(!pixels.data)continue;
  const Rectangle bounds=sprite_outline::alphaBounds(pixels,.10f);
  UnloadImage(pixels);
  if(bounds.width<=0||bounds.height<=0)continue;
  const float scale=std::min((Width-5)/bounds.width,(Height-5)/bounds.height);
  const float w=bounds.width*scale,h=bounds.height*scale;
  const Rectangle box=cell(type);
  BeginTextureMode(atlas);
  rlSetBlendFactors(RL_ONE,RL_ZERO,RL_FUNC_ADD);BeginBlendMode(BLEND_CUSTOM);
  DrawTexturePro(pose.texture,{bounds.x,bounds.y,bounds.width,-bounds.height},
                 {box.x+(Width-w)/2,box.y+(Height-h)/2,w,h},{},0,WHITE);
  EndBlendMode();EndTextureMode();
  ready[type]=true;
 }
 UnloadRenderTexture(pose);
}
inline void draw(const Enemy& enemy,Rectangle card,bool selected){
 if(ready[enemy.type]){
  auto source=cell(enemy.type);
  source.y=atlas.texture.height-source.y-source.height;source.height=-source.height;
  BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
  DrawTexturePro(atlas.texture,source,{card.x+1,card.y+1,card.width-2,card.height-6},{},0,WHITE);
  native_world::endBlendMode();
 }else center("!",card.x+card.width*.5f,card.y+8,20,Gold);
 const float health=std::clamp(enemy.hp/enemy.maxHp,0.f,1.f);
 rect(card.x+5,card.y+card.height-5,card.width-10,2,Ink);
 rect(card.x+5,card.y+card.height-5,(card.width-10)*health,2,rgb(203,94,77));
 if(selected)uiFrameBorder(card,1,Gold);
}
}
