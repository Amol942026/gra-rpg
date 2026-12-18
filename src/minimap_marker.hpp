#pragma once
#include "raymath.h"
#include "instanced_triangles.hpp"
#include <array>
#include <cmath>

namespace minimap_marker {
inline Shader shape{};
inline int centerLoc=-1,headingLoc=-1;
inline InstancedTriangles dots;
inline int centersLoc=-1;
constexpr int BatchSize=128;

inline void load(){
 // One copy of the exact 36-point circle, instanced at the positions of
 // all live enemies. The only per-frame upload is two floats per marker.
 if(dots.load(R"GLSL(#version 330
uniform mat4 mvp;
uniform vec2 centers[128];
uniform vec2 perimeter[36];
void main(){
 int triangle=gl_VertexID/3,corner=gl_VertexID%3;
 vec2 p=centers[gl_InstanceID];
 if(corner!=0)p+=perimeter[(triangle+2-corner)%36];
 gl_Position=mvp*vec4(p,0.,1.);
}
)GLSL",R"GLSL(#version 330
out vec4 finalColor;
void main(){finalColor=vec4(166.,90.,75.,255.)/255.;}
)GLSL")){
  centersLoc=GetShaderLocation(dots.shader,"centers[0]");
  const int perimeter=GetShaderLocation(dots.shader,"perimeter[0]");
  if(centersLoc>=0&&perimeter>=0){
   std::array<Vector2,36> ring{};
   for(int i=0;i<36;i++)ring[i]={1.25f*std::cos((10*i)*DEG2RAD),1.25f*std::sin((10*i)*DEG2RAD)};
   SetShaderValueV(dots.shader,perimeter,ring.data(),SHADER_UNIFORM_VEC2,int(ring.size()));
  }else dots.unload();
 }
 shape=LoadShaderFromMemory(R"GLSL(#version 330
in vec3 vertexPosition;
uniform mat4 mvp;
out vec2 hudPosition;
void main(){
 hudPosition=vertexPosition.xy;
 gl_Position=mvp*vec4(vertexPosition,1.);
}
)GLSL",R"GLSL(#version 330
in vec2 hudPosition;
uniform vec2 center,direction;
out vec4 finalColor;

float lineDistance(vec2 p,vec2 a,vec2 b){
 vec2 s=b-a;
 return length(p-a-s*clamp(dot(p-a,s)/dot(s,s),0.,1.));
}
float side(vec2 a,vec2 b,vec2 p){
 vec2 s=b-a,t=p-a;
 return s.x*t.y-s.y*t.x;
}
void main(){
 vec2 d=hudPosition-center;
 vec2 p=vec2(dot(d,direction),abs(dot(d,vec2(-direction.y,direction.x))));
 vec2 tip=vec2(6.2,0.),corner=vec2(-4.3,4.),notch=vec2(-2.1,0.);
 float edge=min(lineDistance(p,tip,corner),lineDistance(p,corner,notch));
 if(side(tip,corner,p)>=0.&&side(corner,notch,p)>=0.)edge=-edge;
 // Resolve just the edge pixel at the HUD's native render scale.
 float aa=max(.12,.52*length(vec2(dFdx(edge),dFdy(edge))));
 float fill=1.-smoothstep(-aa,aa,edge);
 float mask=1.-smoothstep(-aa,aa,edge-1.03);
 vec3 ink=vec3(255.,235.,174.)/255.;
 vec3 outline=vec3(19.,25.,26.)/255.;
 finalColor=vec4(ink*fill+outline*(mask-fill),mask);
}
)GLSL");
 if(!IsShaderValid(shape)||shape.id==rlGetShaderIdDefault())return;
 centerLoc=GetShaderLocation(shape,"center");
 headingLoc=GetShaderLocation(shape,"direction");
}

inline void enemies(const Vector2* points,int count){
 if(!count)return;
 if(dots.draw(36*3,count,[&]{rlSetUniform(centersLoc,points,SHADER_UNIFORM_VEC2,count);}))return;
 for(int i=0;i<count;i++)DrawCircleV(points[i],1.25f,{166,90,75,255});
}
inline void draw(Vector2 position,Vector2 heading){
 if(centerLoc<0||headingLoc<0){
  const Vector2 tip{position.x+heading.x*6.2f,position.y+heading.y*6.2f};
  const Vector2 left{position.x-heading.x*4.3f-heading.y*4,position.y-heading.y*4.3f+heading.x*4};
  const Vector2 right{position.x-heading.x*4.3f+heading.y*4,position.y-heading.y*4.3f-heading.x*4};
  DrawTriangle(tip,right,left,Color{255,235,174,255});
  return;
 }
 // Premultiplied coverage retains the dark outline over the varied maps.
 BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
 BeginShaderMode(shape);
 SetShaderValue(shape,centerLoc,&position,SHADER_UNIFORM_VEC2);
 SetShaderValue(shape,headingLoc,&heading,SHADER_UNIFORM_VEC2);
 DrawRectangleRec({position.x-9,position.y-9,18,18},WHITE);
 EndShaderMode();
 native_world::endBlendMode();
}

inline void unload(){
 dots.unload();centersLoc=-1;
 if(shape.id&&shape.id!=rlGetShaderIdDefault())UnloadShader(shape);
 shape={};centerLoc=headingLoc=-1;
}
}
