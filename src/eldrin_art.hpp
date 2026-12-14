#pragma once
#include "tower_atmosphere.hpp"
#include "tower_idle.hpp"

namespace eldrin_art {
inline Texture2D paint{};
inline Shader robeFilter{};
inline int alphaBias=-1;
inline std::vector<unsigned char> opacity;
constexpr float Scale=.316f;
constexpr Vector2 Pivot{125.f,398.f};
// The soles are staggered in the painted pose. Each one bears on the floor.
constexpr std::array<Vector2,3> Contacts{{{85.f,396.f},{161.f,400.f},{57.f,392.f}}};

inline void load(){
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
inline void drawContact(Vector2 foot,float size,float time=0){
 if(!paint.id)return;
 const float tap=tower_idle::pose(tower_idle_data::Eldrin,time).weights[3];
 intro_art::glow(foot.x,foot.y,23.f*size,9.f*size,rgb(24,16,19,108));
 for(size_t i=0;i<Contacts.size();++i){
  const auto point=contactPoint(foot,size,Contacts[i]);
  const bool staff=i==2;
  const float lifted=i==0?tap:0.f;
  intro_art::glow(point.x+lifted*1.1f*size,point.y+.4f*size,(staff?4.5f:10.4f-lifted)*size,
                  (staff?2.2f:3.7f+.55f*lifted)*size,rgb(22,16,18,staff?167:int(212-63*lifted)));
 }
}
inline void draw(Vector2 foot,float size,float time,float casting,bool light=true){
 if(!paint.id){intro_art::mage(foot.x,foot.y,size,time,casting);return;}
 const auto area=bounds(foot,size);
 const auto render=[&](int grid=1){
  const bool filtered=grid>1&&alphaBias>=0;
  if(filtered){
   const float bias=grid==4?2.f:1.f;
   BeginShaderMode(robeFilter);SetShaderValue(robeFilter,alphaBias,&bias,SHADER_UNIFORM_FLOAT);
  }
  tower_idle::draw(tower_idle_data::Eldrin,paint,area,false,time,WHITE);
  if(filtered)EndShaderMode();
 };
 if(light)tower_idle::drawFiltered(tower_idle_data::Eldrin,paint,area,time,false,render);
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
  const float dx=(point.x-foot.x+4)/30,dy=(point.y-foot.y+62)/62;
  return dx*dx+dy*dy<=1||CheckCollisionPointRec(point,{foot.x-47,foot.y-112,12,112});
 }
 const auto b=bounds(foot,1);
 Vector2 source;
 if(!tower_idle::sourceAt(tower_idle_data::Eldrin,time,{(point.x-b.x)/Scale,(point.y-b.y)/Scale},source))return false;
 const int x=int(std::floor(source.x)),y=int(std::floor(source.y));
 for(int dy:{-4,0,4})for(int dx:{-4,0,4}){
  const int u=x+dx,v=y+dy;
  if(u>=0&&u<paint.width&&v>=0&&v<paint.height&&opacity[v*paint.width+u]>=124)return true;
 }
 return false;
}
}
