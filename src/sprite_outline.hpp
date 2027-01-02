#pragma once
#include "raylib.h"
#include "rlgl.h"
extern "C" void (*glfwGetProcAddress(const char*))(void);
#include <algorithm>
#include <vector>
#include <utility>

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

// Both kinds of mask need just one byte per sample. A filled silhouette
// keeps its white RGB at zero opacity (1,1,1,R). For an outline on a
// transparent black canvas the same edge must interpolate (R,R,R,R).
inline Texture2D uploadCoverage(const std::vector<unsigned char>& alpha,int w,int h,bool white,unsigned char ink=255){
 if(w<=0||h<=0||alpha.size()!=size_t(w)*h)return {};
 // OpenGL 3.3 supports component swizzles, also used by rlgl for grayscale.
 if(ink==255&&(rlGetVersion()==RL_OPENGL_33||rlGetVersion()==RL_OPENGL_43)){
  using Components=void(*)(unsigned,unsigned,const int*);
  const auto set=reinterpret_cast<Components>(glfwGetProcAddress("glTexParameteriv"));
  if(set){
   auto tex=LoadTextureFromImage({const_cast<unsigned char*>(alpha.data()),w,h,1,PIXELFORMAT_UNCOMPRESSED_GRAYSCALE});
   if(tex.id){
    const int rgb=white?1:0x1903; // GL_ONE or GL_RED
    const int channels[]={rgb,rgb,rgb,0x1903};
    rlEnableTexture(tex.id);
    set(0x0DE1,0x8E46,channels); // GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA
    rlDisableTexture();
    return tex;
   }
  }
 }
 std::vector<unsigned char> pair(alpha.size()*2,255);
 // Partially transparent rims (corpses) have independent intensity
 // and opacity. Keep both bytes even when swizzling is available.
 for(size_t n=0;n<alpha.size();++n){
  if(!white)pair[n*2]=alpha[n];
  pair[n*2+1]=ink==255?alpha[n]:alpha[n]?ink:0;
 }
 return LoadTextureFromImage({pair.data(),w,h,1,PIXELFORMAT_UNCOMPRESSED_GRAY_ALPHA});
}

inline Texture2D uploadWhite(const std::vector<unsigned char>& alpha,int w,int h){
 return uploadCoverage(alpha,w,h,true);
}
struct Rim {
 int width,height;
 std::vector<unsigned char> pixels;
 Rim(int w,int h):width(w),height(h),pixels(size_t(w)*h){}
 Texture2D upload(unsigned char ink=255)const{return uploadCoverage(pixels,width,height,false,ink);}
};

// Read the actual channels before selecting R8. A future coloured outline
// must keep its paint, and two independent sheets may stop matching.
inline Texture2D loadWhite(const char* path,std::vector<unsigned char>* first=nullptr,Texture2D share={}){
 Image image=LoadImage(path);
 if(!image.data)return {};
 const auto uploadOriginal=[&](){
  const auto tex=LoadTextureFromImage(image);
  UnloadImage(image);return tex;
 };
 if(image.format!=PIXELFORMAT_UNCOMPRESSED_R8G8B8A8||image.mipmaps!=1)return uploadOriginal();
 const auto* pixels=static_cast<const Color*>(image.data);
 std::vector<unsigned char> alpha(size_t(image.width)*image.height);
 for(size_t n=0;n<alpha.size();++n){
  const Color p=pixels[n];
  if(p.r!=255||p.g!=255||p.b!=255)return uploadOriginal();
  alpha[n]=p.a;
 }
 const int width=image.width,height=image.height;
 UnloadImage(image);
 if(first&&share.id&&width==share.width&&height==share.height&&alpha==*first)return share;
 const auto tex=uploadWhite(alpha,width,height);
 if(first&&!share.id)*first=std::move(alpha);
 return tex;
}

// The old hit masks and hover rims use slightly different thresholds.
// In particular, faint pixels on a corpse hide the rim but do not seed it.
struct Brush {
 int radius;
 int seed=1,interior=1;
 int margin=0,squaredAllowance=0;
 unsigned char opacity=255;
};
inline constexpr Brush Tower{4,1,1,4};
inline constexpr Brush Corpse{3,160,128,0,0,220};

// Exact circular dilation on a single cell of a possibly larger atlas.
// Grow runs of opaque pixels instead of searching a full disk around
// each transparent texel. Clip each span before writing, even at seams.
template<class Alpha>
inline void paint(unsigned char* dst,int stride,int width,int height,Brush brush,Alpha alpha){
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
    if(right>left)std::fill(dst+v*stride+left,dst+v*stride+right,255);
   }
  }
 }
 for(int y=pad;y<height-pad;y++)for(int x=pad;x<width-pad;x++){
  const int i=y*stride+x;
  if(alpha(i)>=brush.interior)dst[i]=0;
 }
}
}
