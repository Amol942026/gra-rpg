#pragma once
#include "generated/ridge_snow_data.hpp"

namespace wind_post::snow {
struct Flake {
 float x,y,depth,fall,drift,phase,rate;
};
constexpr float SpanX=1280,SpanY=1080;
// Keep the flake density and velocity independent of the display aspect.
// Wider and taller displays can expose more than one repeat cell.
inline const auto flakes=[]{
 // Most of the snow stays in the distance, with smaller, softer flakes.
 constexpr int fullDepth=784,distant=1008;
 std::array<Flake,fullDepth+distant> field{};
 for(int i=0;i<int(field.size());++i){
  auto seed=[i](int key){return (Game::hash(i,key)&65535u)/65536.f;};
  const float d=seed(3)*seed(3)*(i<fullDepth?1.f:.62f);
  field[i]={SpanX*seed(1),SpanY*seed(2),d,34+46*d+14*seed(4),
            4+9*d+7*seed(5),ridge_snow_data::Period*seed(6),1.2f+1.15f*seed(7)};
 }
 return field;
}();
inline Vector4 motion(float t){
 return marsh_art::sampleMotion(ridge_snow_data::Motion,ridge_snow_data::Period,t);
}
inline float wrap(float x,float span){return x-span*std::floor(x/span);}

inline void draw(){
 const auto origin=screenFlat({0,0}),hero=screen(game.player);
 const float t=game.time;
 const float gust=motion(t).x;
 constexpr Vector2 rim[]={{1,0},{.71f,-.71f},{0,-1},{-.71f,-.71f},
                          {-1,0},{-.71f,.71f},{0,1},{.71f,.71f}};
 rlBegin(RL_TRIANGLES);
 // A stable subset keeps the surviving flakes on their original trajectories.
 const int density=graphicsQuality.detail().particlePercent;
 for(int i=0;i<int(flakes.size());++i){
  if((i*37)%100>=density)continue;
  const auto& f=flakes[i];
  const Vector4 flutter=motion(t*f.rate+f.phase);
  const float d=f.depth;
  const float firstX=wrap(origin.x+f.x+t*f.drift+(.6f+.55f*d)*gust+(1+d)*flutter.y,SpanX);
  const float firstY=wrap(origin.y+f.y+t*f.fall+flutter.z,SpanY);
  for(float y=firstY;y<WorldH;y+=SpanY)for(float x=firstX;x<WorldW;x+=SpanX){
   if(x<4||x>WorldW-4||y<4||y>WorldH-4)continue;
   const float dx=(x-hero.x)/72,dy=(y-hero.y+47)/100;
   const float shelter=.12f+.88f*ridge::stairBlend(.32f,1.3f,dx*dx+dy*dy);
   const float edge=std::min({x,float(WorldW)-x,y,float(WorldH)-y});
   const float alpha=(144+105*d)*flutter.w*shelter*ridge::stairBlend(4,38,edge);
   const float radius=1.28f+1.83f*d;
   // A soft subpixel footprint keeps tiny flakes moving at walking speed
   // without snapping their centres to the pixel grid.
   auto vertex=[&](Vector2 v,int opacity){
    rlColor4ub(233,244,255,opacity);
    rlTexCoord2f(0,0);
    rlVertex2f(x+radius*(v.x+.17f*v.y),y+radius*(1.12f+.12f*flutter.w)*v.y);
   };
   // The full field exceeds a batch. Split only between visible flakes.
   rlCheckRenderBatchLimit(8*3);
   for(int j=0;j<8;++j){
    vertex({0,0},int(alpha));vertex(rim[j],0);vertex(rim[(j+1)%8],0);
   }
  }
 }
 rlEnd();
}
}
