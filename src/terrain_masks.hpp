#pragma once
#include "raylib.h"
#include <future>
#include <thread>
#include <vector>

// The ridge and marsh masks are pure CPU data. Build them during
// asset loading, without touching raylib, GL state or the live game.
// The render thread borrows the pixel buffers only during the upload.
namespace terrain_masks {
// Store a full-resolution chart at maximum zoom. Inverse projection gives
// each texel an actual world sample, including thin trails and bridge decks.
struct Chart {
 float sx,sy,y0,sum0;
 Vector2 point(V p)const{return {90+(p.x-p.y)*sx,y0+(p.x+p.y-sum0)*sy};}
 V world(float x,float y)const{
  const float diff=(x-90)/sx,sum=(y-y0)/sy+sum0;
  return {(sum+diff)*.5f,(sum-diff)*.5f};
 }
 template<class Paint> Texture2D bake(Paint paint)const{
  constexpr int detail=6,w=180*detail,h=112*detail;
  std::vector<Color> data(w*h);
  for(int y=0;y<h;y++)for(int x=0;x<w;x++){
   const V p=world((x+.5f)/detail,(y+.5f)/detail);
   if(p.x>=1&&p.y>=1&&p.x<MapSize-1&&p.y<MapSize-1)data[y*w+x]=paint(p);
  }
  auto texture=LoadTextureFromImage({data.data(),w,h,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8});
  GenTextureMipmaps(&texture);SetTextureFilter(texture,TEXTURE_FILTER_TRILINEAR);
  return texture;
 }
};
inline constexpr Chart Field{78.f/(MapSize-2),48.f/(MapSize-2),6,2},Ridge{.77f,.82f,30,119};
struct Pixels {
 int side;
 std::vector<Color> field;
 explicit Pixels(int n):side(n),field(n*n){}
 Color at(V p)const{return field[int(p.y*side/MapSize)*side+int(p.x*side/MapSize)];}
 Image ground(){return {field.data(),side,side,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};}
};
inline std::future<Pixels> prepare(Pixels (*build)()){
 const auto policy=std::thread::hardware_concurrency()>=4?
  std::launch::async|std::launch::deferred:std::launch::deferred;
 return std::async(policy,build);
}
}
