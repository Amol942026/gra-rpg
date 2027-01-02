#pragma once
#include "raymath.h"
#include "instanced_triangles.hpp"
#include <array>
#include <cmath>

namespace minimap_marker {
inline Shader shape{},frameShader{},chart{},symbols{};
inline int frameSizeLoc=-1,rimLoc=-1;
inline void frame(Rectangle r,float radius,Color fill,Color rim){
 if(frameSizeLoc<0){
  DrawRectangleRounded(r,radius*2/r.height,16,fill);
  DrawRectangleRoundedLinesEx(r,radius*2/r.height,16,1.1f,rim);
  return;
 }
 // A margin outside the rectangle gives coverage to the outside of each arc.
 const Vector3 size{r.width*.5f,r.height*.5f,radius};
 const auto edge=ColorNormalize(rim);
 BeginShaderMode(frameShader);
 SetShaderValue(frameShader,frameSizeLoc,&size,SHADER_UNIFORM_VEC3);
 SetShaderValue(frameShader,rimLoc,&edge,SHADER_UNIFORM_VEC4);
 const Texture2D white{rlGetTextureIdDefault(),1,1,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
 DrawTexturePro(white,{0,0,1,1},{r.x-2,r.y-2,r.width+4,r.height+4},{},0,fill);
 EndShaderMode();
}
inline int centerLoc=-1,headingLoc=-1;
inline InstancedTriangles dots;
inline int centersLoc=-1,siteMode=-1;
constexpr int BatchSize=128;

// Use local signed coordinates for small HUD symbols. Both shapes can
// share a batch (the second interval denotes the treasure diamond).
inline void pin(Vector2 p,float radius,Color tint,bool treasure=false){
 if(!symbols.id||symbols.id==rlGetShaderIdDefault()){
  DrawCircleV(p,radius,tint);return;
 }
 const Texture2D white{rlGetTextureIdDefault(),1,1,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
 const float s=radius*1.72f;
 DrawTexturePro(white,{treasure?4.28f:-1.72f,-1.72f,3.44f,3.44f},{p.x-s,p.y-s,s*2,s*2},{},0,tint);
}
inline void load(){
 symbols=LoadShaderFromMemory(nullptr,R"GLSL(#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;
void main(){
 bool treasure=fragTexCoord.x>3.;
 vec2 p=abs(fragTexCoord-vec2(treasure?6.:0.,0.));
 float d=treasure?p.x+p.y:length(p);
 float aa=max(.02,.53*length(vec2(dFdx(d),dFdy(d))));
 finalColor=vec4(fragColor.rgb,fragColor.a*(1.-smoothstep(1.-aa,1.+aa,d)));
}
)GLSL");
 frameShader=LoadShaderFromMemory(nullptr,R"GLSL(#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
uniform vec3 halfSizeRadius;
uniform vec4 rim;
out vec4 finalColor;
void main(){
 vec2 halfSize=halfSizeRadius.xy;
 vec2 p=abs((fragTexCoord*2.-1.)*(halfSize+2.));
 vec2 q=p-halfSize+halfSizeRadius.z;
 float d=length(max(q,0.))+min(max(q.x,q.y),0.)-halfSizeRadius.z;
 float pixel=max(fwidth(d),.001);
 float coverage=1.-smoothstep(-.65*pixel,.65*pixel,d);
 float edge=smoothstep(-1.-.6*pixel,-1.+.6*pixel,d);
 vec4 ink=mix(fragColor,rim,edge);
 finalColor=vec4(ink.rgb,ink.a*coverage);
}
)GLSL");
 if(frameShader.id&&frameShader.id!=rlGetShaderIdDefault()){
  frameSizeLoc=GetShaderLocation(frameShader,"halfSizeRadius");
  rimLoc=GetShaderLocation(frameShader,"rim");
 }
 // One analytic disc per marker. Compute coverage only in a narrow
 // one-pixel rim, so a moving centre never snaps between raster cells.
 if(dots.load(R"GLSL(#version 330
uniform mat4 mvp;
uniform vec2 centers[128];
uniform int siteMode;
out vec2 delta;
void main(){
 const vec2 quad[6]=vec2[](vec2(-1,-1),vec2(-1,1),vec2(1,1),vec2(-1,-1),vec2(1,1),vec2(1,-1));
 delta=quad[gl_VertexID]*(siteMode!=0?4.5:2.9);
 gl_Position=mvp*vec4(centers[gl_InstanceID]+delta,0.,1.);
}
)GLSL",R"GLSL(#version 330
out vec4 finalColor;
in vec2 delta;
uniform int siteMode;
void main(){
 float r=length(delta);
 float aa=max(.12,.55*length(vec2(dFdx(r),dFdy(r))));
 float radius=siteMode!=0?3.:1.4;
 vec3 tint=siteMode!=0?mix(vec3(231,219,186),vec3(15,23,25),smoothstep(1.7-aa,1.7+aa,r)):vec3(255,49,44);
 finalColor=vec4(tint/255.,1.-smoothstep(radius-aa,radius+aa,r));
}
)GLSL")){
  centersLoc=GetShaderLocation(dots.shader,"centers[0]");
  siteMode=GetShaderLocation(dots.shader,"siteMode");
  if(centersLoc<0||siteMode<0)dots.unload();
 }
 // Resolve four subpixel samples of the original chart at each zoom.
 // Never feed the previous HUD image back into the pan.
 chart=LoadShaderFromMemory(nullptr,R"GLSL(#version 330
uniform sampler2D texture0;
in vec2 fragTexCoord;
out vec4 finalColor;
void main(){
 vec2 x=dFdx(fragTexCoord)*.25, y=dFdy(fragTexCoord)*.25;
 finalColor=.25*(texture(texture0,fragTexCoord+x+y,-1.)+texture(texture0,fragTexCoord+x-y,-1.)+
                 texture(texture0,fragTexCoord-x+y,-1.)+texture(texture0,fragTexCoord-x-y,-1.));
}
)GLSL");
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

inline void markers(const Vector2* points,int count,bool locations=false){
 if(!count)return;
 const int mode=locations?1:0;
 if(dots.draw(6,count,[&]{
  rlSetUniform(centersLoc,points,SHADER_UNIFORM_VEC2,count);
  rlSetUniform(siteMode,&mode,SHADER_UNIFORM_INT,1);
 }))return;
 for(int i=0;i<count;++i){
  if(locations){DrawCircleV(points[i],3,{15,23,25,255});DrawCircleV(points[i],1.7f,{231,219,186,255});}
  else DrawCircleV(points[i],1.4f,{255,49,44,255});
 }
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
 if(frameShader.id&&frameShader.id!=rlGetShaderIdDefault())UnloadShader(frameShader);
 if(chart.id&&chart.id!=rlGetShaderIdDefault())UnloadShader(chart);
 if(symbols.id&&symbols.id!=rlGetShaderIdDefault())UnloadShader(symbols);
 symbols={};chart={};frameShader={};frameSizeLoc=rimLoc=-1;
 dots.unload();centersLoc=siteMode=-1;
 if(shape.id&&shape.id!=rlGetShaderIdDefault())UnloadShader(shape);
 shape={};centerLoc=headingLoc=-1;
}
}
