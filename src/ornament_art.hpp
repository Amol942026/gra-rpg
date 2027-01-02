#pragma once
#include <array>
#include <vector>

// Static, highly reduced ornaments. Filter premultiplied colours and
// coverage together once at load time. The two natural sizes avoid the
// softness of choosing fractional mip levels on an already tiny icon.
namespace ornament_art {
struct Tap{int index;float weight;};
inline std::vector<std::vector<Tap>> kernel(int source,int dest){
 std::vector<std::vector<Tap>> table(dest);
 const float step=float(source)/dest;
 const auto sinc=[](float x){return std::abs(x)<.00001f?1.f:std::sin(x*PI)/(x*PI);};
 for(int i=0;i<dest;++i){
  const float center=(i+.5f)*step-.5f;
  float total=0;
  for(int j=std::max(0,int(std::ceil(center-2*step)));j<=std::min(source-1,int(center+2*step));++j){
   const float d=(j-center)/step,w=sinc(d)*sinc(.5f*d);
   table[i].push_back({j,w});
   total+=w;
  }
  for(auto& t:table[i])t.weight/=total;
 }
 return table;
}
inline Texture2D reduced(const Image& image,int w,int h,float sharpen=0){
 const auto horizontal=kernel(image.width,w),vertical=kernel(image.height,h);
 const Color* src=static_cast<Color*>(image.data);
 std::vector<Vector4> rows(w*image.height);
 for(int y=0;y<image.height;++y)for(int x=0;x<w;++x){
  Vector4 sum{};
  for(auto t:horizontal[x]){
   const Color c=src[image.width*y+t.index];
   sum.x+=c.r*t.weight;sum.y+=c.g*t.weight;sum.z+=c.b*t.weight;sum.w+=c.a*t.weight;
  }
  rows[w*y+x]=sum;
 }
 std::vector<Color> pixels(w*h);
 for(int y=0;y<h;++y)for(int x=0;x<w;++x){
  Vector4 sum{};
  for(auto t:vertical[y]){
   const Vector4 c=rows[w*t.index+x];
   sum.x+=c.x*t.weight;sum.y+=c.y*t.weight;sum.z+=c.z*t.weight;sum.w+=c.w*t.weight;
  }
  const int a=std::clamp(int(sum.w+.5f),0,255);
  const auto channel=[&](float v){return static_cast<unsigned char>(std::clamp(int(v+.5f),0,a));};
  pixels[w*y+x]={channel(sum.x),channel(sum.y),channel(sum.z),channel(sum.w)};
 }
 // Apply bounded luminance detail at the actual display resolution.
 // The portrait is opaque. Leave premultiplied and transparent edges alone.
 if(sharpen>0){
  const auto original=pixels;
  const auto luma=[&](int i){auto c=original[i];return .25f*c.r+.625f*c.g+.125f*c.b;};
  for(int y=1;y<h-1;++y)for(int x=1;x<w-1;++x){
   int i=y*w+x;Color& c=pixels[i];
   if(c.a!=255||original[i-1].a!=255||original[i+1].a!=255||original[i-w].a!=255||original[i+w].a!=255)continue;
   float surround=.25f*(luma(i-1)+luma(i+1)+luma(i-w)+luma(i+w));
   int delta=int(std::round(std::clamp(sharpen*(luma(i)-surround),-13.f,13.f)));
   for(auto channel:{&c.r,&c.g,&c.b})*channel=static_cast<unsigned char>(std::clamp(*channel+delta,0,255));
  }
 }
 auto tex=LoadTextureFromImage({pixels.data(),w,h,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8});
 if(tex.id)SetTextureFilter(tex,TEXTURE_FILTER_BILINEAR);
 return tex;
}
struct Tile{
 Texture2D normal{},large{};
 void bake(const Image& premultiplied,int width,int height){
  normal=reduced(premultiplied,width,height);
  large=reduced(premultiplied,width*2,height*2);
 }
 void draw(float x,float y,float opacity=1)const{
  const auto tex=renderScale>1.015f&&large.id?large:normal;
  if(!tex.id)return;
  const unsigned char a=static_cast<unsigned char>(255*opacity+.5f);
  BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
  DrawTexturePro(tex,{0,0,float(tex.width),float(tex.height)},
    {std::round(x*renderScale)/renderScale,std::round(y*renderScale)/renderScale,
     float(normal.width),float(normal.height)},{},0,{a,a,a,a});
  native_world::endBlendMode();
 }
 void free(){
  if(normal.id)UnloadTexture(normal);
  if(large.id)UnloadTexture(large);
  normal=large={};
 }
};
enum Emblem {Rank,Coins,Cuirass};
inline Tile badges[3]{};
inline constexpr char Atlas[]="assets/media/detale-obserwatorium/detale.png";
inline void load(){
 Image sheet=LoadImage(Atlas);
 if(!sheet.data)return;
 ImageFormat(&sheet,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
 ImageAlphaPremultiply(&sheet);
 const auto cut=[&](Emblem id,Rectangle region,int width,int height){
  auto piece=ImageFromImage(sheet,region);
  badges[id].bake(piece,width,height);
  UnloadImage(piece);
 };
 cut(Rank,{98,30,434,564},16,20);
 cut(Coins,{681,92,504,486},20,19);
 cut(Cuirass,{32,660,562,574},19,19);
 UnloadImage(sheet);
}
inline void badge(Emblem id,float x,float y){
 const auto& icon=badges[id];
 icon.draw(x-icon.normal.width*.5f,y-icon.normal.height*.5f);
}
inline void unload(){for(auto& i:badges)i.free();}
}
