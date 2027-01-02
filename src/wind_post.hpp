#pragma once
#include "generated/marsh_wind_data.hpp"
#include "wind_motion.hpp"
#include "sprite_outline.hpp"
#include "ridge_snow.hpp"

namespace wind_post {
struct Weather {
 const char* file;
 Color tint;
 float speed,rise,opacity,slope,textureScale,bend;
};
inline constexpr std::array<Weather,3> weather={{
 {"forest",{214,232,206,255},.096875f,.009375f,.226f,.095f,1.f,.016f},
 {"desert",{249,218,159,255},.123f,.016f,.207f,.16f,1.f,.037f},
 {"caldera",{212,208,205,255},.102f,.024f,.278f,.23f,1.62f,.008f},
}};
inline constexpr Weather MarshMist{"marsh",{128,177,106,255},.051f,.0076f,.32f,.075f,1.40f,.022f};
inline std::array<Texture2D,weather.size()> masks{};
inline Shader shader{};
inline RenderTexture2D mistLookup{};
inline int driftUniform=-1,shapeUniform=-1,actorUniform=-1,fieldUniform=-1,spacingUniform=-1;
inline int projection=-1,marshUniform=-1,marshLandUniform=-1,desertUniform=-1,layersUniform=-1;

inline void load(){
 if(shader.id)return;
 snow::load();
 shader=LoadShaderFromMemory(nullptr,R"GLSL(#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
uniform sampler2D texture0;
uniform vec4 drift;
uniform vec4 shape;
uniform vec4 actor;
uniform vec4 field;
uniform vec2 frequencies;
uniform sampler2D marshLand;
uniform vec3 marshProjection;
uniform int marshMist;
uniform int desertWind;
uniform int layers;
out vec4 finalColor;

float paintedMist(vec2 uv,bool nearLayer){
 vec2 local=fract(uv);
 vec2 edge=min(local,1.-local);
 // The lake artwork packs two neutral silhouettes into red and green.
 vec2 density=textureLod(texture0,local,2.4).rg;
 float feather=smoothstep(0.,.11,edge.x)*smoothstep(0.,.16,edge.y);
 return (nearLayer?density.r:density.g)*feather;
}

void main(){
 // A fog bank wraps in world space. Keep the two edge samples so
 // interpolation over the last half texel also fades to zero.
 if(marshMist<0){
  vec2 p=(gl_FragCoord.xy-.5)/marshProjection.xy;
  finalColor=vec4(paintedMist(p,true),paintedMist(p,false),paintedMist(p+vec2(.43,.38),true),1.);
  return;
 }
 vec2 uv=fragTexCoord;
 vec2 pixel=(uv+field.xy)*marshProjection.xy;
 vec2 world=pixel/vec2(1050.,900.);
 float bend=sin(world.y*9.0+world.x*4.0+shape.y)*field.w;
 vec2 nearUV=vec2(world.x*1.24,world.y*2.12+world.x*shape.z+bend)*frequencies*field.z+drift.xy;
 vec2 farUV=vec2(world.x*1.84,world.y*3.18+world.x*shape.z*.75-bend*.66)*frequencies*field.z+drift.zw;
 float nearMask,farMask=0.,between=0.;
 if(marshMist>1){
  vec2 span=vec2(textureSize(texture0,0));
  vec2 tile=(span-1.)/span,gutter=.5/span;
  nearMask=textureLod(texture0,fract(nearUV)*tile+gutter,0.).r;
  if(layers>1){
   vec2 farLayer=textureLod(texture0,fract(farUV)*tile+gutter,0.).gb;
   farMask=farLayer.x;
   if(layers>=3)between=farLayer.y;
  }
 }else if(marshMist!=0){
  nearMask=paintedMist(nearUV,true);
  if(layers>1)farMask=paintedMist(farUV,false);
  if(layers>=3)between=paintedMist(farUV+vec2(.43,.38),true);
 }else{
  nearMask=texture(texture0,nearUV).a;
  if(layers>1)farMask=texture(texture0,farUV).a;
 }
 float veil=clamp(nearMask*1.22+farMask*.65,0.0,1.0);
 if(marshMist!=0){
  veil+=(1.-veil)*.66*between;
  vec2 s=pixel;
  vec2 tile=vec2(s.x/80.+s.y/40.,s.y/40.-s.x/80.);
  float ground=textureLod(marshLand,tile/marshProjection.z,0.).r;
  veil*=mix(.18,1.,smoothstep(.31,.60,ground));
 }
 if(desertWind!=0){
  vec2 s=pixel;
  vec2 tile=vec2(s.x/80.+s.y/40.,s.y/40.-s.x/80.);
  float inset=min(min(tile.x,tile.y),marshProjection.z-1.-max(tile.x,tile.y));
  // Strengthen the wispy edges of the sand without raising the
  // maximum opacity or changing streak spacing, speed or direction.
  veil+=.34*veil*(1.-veil);
  veil*=smoothstep(1.38,4.7,inset);
 }
 if(veil==0.)discard;
 float shelter=mix(.24,1.0,smoothstep(.42,1.37,length((uv-actor.xy)*actor.zw)));
 float edges=smoothstep(.01,.13,uv.y)*(1.0-smoothstep(.90,.995,uv.y));
 float height=mix(1.0-shape.w,1.0,smoothstep(.15,.77,uv.y));
 finalColor=vec4(fragColor.rgb,veil*shape.x*shelter*edges*height);
}
)GLSL");
 driftUniform=GetShaderLocation(shader,"drift");
 shapeUniform=GetShaderLocation(shader,"shape");
 actorUniform=GetShaderLocation(shader,"actor");
 fieldUniform=GetShaderLocation(shader,"field");
 spacingUniform=GetShaderLocation(shader,"frequencies");
 marshUniform=GetShaderLocation(shader,"marshMist");
 desertUniform=GetShaderLocation(shader,"desertWind");
 layersUniform=GetShaderLocation(shader,"layers");
 marshLandUniform=GetShaderLocation(shader,"marshLand");
 projection=GetShaderLocation(shader,"marshProjection");
 if(driftUniform<0||shapeUniform<0||actorUniform<0||fieldUniform<0||spacingUniform<0||
    marshUniform<0||marshLandUniform<0||projection<0)return;
 for(size_t i=0;i<weather.size();i++){
  const std::string path=std::string("assets/sprites/wind/")+weather[i].file+".png";
  if(!FileExists(path.c_str()))continue;
  masks[i]=sprite_outline::loadWhite(path.c_str());
  if(masks[i].id){
   GenTextureMipmaps(&masks[i]);
   SetTextureFilter(masks[i],TEXTURE_FILTER_TRILINEAR);
   SetTextureWrap(masks[i],TEXTURE_WRAP_REPEAT);
  }
 }
}

// Bake the fixed LOD, feathering and constant offset once. The three
// travelling masks, parallax, actor shelter and land coverage stay live.
inline void prepareMist(){
 const auto banks=marsh_art::mistBanks;
 if(!banks.id||mistLookup.id||marshUniform<0||projection<0)return;
 const int w=banks.width,h=banks.height;
 mistLookup=render_targets::colorOnly(w+1,h+1,PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
 if(!mistLookup.texture.id)return;
 SetTextureFilter(mistLookup.texture,TEXTURE_FILTER_BILINEAR);
 SetTextureWrap(mistLookup.texture,TEXTURE_WRAP_CLAMP);
 BeginTextureMode(mistLookup);
 BeginShaderMode(shader);
 const float size[]={float(w),float(h),0};
 const int bake=-1;
 SetShaderValue(shader,projection,size,SHADER_UNIFORM_VEC3);
 SetShaderValue(shader,marshUniform,&bake,SHADER_UNIFORM_INT);
 DrawTexturePro(banks,{0,0,float(banks.width),float(banks.height)},{0,0,float(w+1),float(h+1)},{},0,WHITE);
 EndShaderMode();EndTextureMode();
}

inline void unload(){
 if(mistLookup.id)UnloadRenderTexture(mistLookup);
 mistLookup={};
 snow::snowflakes.unload();
 for(auto& mask:masks){if(mask.id)UnloadTexture(mask);mask={};}
 if(shader.id&&shader.id!=rlGetShaderIdDefault())UnloadShader(shader);
 shader={};
}

inline void draw(){
 if(game.inTower())return;
 if(game.inRidge()){snow::draw();return;}
 if(marshUniform<0)return;
 // 1 keeps the original sampling path on cards without an FP16 target.
 const int marsh=game.inMarsh()?(mistLookup.texture.id?2:1):0;
 const size_t index=game.inVolcano()?2:game.inDesert()?1:0;
 const Texture2D mask=marsh>1?mistLookup.texture:marsh?marsh_art::mistBanks:masks[index];
 if(!mask.id||(marsh&&!marsh_art::land.id))return;
 const Weather& wind=marsh?MarshMist:weather[index];
 const float time=game.time*wind_motion::Rate;
 // Undo the exact projection used by the terrain before evaluating either
 // layer. Camera movement only selects a different view of the same field.
 const Vector2 origin=screenFlat({0,0});
 const float worldSize[]={float(WorldW),float(WorldH),float(MapSize)};
 const float field[]={-origin.x/WorldW,-origin.y/WorldH,wind.textureScale,wind.bend};
 // A wider separation between horizontal streaks leaves the wind visible
 // at the same opacity. Scatter the Caldera's ash on both axes.
 const float ashFrequency=1/wind_motion::ParticleSpacing;
 const float frequencies[]={index==2?ashFrequency:1.f,index==2?ashFrequency:wind_motion::StreakDensity};
 auto wrap=[](float offset){return offset-std::floor(offset);};
 const auto breathe=marsh?marsh_art::sampleMotion(marsh_wind_data::Motion,marsh_wind_data::Period,game.time):Vector4{};
 const float drift[]={wrap(-time*wind.speed+breathe.x),wrap(time*wind.rise+breathe.z),
                      wrap(.41f-time*wind.speed*.56f+breathe.y),wrap(.56f+time*wind.rise*.64f-breathe.z*.72f)};
 const float gust=marsh?breathe.w:.76f+.16f*std::sin(time*.73f+float(index))+.08f*std::sin(time*1.31f);
 const float shape[]={wind.opacity*gust,std::fmod(time*1.02f,2*PI),wind.slope,index==0?.17f:.34f};
 const Vector2 player=screen(game.player);
 const float actor[]={player.x/WorldW,(player.y-47)/WorldH,WorldW/146.f,WorldH/118.f};
 BeginShaderMode(shader);
 SetShaderValue(shader,projection,worldSize,SHADER_UNIFORM_VEC3);
 SetShaderValue(shader,layersUniform,&graphicsQuality.detail().weatherLayers,SHADER_UNIFORM_INT);
 SetShaderValue(shader,driftUniform,drift,SHADER_UNIFORM_VEC4);
 SetShaderValue(shader,shapeUniform,shape,SHADER_UNIFORM_VEC4);
 SetShaderValue(shader,actorUniform,actor,SHADER_UNIFORM_VEC4);
 SetShaderValue(shader,fieldUniform,field,SHADER_UNIFORM_VEC4);
 SetShaderValue(shader,spacingUniform,frequencies,SHADER_UNIFORM_VEC2);
 SetShaderValue(shader,marshUniform,&marsh,SHADER_UNIFORM_INT);
 const int desert=game.inDesert()?1:0;
 SetShaderValue(shader,desertUniform,&desert,SHADER_UNIFORM_INT);
 if(marsh)SetShaderValueTexture(shader,marshLandUniform,marsh_art::land);
 DrawTexturePro(mask,{0,0,float(mask.width),float(mask.height)},{0,0,WorldW,WorldH},{},0,wind.tint);
 EndShaderMode();
}
}
