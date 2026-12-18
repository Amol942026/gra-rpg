#pragma once

// A small profile measured once from texture alpha. Reuse it for each
// instance, preserving the original pivot, UVs and texture filtering.
namespace prop_coverage {
struct Span {
 float left=1,right=0;
 bool empty()const{return left>=right;}
 void include(Span other){
  left=std::min(left,other.left);right=std::max(right,other.right);
 }
};
template<int Rows>struct Coverage {
 unsigned texture=0;
 std::array<Span,Rows> strips{};
 void prepare(Texture2D tex,const Color* pixels,bool flipped=false){
  *this={};
  if(!pixels||!tex.id)return;
  texture=tex.id;
  const int w=tex.width,h=tex.height;
  for(int y=0;y<h;++y){
   const Color* row=pixels+(flipped?h-1-y:y)*w;
   int l=0,r=w;
   while(l<w&&!row[l].a)++l;
   if(l==w)continue;
   while(r>l&&!row[r-1].a)--r;
   // Two source texels cover linear filtering and fractional camera edges.
   const Span ink{std::max(0,l-2)/float(w),std::min(w,r+2)/float(w)};
   const int first=std::max(0,y-2)*Rows/h,last=std::min(h-1,y+2)*Rows/h;
   for(int i=first;i<=last;++i)strips[i].include(ink);
  }
 }
};
// Plants share a 180 x 230 cell. A wind or shadow strip spans a multiple
// of five source rows. The outline always keeps its full rectangle.
struct Profile:Coverage<46> {
 Span strip(int y,int end,unsigned id)const{
  if(!texture||texture!=id)return {0,1};
  Span result=strips[y/5];
  for(int row=y/5+1;row*5<end;++row)result.include(strips[row]);
  return result;
 }
};
inline std::array<Profile,PropTypeCount> profiles{};
}
