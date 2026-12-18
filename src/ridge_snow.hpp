#pragma once
#include "generated/ridge_snow_data.hpp"
#include "instanced_triangles.hpp"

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

inline InstancedTriangles snowflakes;
inline int pointLoc=-1,alphaLoc=-1;
inline constexpr Vector2 rim[]={{1,0},{.71f,-.71f},{0,-1},{-.71f,-.71f},
                                {-1,0},{-.71f,.71f},{0,1},{.71f,.71f}};
inline void load(){
 if(!snowflakes.load(R"GLSL(#version 330
uniform mat4 mvp;
uniform vec2 rim[8];
uniform vec4 flakes[112];
uniform float opacity[112];
out float alpha;
void main(){
 int triangle=gl_VertexID/3,corner=gl_VertexID%3;
 vec4 f=flakes[gl_InstanceID];
 vec2 p=f.xy;
 if(corner!=0){
  vec2 v=rim[(triangle+corner-1)%8];
  p+=f.zw*vec2(v.x+.17*v.y,v.y);
 }
 alpha=corner==0?opacity[gl_InstanceID]:0.;
 gl_Position=mvp*vec4(p,0.,1.);
}
)GLSL",R"GLSL(#version 330
in float alpha;
out vec4 finalColor;
void main(){finalColor=vec4(233.,244.,255.,alpha)/255.;}
)GLSL"))return;
 const auto shader=snowflakes.shader;
 pointLoc=GetShaderLocation(shader,"flakes[0]");
 alphaLoc=GetShaderLocation(shader,"opacity[0]");
 const int ring=GetShaderLocation(shader,"rim[0]");
 if(pointLoc<0||alphaLoc<0||ring<0){snowflakes.unload();return;}
 SetShaderValueV(shader,ring,rim,SHADER_UNIFORM_VEC2,8);
}

// Two uniform arrays fit the GL 3.3 minimum even with vec4 scalar padding.
struct Batch {
 std::array<Vector4,112> shape;
 std::array<float,112> opacity;
 int count=0;
 void flush(){
  if(!count)return;
  const bool drawn=snowflakes.draw(8*3,count,[&]{
   rlSetUniform(pointLoc,shape.data(),SHADER_UNIFORM_VEC4,count);
   rlSetUniform(alphaLoc,opacity.data(),SHADER_UNIFORM_FLOAT,count);
  });
  if(!drawn){
   rlCheckRenderBatchLimit(count*8*3);rlBegin(RL_TRIANGLES);
   for(int i=0;i<count;i++){
    const auto f=shape[i];
    auto vertex=[&](Vector2 v,int a){
     rlColor4ub(233,244,255,a);rlTexCoord2f(0,0);
     rlVertex2f(f.x+f.z*(v.x+.17f*v.y),f.y+f.w*v.y);
    };
    for(int j=0;j<8;++j){
     vertex({0,0},int(opacity[i]));vertex(rim[j],0);vertex(rim[(j+1)%8],0);
    }
   }
   rlEnd();
  }
  count=0;
 }
};

inline void draw(){
 const auto origin=screenFlat({0,0}),hero=screen(game.player);
 const float t=game.time;
 const float gust=motion(t).x;
 Batch batch;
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
   if(int(alpha)==0)continue;
   batch.shape[batch.count]={x,y,radius,radius*(1.12f+.12f*flutter.w)};
   batch.opacity[batch.count++]=float(int(alpha));
   if(batch.count==int(batch.shape.size()))batch.flush();
  }
 }
 batch.flush();
}
}
