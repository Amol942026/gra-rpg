#pragma once
#include <algorithm>

// A window on a pixel-aligned, static layer. Ring addressing keeps the
// overlapping texels in place, even when both camera axes move at once.
namespace scrolling_surface {
inline int wrap(int x,int span){const int r=x%span;return r<0?r+span:r;}
struct Window {
 int x=0,y=0,w=0,h=0,baseX=0,baseY=0;
 int column(int px)const{return wrap(px-baseX,w);}
 int row(int py)const{return wrap(py-baseY,h);}
 bool contains(int px,int py,int width,int height)const{
  return x<=px&&y<=py&&px+width<=x+w&&py+height<=y+h;
 }
 // Paint the disjoint difference between old and new world rectangles.
 // Each submitted patch is also contiguous in the destination texture.
 template<class Paint>void move(int left,int top,int width,int height,Paint paint){
  const int a=std::max(left,x),b=std::max(top,y);
  const int c=std::min(left+width,x+w),d=std::min(top+height,y+h);
  const bool reset=w!=width||h!=height||a>=c||b>=d;
  x=left;y=top;w=width;h=height;
  if(reset){
   baseX=x;baseY=y;
   paint(0,0,w,h,x,y);
   return;
  }
  auto patch=[&](int x0,int y0,int x1,int y1){
   for(int py=y0;py<y1;){
    const int v=row(py),dy=std::min(y1-py,h-v);
    for(int px=x0;px<x1;){
     const int u=column(px),dx=std::min(x1-px,w-u);
     paint(u,v,dx,dy,px,py);
     px+=dx;
    }
    py+=dy;
   }
  };
  patch(x,y,a,y+h);patch(c,y,x+w,y+h);
  patch(a,y,c,b);patch(a,d,c,y+h);
 }
};
}
