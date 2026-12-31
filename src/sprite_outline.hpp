#pragma once
#include "raylib.h"
#include "rlgl.h"
extern "C" void (*glfwGetProcAddress(const char*))(void);
#include <algorithm>
#include <vector>

namespace sprite_outline {
// Source images from the actor render targets are already RGBA8. Read
// the two silhouette edges on each row without copying the whole image.
inline Rectangle alphaBounds(Image image,float threshold){
 if(!image.data)return {};
 if(image.format!=PIXELFORMAT_UNCOMPRESSED_R8G8B8A8)return GetImageAlphaBorder(image,threshold);
 const auto* row=static_cast<const Color*>(image.data);
 const auto limit=static_cast<unsigned char>(threshold*255);
 int left=image.width,right=-1,top=image.height,bottom=-1;
 for(int y=0;y<image.height;y++,row+=image.width){
  int x=0;
  while(x<image.width&&row[x].a<=limit)++x;
  if(x==image.width)continue;
  top=std::min(top,y);bottom=y;left=std::min(left,x);
  x=image.width-1;
  while(row[x].a<=limit)--x;
  right=std::max(right,x);
 }
 if(right<left)return {};
 return {float(left),float(top),float(right-left+1),float(bottom-top+1)};
}

// Outlines use identical red, green and blue values. Keep both intensity
// and coverage (including the black texels outside the rim), so bilinear
// samples remain identical at the boundary. The caller owns this disposable
// image and releases it after uploading; no second full-size buffer is needed.
inline Texture2D uploadMask(Image& scratch){
 if(!scratch.data)return {};
 if(scratch.format!=PIXELFORMAT_UNCOMPRESSED_R8G8B8A8||scratch.mipmaps!=1)return LoadTextureFromImage(scratch);
 auto* bytes=static_cast<unsigned char*>(scratch.data);
 const size_t count=size_t(scratch.width)*scratch.height;
 for(size_t n=0;n<count;++n){
  bytes[2*n]=bytes[4*n];
  bytes[2*n+1]=bytes[4*n+3];
 }
 scratch.format=PIXELFORMAT_UNCOMPRESSED_GRAY_ALPHA;
 return LoadTextureFromImage(scratch);
}

// Filled silhouettes are white even in fully transparent texels. Sampling
// (1,1,1,R) preserves that invariant through filtering and mip generation.
inline Texture2D uploadWhite(const std::vector<unsigned char>& alpha,int w,int h){
 if(w<=0||h<=0||alpha.size()!=size_t(w)*h)return {};
 // OpenGL 3.3 supports component swizzles, also used by rlgl for grayscale.
 if(rlGetVersion()==RL_OPENGL_33||rlGetVersion()==RL_OPENGL_43){
  using Components=void(*)(unsigned,unsigned,const int*);
  const auto set=reinterpret_cast<Components>(glfwGetProcAddress("glTexParameteriv"));
  if(set){
   auto tex=LoadTextureFromImage({const_cast<unsigned char*>(alpha.data()),w,h,1,PIXELFORMAT_UNCOMPRESSED_GRAYSCALE});
   if(tex.id){
    constexpr int whiteAlpha[]={1,1,1,0x1903}; // GL_ONE, GL_RED
    rlEnableTexture(tex.id);
    set(0x0DE1,0x8E46,whiteAlpha); // GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA
    rlDisableTexture();
    return tex;
   }
  }
 }
 std::vector<unsigned char> pair(alpha.size()*2,255);
 for(size_t n=0;n<alpha.size();++n)pair[n*2+1]=alpha[n];
 return LoadTextureFromImage({pair.data(),w,h,1,PIXELFORMAT_UNCOMPRESSED_GRAY_ALPHA});
}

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
