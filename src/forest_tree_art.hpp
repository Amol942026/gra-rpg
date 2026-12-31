#pragma once
namespace forest_tree_art {
// The high-resolution sprites share the legacy root anchor and wind mesh.
// Sources only live during makeArt; gameplay uses the ordinary propArt cache.
inline std::array<Texture2D,3> sources{};
inline Texture2D litter{};
inline std::array<bool,3> baked{};
inline int slot(int type){return type==0?0:type==4?1:type==5?2:-1;}
inline float scale(int type){return type==0?1.8f:type==4?1.7f:type==5?1.85f:1.f;}
inline constexpr const char* files[]={
  "assets/media/forest-canopy/forest-spruce.png",
  "assets/media/forest-canopy/forest-birch.png",
  "assets/media/forest-canopy/forest-oak.png"
};
inline void load(){
 baked={};
 litter=LoadTexture("assets/media/pracownia-eldrina/runo.png");
 if(litter.id)SetTextureFilter(litter,TEXTURE_FILTER_BILINEAR);
 for(int i=0;i<3;i++){
  sources[i]=LoadTexture(files[i]);
  if(sources[i].id)SetTextureFilter(sources[i],TEXTURE_FILTER_BILINEAR);
 }
}
inline bool draw(int type,float x,float y,float size,Shader palette,int litterLocation){
 int i=slot(type);if(i<0||!sources[i].id)return false;const auto& source=sources[i];
 // Copy straight RGBA into the transparent cache, including edge coverage.
 // Standard alpha-over here would multiply the antialiased leaf edges twice.
 rlSetBlendFactors(RL_ONE,RL_ZERO,RL_FUNC_ADD);BeginBlendMode(BLEND_CUSTOM);
 if(litter.id&&litterLocation>=0)SetShaderValueTexture(palette,litterLocation,litter);
 DrawTexturePro(source,{0,0,float(source.width),float(source.height)},
  {x-90*size,y-208*size,180*size,230*size},{0,0},0,WHITE);
 EndBlendMode();baked[i]=true;return true;
}
// Root collars are part of the ground, not the hover mask or the crown.
// They stay still under wind and when the canopy fades over a character.
inline void ground(int type,V pos,Vector2 base,float size,unsigned seed){
 const int i=slot(type);
 if(i<0||!litter.id||!baked[i])return;
 const float x=base.x-(i==2?4.f:0.f)*size,y=base.y-3*size;
 const float w=(i==2?126.f:96.f)*size,h=w*.25f;
 if(x+w*.5f<0||x-w*.5f>WorldW||y+h*.5f<0||y-h*.5f>WorldH)return;
 const float flip=seed&1?-1.f:1.f;
 const float opacity=.59f+.035f*((seed>>3)&3);
 ground_support::decal(pos,base,litter,{0,(2-i)*128.f+1,512.f*flip,126},{x-w*.5f,y-h*.5f,w,h},
                Fade({229,247,237,255},opacity));
}
inline void unloadLitter(){if(litter.id)UnloadTexture(litter);litter={};}
inline void unload(){for(auto& source:sources){if(source.id)UnloadTexture(source);source={};}}
}
