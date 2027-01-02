#pragma once
#include "tower_atmosphere.hpp"
#include "tower_idle.hpp"

namespace eldrin_art {
inline Texture2D paint{},chamber{};
inline Shader robeFilter{};
inline int alphaBias=-1;
inline std::vector<unsigned char> opacity;
constexpr float Scale=.316f;
// Keep the authored scale for the cinematic close-ups.
constexpr float WorldSize=.76f;
constexpr Vector2 Pivot{125.f,398.f};
// The soles are staggered in the painted pose. Each one bears on the floor.
constexpr std::array<Vector2,3> Contacts{{{85.f,396.f},{161.f,400.f},{57.f,392.f}}};

inline void load(){
 chamber=LoadTexture("assets/media/prolog-obserwatorium/sala.png");
 if(chamber.id){
  GenTextureMipmaps(&chamber);
  SetTextureFilter(chamber,TEXTURE_FILTER_TRILINEAR);
  SetTextureWrap(chamber,TEXTURE_WRAP_CLAMP);
 }
 paint=tower_atmosphere::texture("eldrin.png",true);
 if(!paint.id)return;
 // The painted silhouette already has filtered alpha mipmaps. Increasing
 // sample density alone would select too fine a mip for the robe and staff.
 // Keep full detail on the face and embroidery, average the native opacity.
 if(paint.mipmaps>1){
  robeFilter=LoadShaderFromMemory(nullptr,R"GLSL(#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
uniform sampler2D texture0;
uniform float alphaBias;
out vec4 finalColor;
void main(){
 vec4 detail=texture(texture0,fragTexCoord);
 vec4 edge=texture(texture0,fragTexCoord,alphaBias);
 vec3 color=mix(edge.rgb,detail.rgb,smoothstep(0.1,0.8,detail.a));
 finalColor=fragColor*vec4(color,edge.a);
})GLSL");
  if(robeFilter.id==rlGetShaderIdDefault())robeFilter={};
  if(robeFilter.id)alphaBias=GetShaderLocation(robeFilter,"alphaBias");
 }
 const auto image=LoadImageFromTexture(paint);
 if(!image.data)return;
 Color* pixels=LoadImageColors(image);
 if(pixels){
  opacity.resize(size_t(paint.width)*paint.height);
  for(size_t i=0;i<opacity.size();++i)opacity[i]=pixels[i].a;
  UnloadImageColors(pixels);
 }
 UnloadImage(image);
}
inline void unload(){
 if(chamber.id)UnloadTexture(chamber);chamber={};
 if(paint.id)UnloadTexture(paint);
 if(robeFilter.id)UnloadShader(robeFilter);
 robeFilter={};alphaBias=-1;paint={};opacity.clear();
}
inline Rectangle bounds(Vector2 foot,float size){
 const float scale=size*Scale;
 return {foot.x-Pivot.x*scale,foot.y-Pivot.y*scale,paint.width*scale,paint.height*scale};
}
inline Vector2 contactPoint(Vector2 foot,float size,Vector2 source){
 const float scale=size*Scale;
 return {foot.x+(source.x-Pivot.x)*scale,foot.y+(source.y-Pivot.y)*scale};
}
inline void drawContact(Vector2 foot,float size){
 if(!paint.id)return;
 intro_art::glow(foot.x,foot.y,23.f*size,9.f*size,rgb(24,16,19,108));
 for(size_t i=0;i<Contacts.size();++i){
  const auto point=contactPoint(foot,size,Contacts[i]);
  const bool staff=i==2;
  intro_art::glow(point.x,point.y+.4f*size,(staff?4.5f:10.4f)*size,
                  (staff?2.2f:3.7f)*size,rgb(22,16,18,staff?167:212));
 }
}
inline void draw(Vector2 foot,float size,float time,float casting,bool light=true){
 if(!paint.id){intro_art::mage(foot.x,foot.y,size,time,casting);return;}
 const auto area=bounds(foot,size);
 const auto& rig=size==WorldSize?tower_idle_data::HallEldrin:tower_idle_data::Eldrin;
 const auto render=[&](int grid=1){
  const bool filtered=grid>1&&alphaBias>=0;
  if(filtered){
   const float bias=grid==4?2.f:1.f;
   BeginShaderMode(robeFilter);SetShaderValue(robeFilter,alphaBias,&bias,SHADER_UNIFORM_FLOAT);
  }
  tower_idle::draw(rig,paint,area,false,time,WHITE);
  if(filtered)EndShaderMode();
 };
 if(light)tower_idle::drawFiltered(rig,paint,area,time,false,render);
 else render(); // The shadow mask uses its own projection and shader.
 if(!light||casting<.01f)return;
 const Vector2 crystal=contactPoint(foot,size,{57.f,42.f});
 intro_art::glow(crystal.x,crystal.y,27*size,31*size,Fade(rgb(201,150,255),casting*.42f));
 for(int i=0;i<7;++i){
  const float a=time*(1.9f+.075f*i)+i*2.39f,spread=11.f+19.f*casting;
  const Vector2 p{crystal.x+std::cos(a)*spread,crystal.y+std::sin(a)*(spread*.69f)};
  intro_art::star(p.x,p.y,i%2?1.1f:1.75f,Fade(rgb(225,189,255),casting*.75f));
 }
}
inline bool contains(Vector2 foot,Vector2 point,float time=0){
 if(opacity.empty()){
  const Vector2 local{(point.x-foot.x)/WorldSize,(point.y-foot.y)/WorldSize};
  const float dx=(local.x+4)/30,dy=(local.y+62)/62;
  return dx*dx+dy*dy<=1||CheckCollisionPointRec(local,{-47,-112,12,112});
 }
 const auto b=bounds(foot,WorldSize);
 constexpr float scale=Scale*WorldSize;
 Vector2 source;
 if(!tower_idle::sourceAt(tower_idle_data::HallEldrin,time,{(point.x-b.x)/scale,(point.y-b.y)/scale},source))return false;
 const int x=int(std::floor(source.x)),y=int(std::floor(source.y));
 for(int dy:{-4,0,4})for(int dx:{-4,0,4}){
  const int u=x+dx,v=y+dy;
  if(u>=0&&u<paint.width&&v>=0&&v<paint.height&&opacity[v*paint.width+u]>=124)return true;
 }
 return false;
}
}
