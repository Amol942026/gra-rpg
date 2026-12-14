#pragma once
#include "generated/copper_owl_flight.hpp"
namespace ridge_art {
constexpr int OwlHalfTurns=48, WingBands=8, OwlAnkleRow=16, OwlKnuckleRow=38;
constexpr int OwlBodyBands=int(copper_owl_motion::BodyRows.size())-1;
inline Texture2D owl{},owlParts{};
inline std::vector<unsigned char> owlMask,owlPartMask;
struct OwlCut {
 int x,y,w,h;
 bool body;
 std::array<Vector2,16> hull{};
};
inline std::array<OwlCut,OwlHalfTurns+1> owlBodies;
inline std::array<std::array<std::array<OwlCut,2>,OwlBodyBands>,OwlHalfTurns+1> owlBreastPanels;
inline std::array<std::array<OwlCut,WingBands>,9> owlWings;
inline std::array<std::array<OwlCut,2>,25> owlClaws;
inline std::array<float,25> owlAnkleX,owlKnuckleX;
inline OwlCut owlAirShadow{},owlContactShadow{};

inline Texture2D owlTexture(const char* name,int w,int h,std::vector<unsigned char>& mask){
 const std::string path=std::string("assets/media/miedziana-sowa/")+name;
 Image source=LoadImage(path.c_str());
 Texture2D texture{};
 if(source.data&&source.width==w&&source.height==h){
  ImageFormat(&source,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  const auto* pixels=static_cast<Color*>(source.data);
  mask.resize(w*h);
  for(int i=0;i<w*h;++i)mask[i]=pixels[i].a;
  texture=LoadTextureFromImage(source);
  SetTextureFilter(texture,TEXTURE_FILTER_BILINEAR);
 }
 if(source.data)UnloadImage(source);
 return texture;
}
inline OwlCut owlCut(int x,int y,int w,int h,bool body){
 OwlCut cut{x,y,w,h,body,{}};
 const auto& mask=body?owlMask:owlPartMask;
 const int stride=body?owl.width:owlParts.width;
 std::array<float,16> best;best.fill(-10000.f);
 std::array<Vector2,16> directions;
 for(int i=0;i<16;++i)directions[i]={std::cos(i*PI/8),std::sin(i*PI/8)};
 for(int j=0;j<h;++j){
  const auto start=mask.data()+(y+j)*stride+x;
  int l=0,r=w-1;while(l<w&&start[l]<72)++l;
  if(l==w)continue;
  while(r>l&&start[r]<72)--r;
  for(int i=0;i<16;++i){
   const auto dir=directions[i];const int edge=dir.x<0?l:r;
   const float d=dir.x*edge+dir.y*j;
   if(d>best[i]){best[i]=d;cut.hull[i]={(edge+.5f)/w,(j+.5f)/h};}
  }
 }
 return cut;
}
inline void loadOwl(){
 owl=owlTexture("obrot.png",1008,1568,owlMask);
 owlParts=owlTexture("stawy.png",1152,704,owlPartMask);
 if(!owl.id||!owlParts.id)return;
 for(int i=0;i<=OwlHalfTurns;++i){
  const int left=i%7*144,top=i/7*224;
  owlBodies[i]=owlCut(left,top,144,224,true);
  const auto& rows=copper_owl_motion::BodyRows;
  for(int r=0;r<OwlBodyBands;++r)for(int c=0;c<2;++c)
   owlBreastPanels[i][r][c]=owlCut(left+c*72,top+rows[r],72,rows[r+1]-rows[r],true);
 }
 for(int i=0;i<25;++i){
  owlClaws[i][0]=owlCut(i*40,600,40,OwlKnuckleRow,false);
  owlClaws[i][1]=owlCut(i*40,600+OwlKnuckleRow,40,64-OwlKnuckleRow,false);
  auto centre=[i](int row,int radius){
   float weight=0,moment=0;
   for(int y=row-radius;y<=row+radius;++y)for(int x=0;x<40;++x){
    const float alpha=owlPartMask[(600+y)*owlParts.width+i*40+x];
    weight+=alpha;moment+=(x+.5f)*alpha;
   }
   return weight>0?moment/weight:20.f;
  };
  owlAnkleX[i]=centre(OwlAnkleRow,2);
  // Sample just above the fan of toes, where the outline still follows the shin.
  owlKnuckleX[i]=centre(OwlKnuckleRow-2,0);
 }
 for(int face=0;face<9;++face)for(int j=0;j<WingBands;++j)
  owlWings[face][j]=owlCut(face%3*384+j*48,face/3*196,48,196,false);
 owlAirShadow=owlCut(1004,595,144,74,false);
 owlContactShadow=owlCut(0,674,128,28,false);
}
}
