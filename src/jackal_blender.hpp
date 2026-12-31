#pragma once

namespace jackal_blender {
// Matches the Blender export in tools/media/jackal_blender.py.
inline constexpr int Width=104,Height=120,Pad=2,AnchorX=52,AnchorY=98;
inline constexpr int Facings=48,Walk=24,Attack=15,Fall=12,Frames=Walk+1+Attack+2*Fall;
inline constexpr int Columns=16,Rows=16,PerPage=Columns*Rows/Frames;
inline constexpr int SheetWidth=Columns*(Width+Pad),SheetHeight=Rows*(Height+Pad);
static_assert(Facings%PerPage==0);
struct Region {
 Rectangle source{};
 Vector2 inset{};
 // The turn shader still works in the original 104 x 120 coordinates.
 Rectangle full()const{return {source.x-inset.x,source.y-inset.y,Width,Height};}
 Vector4 window()const{return {inset.x,inset.y,inset.x+source.width,inset.y+source.height};}
 Rectangle onScreen(Rectangle full,float scale)const{
  return {full.x+inset.x*scale,full.y+inset.y*scale,source.width*scale,source.height*scale};
 }
};
struct Page {
 Texture2D texture{};
 CoverageMask alpha;
 std::array<Region,Rows*Columns> frames{};
};

inline Rectangle logicalTile(int n){
 return {float((n%Columns)*(Width+Pad)+1),float((n/Columns)*(Height+Pad)+1),Width,Height};
}

// Keep the logical tiles and anchors for posing and cursor tests. Trim only
// the GPU copy. An extra pixel inside the source and a one-pixel gutter on
// each side retain the original bilinear footprint even at a frame boundary.
inline Region occupied(const Color* frame){
 int x0=Width,y0=Height,x1=0,y1=0;
 for(int y=0;y<Height;++y){
  const auto* line=frame+y*SheetWidth;
  int x=0;
  while(x<Width&&!line[x].a)++x;
  if(x==Width)continue;
  int last=Width-1;
  while(!line[last].a)--last;
  x0=std::min(x0,x);y0=std::min(y0,y);
  x1=std::max(x1,last+1);y1=y+1;
 }
 if(x1==0)x0=y0=0;
 x0=std::max(0,x0-1);y0=std::max(0,y0-1);
 x1=std::min(Width,x1+1);y1=std::min(Height,y1+1);
 return {{0,0,float(x1-x0),float(y1-y0)},{float(x0),float(y0)}};
}

inline Texture2D upload(Page& page,Image image){
 static_assert(Pad==2);
 const auto* rgba=static_cast<const Color*>(image.data);
 const auto frame=[&](int n){
  auto tile=logicalTile(n);
  return rgba+int(tile.y)*SheetWidth+int(tile.x);
 };
 const auto original=[&]{
  for(int n=0;n<Rows*Columns;++n)page.frames[n]={logicalTile(n),{}};
  return LoadTextureFromImage(image);
 };
 std::array<int,Rows*Columns> order;
 for(int n=0;n<Rows*Columns;++n){
  order[n]=n;
  page.frames[n]=occupied(frame(n));
 }
 // Tallest first, so that short falling and resting poses can share a row.
 std::sort(order.begin(),order.end(),[&](int a,int b){
  return page.frames[a].source.height>page.frames[b].source.height;
 });
 int x=0,y=0,w=0,h=0;
 for(int n:order){
  auto& r=page.frames[n].source;
  if(x+int(r.width)+Pad>SheetWidth){x=0;y=h;}
  r.x=float(x+1);r.y=float(y+1);
  x+=int(r.width)+Pad;
  w=std::max(w,x);h=std::max(h,y+int(r.height)+Pad);
 }
 if(h>SheetHeight||w*h==SheetWidth*SheetHeight)return original();
 auto* pixels=static_cast<Color*>(MemAlloc(w*h*sizeof(Color)));
 if(!pixels)return original();
 std::fill_n(pixels,w*h,BLANK);
 for(int n=0;n<Rows*Columns;++n){
  const auto& ref=page.frames[n];
  const auto tile=ref.source;
  auto* dst=pixels+(int(tile.y)-1)*w+int(tile.x)-1;
  const auto* src=frame(n)+(int(ref.inset.y)-1)*SheetWidth+int(ref.inset.x)-1;
  for(int i=0;i<int(tile.height)+Pad;++i)
   std::copy_n(src+i*SheetWidth,int(tile.width)+Pad,dst+i*w);
 }
 auto result=LoadTextureFromImage({pixels,w,h,1,image.format});
 MemFree(pixels);
 return result;
}
inline std::array<Page,Facings/PerPage> pages{};
inline Shader silhouette{};
namespace turn { inline void load();inline void unload(); }

inline bool ready(){return pages.back().texture.id!=0;}

inline void unload(){
 turn::unload();
 for(auto& page:pages){
  if(page.texture.id)UnloadTexture(page.texture);
  page={};
 }
 if(silhouette.id&&silhouette.id!=rlGetShaderIdDefault())UnloadShader(silhouette);
 silhouette={};
}

inline void load(void (*compile)()){
 if(ready())return;
 startup_images::Batch batch;
 auto name=[](char (&path)[96],int i){
  std::snprintf(path,sizeof(path),"assets/desert/jackal-blender/jackal-%02d.png",i);
 };
 char path[96];
 for(int i=0;i<int(pages.size());++i){name(path,i);if(!batch.queue(path))break;}
 batch.during(compile);
 for(int i=0;i<int(pages.size());++i){
  name(path,i);
  if(!FileExists(path)){unload();return;}
  Image image=batch.take(path);
  if(!image.data||image.width!=SheetWidth||image.height!=SheetHeight){
   if(image.data)UnloadImage(image);
   unload();return;
  }
  ImageFormat(&image,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  auto& page=pages[i];
  page.texture=upload(page,image);
  const auto* pixels=static_cast<const Color*>(image.data);
  page.alpha.load(pixels,SheetWidth,SheetHeight);
  UnloadImage(image);
  if(!page.texture.id){unload();return;}
  SetTextureFilter(page.texture,TEXTURE_FILTER_BILINEAR);
 }
 silhouette=LoadShaderFromMemory(nullptr,R"GLSL(#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
uniform sampler2D texture0;
out vec4 finalColor;
void main(){finalColor=vec4(fragColor.rgb,fragColor.a*texture(texture0,fragTexCoord).a);}
)GLSL");
 turn::load();
}

struct Frame {int facing,index;};
inline float facingCoordinate(const AnimationState& a){
 const float heading=a.facingInitialized?a.facingAngle:int(a.direction)*PI/4;
 const auto direction=actorFacing(heading);
 return std::atan2(direction.y,direction.x)*Facings/(2*PI);
}
inline Frame select(const Enemy& enemy,float fall){
 const auto& a=fall>=0&&enemy.deathMotion.facingInitialized?enemy.deathMotion:enemy.animation;
 const int facing=(int(std::lround(facingCoordinate(a)))+Facings)%Facings;
 const auto scrub=[](float t,int length){
  return int(std::lround(std::clamp(t,0.f,1.f)*(length-1)));
 };
 // Use the actual interrupted stride (or pounce) for the first exposure.
 // Ease the last few keys into contact, without blending two silhouettes.
 if(fall>=.5f/(Fall-1)){
  const float phase=fall+.25f*fall*fall*(1.f-fall);
  return {facing,Walk+1+Attack+(enemy.deathScreenSide()>=0?Fall:0)+scrub(phase,Fall)};
 }
 if(const float attack=fall>=0?enemy.deathAction:enemy.volcanoAction();attack>=0)
  return {facing,Walk+1+scrub(attack,Attack)};
 if((a.motionInitialized?a.moveBlend:float(a.moving))<.24f)return {facing,Walk};
 const float cycle=a.phase-std::floor(a.phase);
 return {facing,int(std::lround(cycle*Walk))%Walk};
}

inline const Region& region(Frame f){
 return pages[f.facing/PerPage].frames[(f.facing%PerPage)*Frames+f.index];
}
inline Rectangle tile(Frame f){
 const int cell=(f.facing%PerPage)*Frames+f.index;
 return logicalTile(cell);
}

inline float coverage(const Page& page,Rectangle source,float x,float y){
 if(x<0||x>=Width||y<0||y>=Height)return 0;
 x+=source.x-.5f;y+=source.y-.5f;
 const int left=int(x),top=int(y);
 const float u=x-left,v=y-top;
 const auto& a=page.alpha;
 const int tl=a.at(left,top),bl=a.at(left,top+1);
 const float high=tl+(a.at(left+1,top)-tl)*u;
 const float low=bl+(a.at(left+1,top+1)-bl)*u;
 return high+(low-high)*v;
}

#include "jackal_blender_turn.hpp"

inline bool draw(const Enemy& enemy,float x,float y,Color outline,const Vector2* probe,
                 bool shadow,float scale,float opacity,float fall){
 if(opacity<=0)return false;
 const auto frame=select(enemy,fall);
 const auto& page=pages[frame.facing/PerPage];
 const auto source=tile(frame);
 const Rectangle dest{x-AnchorX*scale,y-AnchorY*scale,Width*scale,Height*scale};
 if(!shadow&&frame.index<Walk&&turn::ready()){
  const auto& motion=fall>=0&&enemy.deathMotion.facingInitialized?enemy.deathMotion:enemy.animation;
  const auto pair=turn::between(motion,frame.index);
  if(pair.amount>.001f&&pair.amount<.999f){
   if(probe)return opacity>=.43f&&turn::cover(pair,{(probe->x-dest.x)/scale,(probe->y-dest.y)/scale})>=105;
   turn::draw(pair,dest,outline,opacity);
   return false;
  }
 }
 if(probe)return opacity>=.43f&&coverage(page,source,(probe->x-dest.x)/scale,(probe->y-dest.y)/scale)>=105;
 const auto& ref=region(frame);
 const Rectangle cropped=ref.onScreen(dest,scale);
 if(outline.a&&!shadow&&silhouette.id&&silhouette.id!=rlGetShaderIdDefault()){
  Color color=outline;color.a=static_cast<unsigned char>(outline.a*opacity);
  BeginShaderMode(silhouette);
  for(Vector2 offset:{Vector2{-1.3f,0},Vector2{1.3f,0},Vector2{0,-1.3f},Vector2{0,1.3f}})
   DrawTexturePro(page.texture,ref.source,{cropped.x+offset.x,cropped.y+offset.y,cropped.width,cropped.height},{},0,color);
  EndShaderMode();
 }
 DrawTexturePro(page.texture,ref.source,cropped,{},0,Fade(WHITE,opacity));
 return false;
}
}
