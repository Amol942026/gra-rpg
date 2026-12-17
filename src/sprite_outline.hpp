#pragma once
#include "raylib.h"
#include <algorithm>
#include <vector>

namespace sprite_outline {
// The old hit masks and hover rims use slightly different thresholds.
// In particular, faint pixels on a corpse hide the rim but do not seed it.
struct Brush {
 int radius;
 int seed=1,interior=1;
 int margin=0,squaredAllowance=0;
 Color color=WHITE;
};
inline constexpr Brush Tower{4,1,1,4};
inline constexpr Brush Corpse{3,160,128,0,0,{255,255,255,220}};

// Exact circular dilation on a single cell of a possibly larger atlas.
// Grow runs of opaque pixels instead of searching a full disk around
// each transparent texel. Clip each span before writing, even at seams.
template<class Alpha>
inline void paint(Color* dst,int stride,int width,int height,Brush brush,Alpha alpha){
 const int r=brush.radius,pad=brush.margin;
 if(!dst||width<=2*pad||height<=2*pad||r<0)return;
 std::vector<int> reach(r+1);
 for(int dy=0,dx=r;dy<=r;dy++){
  while(dx>0&&dx*dx+dy*dy>r*r+brush.squaredAllowance)--dx;
  reach[dy]=dx;
 }
 for(int y=0;y<height;y++){
  const int row=y*stride;
  int x=0;
  while(x<width){
   while(x<width&&alpha(row+x)<brush.seed)++x;
   if(x==width)break;
   const int start=x;
   do{++x;}while(x<width&&alpha(row+x)>=brush.seed);
   const int last=std::min(y+r,height-pad-1);
   for(int v=std::max(y-r,pad);v<=last;v++){
    const int dx=reach[v<y?y-v:v-y];
    const int left=std::max(pad,start-dx),right=std::min(width-pad,x+dx);
    if(right>left)std::fill(dst+v*stride+left,dst+v*stride+right,brush.color);
   }
  }
 }
 for(int y=pad;y<height-pad;y++)for(int x=pad;x<width-pad;x++){
  const int i=y*stride+x;
  if(alpha(i)>=brush.interior)dst[i]=BLANK;
 }
}
}
