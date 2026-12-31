#pragma once
#include "raylib.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>

// CPU coverage for cursor tests on animated sheets. Transparent margins and
// solid interiors share two tiles. All other alpha samples remain byte exact.
class CoverageMask {
 static constexpr int Side=8;
 using Tile=std::array<unsigned char,Side*Side>;
 std::vector<std::uint32_t> index;
 std::vector<Tile> tiles;
 int columns=0;
public:
 void load(const Color* pixels,int width,int height){
  if(!pixels||width<=0||height<=0){*this={};return;}
  columns=(width+Side-1)/Side;
  index.resize(std::size_t(columns)*((height+Side-1)/Side));
  tiles.clear();tiles.reserve(2+index.size()/3);
  tiles.emplace_back().fill(0);
  tiles.emplace_back().fill(255);
  std::size_t block=0;
  for(int y=0;y<height;y+=Side)for(int x=0;x<width;x+=Side){
   const int w=std::min(Side,width-x),h=std::min(Side,height-y);
   Tile tile{};
   unsigned char high=0,low=255;
   for(int row=0;row<h;row++){
    const auto* line=pixels+std::size_t(y+row)*width+x;
    for(int col=0;col<w;col++){
     const auto a=line[col].a;
     tile[row*Side+col]=a;high|=a;low&=a;
    }
   }
   if(!high)index[block++]=0;
   else if(low==255)index[block++]=1;
   else{
    index[block++]=std::uint32_t(tiles.size());
    tiles.push_back(tile);
   }
  }
  tiles.shrink_to_fit();
 }
 bool empty()const{return index.empty();}
 unsigned char at(int x,int y)const{
  const auto id=index[unsigned(y)/Side*columns+unsigned(x)/Side];
  return tiles[id][(y%Side)*Side+x%Side];
 }
};
