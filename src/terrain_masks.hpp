#pragma once
#include "raylib.h"
#include <future>
#include <thread>
#include <vector>

// The ridge and marsh masks are pure CPU data. Build them during
// asset loading, without touching raylib, GL state or the live game.
// The render thread borrows the pixel buffers only during the upload.
namespace terrain_masks {
struct Pixels {
 int side;
 std::vector<Color> field,mini;
 explicit Pixels(int n):side(n),field(n*n),mini(180*112){}
 void point(int x,int y,Color color){
  if(x>=0&&x<180&&y>=0&&y<112)mini[y*180+x]=color;
 }
 Image ground(){return {field.data(),side,side,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};}
 Image map(){return {mini.data(),180,112,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};}
};
inline std::future<Pixels> prepare(Pixels (*build)()){
 const auto policy=std::thread::hardware_concurrency()>=4?
  std::launch::async|std::launch::deferred:std::launch::deferred;
 return std::async(policy,build);
}
}
