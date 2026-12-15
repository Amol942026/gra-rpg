#pragma once
#include "raylib.h"
#include "spell_definitions.hpp"
#include "generated/spell_motion.hpp"
namespace spell_art {
inline Texture2D atlas{},advanced{},field{},storm{},burst{};
inline constexpr int Cell=256;
inline Color tint(ember::Spell spell){
 switch(spell){
  case ember::Spell::IceShard:return {139,227,249,255};
  case ember::Spell::LightningOrb:return {163,176,255,255};
  case ember::Spell::StoneSkin:return {102,226,209,255};
  case ember::Spell::Fury:return {255,114,89,255};
  default:return {255,174,70,255};
 }
}
inline void load(){
 auto sheet=[](Texture2D& texture,const char* path,int columns,int rows){
  if(texture.id||!FileExists(path))return;
  texture=LoadTexture(path);
  if(!texture.id)return;
  if(texture.width!=columns*Cell||texture.height!=rows*Cell){UnloadTexture(texture);texture={};return;}
  // The new fragments shrink from 256 px to under 30 px as they orbit.
  if(rows==2)GenTextureMipmaps(&texture);
  SetTextureFilter(texture,texture.mipmaps>1?TEXTURE_FILTER_TRILINEAR:TEXTURE_FILTER_BILINEAR);
 };
 sheet(atlas,"assets/sprites/spells.png",3,3);
 sheet(advanced,"assets/media/eldrin-advanced/spells.png",3,2);
 sheet(field,"assets/media/eldrin-field/effects.png",3,2);
 sheet(storm,"assets/media/eldrin-storm/effects.png",3,2);
 sheet(burst,"assets/media/eldrin-burst/effects.png",2,2);
}
inline bool draw(ember::Spell spell,int row,Vector2 center,float width,float height,float rotation,float alpha=1){
 const bool old=ember::projectileSpell(spell);
 const auto texture=old?atlas:advanced;
 if(!texture.id||!ember::validSpell(spell)||row<0||row>=texture.height/Cell)return false;
 const int column=int(spell)-int(old?ember::Spell::Fireball:ember::Spell::FireRain);
 DrawTexturePro(texture,{float(column*Cell),float(row*Cell),float(Cell),float(Cell)},
  {center.x,center.y,width,height},{width*.5f,height*.5f},rotation,Fade(WHITE,alpha));return true;
}
inline bool icon(ember::Spell spell,float x,float y,float scale=1,float alpha=1){
 if(!ember::validSpell(spell)){DrawCircleLines(int(x),int(y),14*scale,Fade(Color{116,143,146,255},alpha));DrawLineEx({x-7*scale,y+7*scale},{x+7*scale,y-7*scale},2*scale,Fade(Color{116,143,146,255},alpha));return true;}
 return draw(spell,0,{x,y},64*scale,64*scale,0,alpha);
}
inline void unload(){
 for(auto texture:{&atlas,&advanced,&field,&storm,&burst})if(texture->id){UnloadTexture(*texture);*texture={};}
}
}
