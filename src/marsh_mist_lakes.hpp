#pragma once

namespace marsh_art {
// Measure continuous open water after the causeways have divided the basins.
// The blue channel of the existing two-channel fog painting carries its world
// source mask, so the ground, ducks and lilies can all sample the same field.
inline Texture2D loadLakeMist(const Image& terrain){
 Image banks=LoadImage("assets/media/mokradla-opary/pasma.png");
 if(!banks.data)return {};
 ImageFormat(&banks,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
 const int w=terrain.width,h=terrain.height;
 const auto* ground=static_cast<const Color*>(terrain.data);
 std::vector<unsigned char> water(w*h);
 for(int i=0;i<w*h;++i)water[i]=ground[i].r<=110; // shore depth of at least .55 tiles
 Image coverage=GenImageColor(w,h,BLACK);
 ImageFormat(&coverage,PIXELFORMAT_UNCOMPRESSED_GRAYSCALE);
 auto* density=static_cast<unsigned char*>(coverage.data);
 std::vector<int> component;
 const float tileArea=float(MapSize*MapSize)/(w*h);
 constexpr float lakeArea=200.f; // square map tiles
 for(int seed=0;seed<w*h;++seed){
  if(!water[seed])continue;
  component.clear();
  const auto visit=[&](int i){if(water[i]){water[i]=0;component.push_back(i);}};
  visit(seed);
  for(size_t cursor=0;cursor<component.size();++cursor){
   const int i=component[cursor],x=i%w;
   if(x>0)visit(i-1);
   if(x+1<w)visit(i+1);
   if(i>=w)visit(i-w);
   if(i+w<w*h)visit(i+w);
  }
  if(component.size()*tileArea<lakeArea)continue;
  for(int i:component){
   const float depth=8.f*(.5f-ground[i].r/255.f);
   const float a=std::clamp((depth-.28f)/(2.35f-.28f),0.f,1.f);
   density[i]=static_cast<unsigned char>(std::lround(255.f*a*a*(3.f-2.f*a)));
  }
 }
 ImageResize(&coverage,banks.width,banks.height);
 density=static_cast<unsigned char*>(coverage.data);
 auto* pigment=static_cast<Color*>(banks.data);
 for(int i=0;i<banks.width*banks.height;++i)pigment[i].b=density[i];
 Texture2D texture=LoadTextureFromImage(banks);
 UnloadImage(coverage);UnloadImage(banks);
 return texture;
}
}
