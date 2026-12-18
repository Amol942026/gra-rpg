#pragma once
#include "scrolling_surface.hpp"
#include "render_targets.hpp"

// Only static inputs belong in this layer. Water, atmospheric lighting,
// weather, shadows and actors are still evaluated on every frame.
namespace ground_cache {
struct View {
 Vector2 origin;
 int variant;
 int x=-int(std::round(origin.x*renderScale)),y=-int(std::round(origin.y*renderScale));
 int w=int(std::ceil(WorldW*renderScale)),h=int(std::ceil(WorldH*renderScale));
};
struct Layer {
 RenderTexture2D surface{};
 scrolling_surface::Window window;
 float scale=0;
 int variant=-1;
 bool failed=false;
 bool matches(const View& v)const{
  return surface.id&&variant==v.variant&&scale==renderScale&&window.contains(v.x,v.y,v.w,v.h);
 }
 Vector3 coordinates(const View& v)const{
  return {float(window.column(v.x)),float(window.row(v.y)),renderScale};
 }
 void unload(){
  if(surface.id)UnloadRenderTexture(surface);
  *this={};
 }
 // Small even-aligned guard bands let the camera move without resampling
 // or changing the derivatives of a texel at either side of a wrap seam.
 template<class Paint>void update(const View& v,Shader shader,int layerLoc,int scrollLoc,
                                  Texture2D base,Paint bind,bool highPrecision=false){
  if(failed||matches(v)||layerLoc<0||scrollLoc<0||v.w>4032||v.h>4032||v.w<=0||v.h<=0)return;
  const int w=(v.w+63)/32*32,h=(v.h+63)/32*32;
  if(!surface.id||surface.texture.width<w||surface.texture.height<h){
   unload();
   surface=render_targets::colorOnly(w,h,highPrecision?PIXELFORMAT_UNCOMPRESSED_R16G16B16A16:
                                                      PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
   if(!surface.id){failed=true;return;}
  }
  if(variant!=v.variant||scale!=renderScale)window={};
  scale=renderScale;variant=v.variant;
  const int width=surface.texture.width,height=surface.texture.height;
  const int left=int(std::floor((v.x-(width-v.w)*.5f)*.5f))*2;
  const int top=int(std::floor((v.y-(height-v.h)*.5f)*.5f))*2;
  BeginTextureMode(surface);rlDisableColorBlend();BeginShaderMode(shader);
  const int bake=1;
  SetShaderValue(shader,layerLoc,&bake,SHADER_UNIFORM_INT);
  window.move(left,top,width,height,[&](int u,int v,int dx,int dy,int px,int py){
   Vector3 scroll{float(px-u),float(py-v),1/renderScale};
   SetShaderValue(shader,scrollLoc,&scroll,SHADER_UNIFORM_VEC3);
   bind();
   DrawTexturePro(base,{0,0,1,1},{float(u),float(v),float(dx),float(dy)},{},0,WHITE);
   rlDrawRenderBatchActive();
  });
  EndShaderMode();rlEnableColorBlend();EndTextureMode();
 }
};
}
