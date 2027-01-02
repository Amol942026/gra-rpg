#pragma once
#include <cstdint>
#include <cstring>
#include "raymath.h"
#include "coverage_mask.hpp"
#include "startup_images.hpp"
#include "generated/field_motion.hpp"
#include "generated/marsh_keeper_stride.hpp"
#include "generated/marsh_keeper_turn.hpp"
#include "generated/marsh_keeper_bell_fit_data.hpp"
#include "generated/marsh_keeper_shoulder_data.hpp"
#include "generated/marsh_turn_frames.hpp"
#include "marsh_leech_art.hpp"
#include "marsh_keeper_fibres.hpp"

namespace marsh_art {
namespace clips=marsh_actor_frames;
namespace turn=marsh_turn_frames;
namespace bell_fit=marsh_keeper_bell_fit;
constexpr int Facings=128, PageCells=64, Poses=4*clips::Frames;
static_assert(bell_fit::Guides.size()==Facings);
constexpr int Divisions=12, Side=Divisions+1, Vertices=Side*Side;
struct Offset { std::int16_t x,y; };
struct Marks { std::int16_t foot[2][3],light[2]; };
static_assert(sizeof(Offset)==4&&sizeof(Marks)==16);
constexpr int ViewCount=512,WalkFrames=12,WalkMargin=12;
inline constexpr bool meshGait(int species){return species==0||species==3;}
struct ViewRect {
 std::uint16_t page,x,y,w,h,left,top;
};
static_assert(sizeof(ViewRect)==14);
struct PaintPage {
 Texture2D texture{};
 CoverageMask alpha;
};
struct Painting {
 std::vector<PaintPage> pages;
 std::vector<ViewRect> views;
 // The packed ViewRect remains byte-compatible with every existing atlas.
 // One bit per original rig cell, in undeformed texture coordinates.
 static_assert(Divisions<=16);
 using Occupancy=std::array<std::uint16_t,Divisions>;
 std::vector<Occupancy> occupancy;
};
struct MotionAtlas {
 std::vector<Offset> offsets;
 std::vector<Marks> marks;
};
inline std::array<Painting,4> paintings{};
inline std::array<Painting,4> walkingPaintings{};
inline std::array<std::vector<Marks>,4> walkingMarks{};
inline std::array<MotionAtlas,4> rigs{};
inline Shader bodyInk{};
// Most marsh layers have no moving mantle, shoulder seams or bell. A small
// shader keeps their atlas sampling and foreleg coverage identical without
// the keeper's large set of uniforms. The full shader remains the fallback.
struct PlainInk {
 Shader shader{};
 int limits=-1,mode=-1,limb=-1;
 void unload(){if(shader.id)UnloadShader(shader);*this={};}
 void load(const char* vertex){
  const auto program=LoadShaderFromMemory(vertex,R"GLSL(#version 330
 in vec2 fragTexCoord;
 in vec4 fragColor;
 uniform sampler2D texture0;
 uniform vec4 viewLimits,limbReveal;
 uniform int mode;
 out vec4 finalColor;
 void main(){
  vec4 color=texture(texture0,clamp(fragTexCoord,viewLimits.xy,viewLimits.zw));
  if(limbReveal.x>0.){
   float row=mod(fragTexCoord.y*float(textureSize(texture0,0).y),limbReveal.y);
   color.a*=limbReveal.x*smoothstep(limbReveal.z,limbReveal.w,row);
  }
  if(mode==2){if(color.a<.62)discard;finalColor=vec4(fragColor.a);return;}
  finalColor=vec4(mode==1?fragColor.rgb:color.rgb*fragColor.rgb,fragColor.a*color.a);
 }
 )GLSL");
  if(!program.id||program.id==rlGetShaderIdDefault())return;
  shader=program;
  limits=GetShaderLocation(shader,"viewLimits");
  mode=GetShaderLocation(shader,"mode");
  limb=GetShaderLocation(shader,"limbReveal");
  if(limits<0||mode<0||limb<0)unload();
 }
 bool begin(int pass,Vector4 bounds,Vector4 reveal={})const{
  if(!shader.id)return false;
  BeginShaderMode(shader);
  SetShaderValue(shader,limits,&bounds,SHADER_UNIFORM_VEC4);
  SetShaderValue(shader,mode,&pass,SHADER_UNIFORM_INT);
  SetShaderValue(shader,limb,&reveal,SHADER_UNIFORM_VEC4);
  return true;
 }
};
inline PlainInk plainInk{};
inline Texture2D barkStrip{};
inline int inkBark=-1,inkBarkFrame=-1,inkCoatProjection=-1;
inline int inkLimits=-1,inkMode=-1,inkLimbReveal=-1,inkLimbPlane=-1;
inline int inkMantleSockets=-1,inkMantlePass=-1,inkClothMotion=-1,inkFoliage=-1;
inline int inkFoliageRoots=-1,inkFoliageView=-1;
inline int inkSleeveVolume=-1;
inline int inkGripBlend=-1;
inline int inkSkinSocket=-1,inkCastSeat=-1,inkBarkDivision=-1,inkBarkWrap=-1,inkMossStencil=-1,inkMossFacing=-1;
inline int inkLeafTips=-1,inkLeafAxis=-1,inkArmLeaves=-1;
inline int inkGrassSide=-1,inkGrassCovers=-1,inkGrassPaint=-1,inkGrassSource=-1;
inline int inkGrassToPaint=-1,inkGrassContact=-1,inkGrassHem=-1,inkGrassRidgeLift=-1,inkGrassArc=-1;
inline int inkWalkYoke=-1;
inline int inkWalkMantle=-1;
inline int inkSleeveFrame=-1,inkSleeveSeat=-1,inkSleeveTufts=-1;
inline PaintPage bellPaint{};
constexpr int BellTileW=72,BellTileH=84;
constexpr float BellSightMin=-.82f,BellSightMax=.70f;
struct BellLayout {int columns,rows,facings,openings;};
inline BellLayout bellLayout(int width,int height){
 if(width==24*BellTileW&&height==22*BellTileH)return {24,22,32,16};
 if(width==18*BellTileW&&height==16*BellTileH)return {18,16,24,12};
 if(width==8*BellTileW&&height==4*BellTileH)return {8,4,1,32};
 return {};
}
inline BellLayout bellLayout(){
 return bellLayout(bellPaint.texture.width,bellPaint.texture.height);
}
inline bool turnedBell(){return bellLayout().facings==32;}
inline int inkBell=-1,inkBellLayout=-1,inkBellPose=-1,inkBellView=-1,inkBellCloak=-1,inkBellCellOrigin=-1;
namespace toad {
constexpr int PartW=40,PartH=48;
constexpr Vector2 Pivot{20.f,14.f};
constexpr float Thigh=18.f,Shin=21.f;
constexpr float UpperArm=12.f,Forearm=15.f;
constexpr int FrontSamples=64;
struct Step {float advance,lift,pitch;};
struct FrontStep {float reach,spread,drop,lead,toeDrop;};
static_assert(sizeof(Step)==12);
static_assert(sizeof(FrontStep)==20);
inline std::array<std::array<Step,2>,clips::Frames> keys{};
inline std::array<std::array<FrontStep,2>,FrontSamples> frontKeys{};
inline int frontKeyCount=0;
inline bool frontDorsal=false,hindDorsal=false;
inline Painting body{};
inline Texture2D limbInk{},frontInk{};
inline std::vector<unsigned char> alpha,frontAlpha;

inline void unload(){
 if(limbInk.id)UnloadTexture(limbInk);
 if(frontInk.id)UnloadTexture(frontInk);
 limbInk={};alpha.clear();
 frontInk={};frontAlpha.clear();
 frontKeyCount=0;
 frontDorsal=false;hindDorsal=false;
 for(const auto& page:body.pages)if(page.texture.id)UnloadTexture(page.texture);
 body={};
}
}
namespace keeper {
constexpr int SleeveW=52,SleeveH=104;
constexpr int FootW=40,FootH=56;
constexpr int PartViews=64,PartColumns=8;
struct Stride {float advance,lift,knee,kneeLift,pitch;};
static_assert(sizeof(Stride)==20);
inline std::array<Vector2,Poses> angles{};
inline std::array<Stride,64> stride{};
inline std::vector<unsigned char> footAlpha;
inline Texture2D footInk{};
inline std::array<std::array<Vector2,2>,ViewCount> sockets{};
inline bool hasSockets=false;
constexpr int RaiseKeys=49;
constexpr float RaiseEnd=melee_data::KeeperStrikeSwingStart;
using RaiseKey=std::array<std::int16_t,4>;
inline std::array<std::array<RaiseKey,RaiseKeys>,Facings> raiseTrack{},outsideRaise{};
inline bool hasRaiseTrack=false;
constexpr int StrokeKeys=33;
inline std::array<std::array<RaiseKey,StrokeKeys>,Facings> strokeTrack{},outsideStroke{};
inline bool hasFrontalStroke=false,hasOutsideRaise=false,hasOutsideStroke=false;
inline std::vector<unsigned char> alpha;
inline Texture2D ink{};
constexpr int GripSteps=6,SkinColumns=32,SkinRows=18;
inline Texture2D skin{};
constexpr int GrassW=64,GrassH=64,GrassCols=32;
constexpr Vector2 GrassOrigin{32.f,24.f};
// Each pair shares a stitch. Paint the sewn crown over the six free blades.
constexpr std::array<int,7> GrassCover{1,5,2,6,4,7,3};
constexpr int GrassSheetHeight=2*PartViews/GrassCols*GrassH;
inline Texture2D shoulderGrass{};
inline Texture2D shoulderTufts{};
constexpr int TuftWidth=40,TuftHeight=32;
inline std::array<unsigned char,TuftWidth*TuftHeight> tuftAlpha{};
inline Texture2D shoulderHem{};
inline std::vector<unsigned char> grassAlpha;
inline std::vector<unsigned char> skinAlpha;
struct BarkMotion {float grip,canopy,extension,tips;};
inline std::array<BarkMotion,65> barkMotion{};
inline bool hasBarkMotion=false;
struct MossMotion {float middle,carry,nearCurl,farCurl,middleCurl;};
inline std::array<MossMotion,257> mossMotion{};
inline bool hasMossMotion=false;

// A section of a sleeve has only 64 cut-outs, while the coat has 512
// views. Store distance to each cut edge, not another set of paintings.
// Each tile is independent, including the two tiles at the yaw seam.
inline Texture2D grassEdges{};
inline std::vector<unsigned char> grassDistances;
inline void buildGrassEdges(){
 const int w=shoulderGrass.width,h=shoulderGrass.height;
 if(!w||!h||grassAlpha.size()!=std::size_t(w)*h)return;
 grassDistances.resize(grassAlpha.size());
 for(int top=0;top<h;top+=GrassH)for(int left=0;left<w;left+=GrassW){
  std::array<float,GrassW*GrassH> distance;
  const auto texel=[&](int i){return (top+i/GrassW)*w+left+i%GrassW;};
  for(int i=0;i<int(distance.size());++i){
   const auto a=grassAlpha[texel(i)];
   distance[i]=a==0||a==255?8.f:std::abs(a/255.f-.5f);
  }
  for(int dir:{1,-1})for(int j=0;j<int(distance.size());++j){
   const int i=dir>0?j:int(distance.size())-1-j;
   const int x=i%GrassW,y=i/GrassW;
   const auto update=[&](int k,float step){
    const bool crosses=(grassAlpha[texel(k)]>=128)!=(grassAlpha[texel(i)]>=128);
    const float d=crosses?std::max(.5f*step,step-distance[k]):step+distance[k];
    distance[i]=std::min(distance[i],d);
   };
   const bool hasSide=x-dir>=0&&x-dir<GrassW;
   if(hasSide)update(i-dir,1.f);
   if(y-dir>=0&&y-dir<GrassH){
    update(i-dir*GrassW,1.f);
    if(hasSide)update(i-dir*(GrassW+1),1.414214f);
    if(x+dir>=0&&x+dir<GrassW)update(i-dir*(GrassW-1),1.414214f);
   }
  }
  for(int i=0;i<int(distance.size());++i){
   const auto at=texel(i);
   const float d=distance[i]*(grassAlpha[at]>=128?16.f:-16.f);
   grassDistances[at]=static_cast<unsigned char>(std::clamp(128.f+d,0.f,255.f));
  }
 }
 Image mask{grassDistances.data(),w,h,1,PIXELFORMAT_UNCOMPRESSED_GRAYSCALE};
 grassEdges=LoadTextureFromImage(mask);
 if(grassEdges.id)SetTextureFilter(grassEdges,TEXTURE_FILTER_BILINEAR);
}
inline void loadSkin(startup_images::Batch& batch){
 Image layers=batch.take("assets/media/mokradla-obrot/keeper-shoulder-grass.png");
 if(layers.data){
  if(layers.width==GrassCols*GrassW&&(layers.height==8*GrassSheetHeight||layers.height==5*GrassSheetHeight)){
   ImageFormat(&layers,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
   // Only the first sheet contains the wood under the moving leaves.
   Image wood=layers;
   wood.height=GrassSheetHeight;
   fibres::sharpenTiles(wood,GrassW,GrassH,.72f);
   shoulderGrass=LoadTextureFromImage(layers);
   if(shoulderGrass.id){
    SetTextureFilter(shoulderGrass,TEXTURE_FILTER_BILINEAR);
    const auto* pixels=static_cast<const Color*>(layers.data);
    grassAlpha.resize(layers.width*layers.height);
    std::transform(pixels,pixels+grassAlpha.size(),grassAlpha.begin(),[](Color c){return c.a;});
   }
  }
  UnloadImage(layers);
 }
 if(shoulderGrass.id){
  buildGrassEdges();
  Image hem=LoadImage("assets/media/mokradla-obrot/keeper-moss-hem.png");
  if(hem.data){
   if(hem.width==2*PartViews&&hem.height==GrassH){
    shoulderHem=LoadTextureFromImage(hem);
    if(shoulderHem.id)SetTextureFilter(shoulderHem,TEXTURE_FILTER_BILINEAR);
   }
   UnloadImage(hem);
  }
 }
 const char* path="assets/media/mokradla-obrot/keeper-bark-motion.bin";
 int bytes=0;
 auto* data=LoadFileData(path,&bytes);
 hasMossMotion=data&&bytes==4+int(sizeof(barkMotion)+sizeof(mossMotion))&&!std::memcmp(data,"KBA3",4);
 hasBarkMotion=hasMossMotion||(data&&bytes==4+int(sizeof(barkMotion))&&!std::memcmp(data,"KBA2",4));
 if(hasBarkMotion)std::memcpy(barkMotion.data(),data+4,sizeof(barkMotion));
 else if(data&&bytes==4+65*3*int(sizeof(float))&&!std::memcmp(data,"KBA1",4)){
  for(std::size_t i=0;i<barkMotion.size();i++){
   std::array<float,3> key{};
   std::memcpy(key.data(),data+4+sizeof(key)*i,sizeof(key));
   barkMotion[i]={key[0],key[1],key[2],key[1]};
  }
  hasBarkMotion=true;
 }
 if(hasBarkMotion)hasBarkMotion=std::all_of(barkMotion.begin(),barkMotion.end(),[](BarkMotion k){
  return k.grip>=0&&k.grip<=1&&k.canopy>=0&&k.canopy<=1&&k.extension>=0&&k.extension<=1&&k.tips>=0&&k.tips<=1;
 });
 if(hasMossMotion){
  std::memcpy(mossMotion.data(),data+4+sizeof(barkMotion),sizeof(mossMotion));
  hasMossMotion=hasBarkMotion&&std::all_of(mossMotion.begin(),mossMotion.end(),[](MossMotion k){
   return k.middle>=0&&k.middle<=1&&k.carry>=0&&k.carry<=1&&
          std::abs(k.nearCurl)<=.75f&&std::abs(k.farCurl)<=.75f&&std::abs(k.middleCurl)<=.75f;
  });
 }
 if(data)UnloadFileData(data);
 Image image=batch.take("assets/media/mokradla-obrot/keeper-arm-skin.png");
 if(!image.data)return;
 if(image.width==SkinColumns*SleeveW&&image.height==SkinRows*SleeveH){
  ImageFormat(&image,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  // Slots 7 and 8 encode the hem and leaf masks in RGB, not paint.
  Image arms=image;
  arms.height=(GripSteps+1)*PartViews/SkinColumns*SleeveH;
  fibres::sharpenTiles(arms,SleeveW,SleeveH,.54f);
  const auto* pixels=static_cast<const Color*>(image.data);
  skinAlpha.resize(image.width*image.height);
  std::transform(pixels,pixels+skinAlpha.size(),skinAlpha.begin(),[](Color c){return c.a;});
  skin=LoadTextureFromImage(image);
  if(skin.id)SetTextureFilter(skin,TEXTURE_FILTER_BILINEAR);
 }
 UnloadImage(image);
}
inline constexpr int CloakFirstRow=64,CloakRowStep=8,CloakRows=10;
inline constexpr int StrikeFirstRow=4,StrikeRowStep=4,StrikeRows=38;
inline std::vector<std::array<Vector2,CloakRows>> cloakEdges;
inline std::vector<std::array<Vector2,StrikeRows>> strikeEdges;

template<std::size_t Rows>inline void loadSleeveEdges(std::vector<std::array<Vector2,Rows>>& edges,
                                                      int first,int step,Vector2 empty){
 const auto& painting=paintings[3];
 edges.resize(painting.views.size());
 for(std::size_t view=0;view<painting.views.size();view++){
  const auto& rect=painting.views[view];
  const auto& page=painting.pages[rect.page];
  for(std::size_t i=0;i<Rows;i++){
   const int y=first+int(i)*step;
   Vector2 range{};
   int rows=0;
   for(int row=y-1;row<=y+1;row++){
    if(row<rect.top||row>=rect.top+rect.h)continue;
    const int scanY=rect.y+row-rect.top;
    int lo=0,hi=rect.w-1;
    while(lo<rect.w&&page.alpha.at(rect.x+lo,scanY)<156)lo++;
    while(hi>lo&&page.alpha.at(rect.x+hi,scanY)<156)hi--;
    if(lo==rect.w)continue;
    range.x+=rect.left+lo+.5f;range.y+=rect.left+hi+.5f;rows++;
   }
   edges[view][i]=rows?Vector2{range.x/rows,range.y/rows}:empty;
  }
 }
}
constexpr int BellSamples=64;
inline std::array<std::array<Vector2,BellSamples>,3> bellMotion{};
inline bool hasBellMotion=false;

inline void loadBellMotion(){
 const char* path="assets/media/mokradla-obrot/keeper-bell-motion.bin";
 bellMotion={};hasBellMotion=false;
 if(!FileExists(path))return;
 int size=0;
 auto* data=LoadFileData(path,&size);
 if(data&&size==4+int(sizeof(bellMotion))&&!std::memcmp(data,"KBL1",4)){
  std::memcpy(bellMotion.data(),data+4,sizeof(bellMotion));
  hasBellMotion=std::all_of(bellMotion.begin(),bellMotion.end(),[](const auto& track){
   return std::all_of(track.begin(),track.end(),[](Vector2 key){
    return std::abs(key.x)<1.f&&std::abs(key.y)<1.f;
   });
  });
 }
 if(data)UnloadFileData(data);
 if(!hasBellMotion)bellMotion={};
}

inline void loadPartPaint(const char* path,int w,int h,Texture2D& tex,std::vector<unsigned char>& mask){
 Image image=LoadImage(path);
 if(!image.data)return;
 const bool directional=image.width==2*w*PartColumns&&image.height==2*h*(PartViews/PartColumns);
 if(directional||(image.width==2*w&&image.height==2*h)){
  ImageFormat(&image,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  fibres::sharpenTiles(image,w,h,.94f);
  const auto* color=static_cast<const Color*>(image.data);
  mask.resize(image.width*image.height);
  std::transform(color,color+mask.size(),mask.begin(),[](Color c){return c.a;});
  tex=LoadTextureFromImage(image);
  if(tex.id)SetTextureFilter(tex,TEXTURE_FILTER_BILINEAR);
 }
 UnloadImage(image);
}

inline std::array<int,2> partOrigin(Texture2D tex,int w,int h,int view,int side,int part){
 if(tex.width==2*w)view=0;
 return {{(2*(view%PartColumns)+(side+1)/2)*w,(2*(view/PartColumns)+part)*h}};
}

inline void loadFeet(){
 const char* path="assets/media/mokradla-obrot/keeper-stride.bin";
 if(!FileExists(path))return;
 int size=0;
 auto* data=LoadFileData(path,&size);
 const bool valid=data&&size==4+int(sizeof(stride))&&!std::memcmp(data,"KGS1",4);
 if(valid)std::memcpy(stride.data(),data+4,sizeof(stride));
 if(data)UnloadFileData(data);
 if(!valid||!std::all_of(stride.begin(),stride.end(),[](Stride s){
  return std::abs(s.advance)<30&&s.lift>=0&&s.lift<18&&std::abs(s.knee)<30&&
         std::abs(s.kneeLift)<20&&std::abs(s.pitch)<.6f;
 }))return;
 loadPartPaint("assets/media/mokradla-obrot/keeper-feet.png",FootW,FootH,footInk,footAlpha);
}

inline void load(startup_images::Batch& batch){
 int raiseBytes=0;
 auto* raise=LoadFileData("assets/media/mokradla-obrot/keeper-raise.bin",&raiseBytes);
 hasOutsideStroke=raise&&raiseBytes==4+int(2*sizeof(raiseTrack)+2*sizeof(strokeTrack))&&!std::memcmp(raise,"KRP4",4);
 if(hasOutsideStroke)std::memcpy(outsideStroke.data(),raise+raiseBytes-sizeof(outsideStroke),sizeof(outsideStroke));
 hasOutsideRaise=hasOutsideStroke||(raise&&raiseBytes==4+int(2*sizeof(raiseTrack)+sizeof(strokeTrack))&&!std::memcmp(raise,"KRP3",4));
 hasFrontalStroke=hasOutsideRaise||(raise&&raiseBytes==4+int(sizeof(raiseTrack)+sizeof(strokeTrack))&&!std::memcmp(raise,"KRP2",4));
 if(hasOutsideRaise)std::memcpy(outsideRaise.data(),raise+4+sizeof(raiseTrack)+sizeof(strokeTrack),sizeof(outsideRaise));
 hasRaiseTrack=hasFrontalStroke||(raise&&raiseBytes==4+int(sizeof(raiseTrack))&&!std::memcmp(raise,"KRP1",4));
 if(hasRaiseTrack)std::memcpy(raiseTrack.data(),raise+4,sizeof(raiseTrack));
 if(hasFrontalStroke)std::memcpy(strokeTrack.data(),raise+4+sizeof(raiseTrack),sizeof(strokeTrack));
 if(raise)UnloadFileData(raise);
 const char* track="assets/media/mokradla-obrot/keeper-arms.bin";
 if(!FileExists(track))return;
 int size=0;
 auto* data=LoadFileData(track,&size);
 const int keyBytes=4+int(sizeof(angles));
 const bool registered=data&&size==keyBytes+int(sizeof(sockets))&&!std::memcmp(data,"KAR2",4);
 const bool valid=registered||(data&&size==keyBytes&&!std::memcmp(data,"KAR1",4));
 if(valid)std::memcpy(angles.data(),data+4,sizeof(angles));
 if(registered)std::memcpy(sockets.data(),data+keyBytes,sizeof(sockets));
 hasSockets=registered&&std::all_of(sockets.begin(),sockets.end(),[](const auto& pair){
  return std::all_of(pair.begin(),pair.end(),[](Vector2 p){
   return p.x>=20&&p.x<=184&&p.y>=34&&p.y<=79;
  });
 });
 if(data)UnloadFileData(data);
 if(!valid||!std::all_of(angles.begin(),angles.end(),[](Vector2 key){
  return std::isfinite(key.x)&&std::isfinite(key.y)&&std::abs(key.x)<1.5f&&std::abs(key.y)<1.5f;
 }))return;
 loadPartPaint("assets/media/mokradla-obrot/keeper-sleeves.png",SleeveW,SleeveH,ink,alpha);
 if(ink.id){
  loadSkin(batch);
  loadSleeveEdges(cloakEdges,CloakFirstRow,CloakRowStep,{74.f,130.f});
  loadSleeveEdges(strikeEdges,StrikeFirstRow,StrikeRowStep,{102.f,102.f});
 }
}
}
inline unsigned rigRevision=0;
static_assert(paintings.size()==BellKeeper-PeatToad+1);
inline bool needsWalkCels(int species){
 return !meshGait(species)&&(species!=leech::Species||!leech::ready());
}

inline bool ready(){
 if(!bodyInk.id)return false;
 for(int s=0;s<int(paintings.size());s++){
  if(rigs[s].offsets.empty()||rigs[s].marks.empty()||paintings[s].views.empty())return false;
  if(needsWalkCels(s)&&(walkingPaintings[s].views.size()!=Facings*WalkFrames||
                  walkingMarks[s].size()!=Facings*WalkFrames))return false;
  for(const auto& page:paintings[s].pages)if(!page.texture.id)return false;
  for(const auto& page:walkingPaintings[s].pages)if(!page.texture.id)return false;
 }
 return true;
}
inline void unloadActors(){
 if(barkStrip.id)UnloadTexture(barkStrip);
 barkStrip={};
 plainInk.unload();
 if(bodyInk.id)UnloadShader(bodyInk);
 if(bellPaint.texture.id)UnloadTexture(bellPaint.texture);
 if(keeper::ink.id)UnloadTexture(keeper::ink);
 if(keeper::skin.id)UnloadTexture(keeper::skin);
 if(keeper::shoulderGrass.id)UnloadTexture(keeper::shoulderGrass);
 keeper::shoulderGrass={};
 if(keeper::shoulderTufts.id)UnloadTexture(keeper::shoulderTufts);
 keeper::shoulderTufts={};
 if(keeper::shoulderHem.id)UnloadTexture(keeper::shoulderHem);
 keeper::shoulderHem={};
 if(keeper::grassEdges.id)UnloadTexture(keeper::grassEdges);
 keeper::grassEdges={};
 keeper::grassDistances.clear();
 keeper::grassAlpha.clear();
 keeper::skin={};
 keeper::skinAlpha.clear();
 keeper::hasBarkMotion=keeper::hasMossMotion=false;
 if(keeper::footInk.id)UnloadTexture(keeper::footInk);
 bodyInk={};
 bellPaint={};
 keeper::ink={};
 keeper::footInk={};
 keeper::alpha.clear();
 keeper::footAlpha.clear();
 keeper::hasSockets=false;
 keeper::hasRaiseTrack=false;
 keeper::hasFrontalStroke=keeper::hasOutsideRaise=keeper::hasOutsideStroke=false;
 keeper::cloakEdges.clear();
 keeper::strikeEdges.clear();
 toad::unload();
 leech::unload();
 for(auto* group:{&paintings,&walkingPaintings})for(auto& painting:*group){
  for(auto& page:painting.pages)if(page.texture.id)UnloadTexture(page.texture);
  painting={};
 }
 for(auto& marks:walkingMarks)marks.clear();
 for(auto& rig:rigs)rig={};
 ++rigRevision;
}
inline bool readViews(int s,Painting& painting,const char* path,int count){
 int size=0;
 unsigned char* data=LoadFileData(path,&size);
 if(!data)return false;
 std::array<std::uint16_t,4> header{};
 bool valid=size==12+count*int(sizeof(ViewRect))&&!std::memcmp(data,"MVI1",4);
 if(valid){
  std::memcpy(header.data(),data+4,8);
  valid=header[0]==s&&header[1]==count&&header[2]>0&&header[2]<=count&&header[3]==0;
 }
 if(valid){
  painting.pages.resize(header[2]);
  painting.views.resize(count);
  std::memcpy(painting.views.data(),data+12,count*sizeof(ViewRect));
 }
 UnloadFileData(data);
 return valid;
}
inline Painting::Occupancy paintedCells(const PaintPage& page,const ViewRect& rect,int w,int h){
 Painting::Occupancy rows{};
 // Match the shader's clamp to the outer texel centres, even on legacy
 // pages with opaque edge texels. Keep the bilinear footprint either side.
 for(int y=0;y<Divisions;y++){
  const int t=std::clamp(y*h/Divisions-rect.top-1,0,rect.h-1);
  const int b=std::clamp((y+1)*h/Divisions-rect.top+1,0,rect.h-1);
  for(int x=0;x<Divisions;x++){
   const int l=std::clamp(x*w/Divisions-rect.left-1,0,rect.w-1);
   const int r=std::clamp((x+1)*w/Divisions-rect.left+1,0,rect.w-1);
   for(int line=t;line<=b;line++){
    int scan=l;
    while(scan<=r&&!page.alpha.at(rect.x+scan,rect.y+line))++scan;
    if(scan<=r){
     rows[y]|=1u<<x;
     break;
    }
   }
  }
 }
 return rows;
}
// Every source frame projects the same strip of bark onto a different
// silhouette. Read just its central meridian before releasing the CPU pixels.
// Its subpixel centre is the midpoint between the two alpha coverage edges.
inline void readBarkMeridians(const Painting& painting,int page,const Image& image,std::vector<Color>& strip){
 const auto* rgba=static_cast<const Color*>(image.data);
 for(int i=0;i<ViewCount;++i){
  auto r=painting.views[i];
  if(r.page!=page||r.x+r.w>image.width||r.y+r.h>image.height||r.top+r.h>turn::CellH[3])continue;
  for(int y=0;y<r.h;++y){
   auto row=rgba+(r.y+y)*image.width+r.x;
   int left=0,right=r.w-1;
   while(left<right&&!row[left].a)++left;
   while(right>left&&!row[right].a)--right;
   if(right-left<2)continue;
   float x=(left+right+(int(row[right].a)-int(row[left].a))/255.f)*.5f;
   strip[(r.top+y)*ViewCount+i]=ColorLerp(row[int(x)],row[int(x)+1],x-int(x));
  }
 }
}
// One continuous turn of the trunk, from the collar to the ragged hem.
// The individual moss tufts and their contact shadows share the bark's
// coordinates. Only change pigment, keeping the original coverage for
// the bell, articulated sleeves, shadow and pointer tests.
inline constexpr int MossTop=54,MossRows=84;
inline constexpr char MossPath[]="assets/media/dzwonnik-mech/keeper-moss.png";
namespace keeper {
// Two loose ends from the existing moss strip. Mirror the first one on the
// other side of the centre lock. Remove the baked ground shadow from the
// alpha once, so it cannot float outside the arm or intercept the cursor.
inline void loadShoulderTufts(const Color* moss){
 std::array<Color,TuftWidth*TuftHeight> pixels{};
 for(int i=0;i<2;++i)for(int y=-6;y<26;++y)for(int x=-10;x<10;++x){
  const Color* source=moss+((i?31:47)+std::max(y,2))*ViewCount+(i?498:318)+x;
  const Color c=*source;
  const float along=y+.5f,across=std::abs(x+.5f)+.59f*std::max(0.f,along-17.f);
  const float alpha=marsh_leech::ease((c.a/255.f-.56f)/.34f)*marsh_leech::ease((c.g/255.f-.055f)/.13f)
                   *marsh_leech::ease((9.f-across)/3.f)*marsh_leech::ease((25.f-along)/3.f);
  const int at=(y+6)*TuftWidth+i*20+10+x;
  const auto channel=[alpha](unsigned char value){return static_cast<unsigned char>(value*alpha+.5f);};
  const auto tip=fibres::relief(c,[&](int dx,int dy){return source[dy*ViewCount+dx];});
  pixels[at]={channel(tip.r),channel(tip.g),channel(tip.b),channel(255)};
 }
 for(int i=0;i<2;++i)fibres::sleeve(pixels.data()+20*i,TuftWidth,i);
 std::transform(pixels.begin(),pixels.end(),tuftAlpha.begin(),[](Color c){return c.a;});
 Image cells{pixels.data(),TuftWidth,TuftHeight,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
 fibres::sharpenTiles(cells,TuftWidth/2,TuftHeight,.78f,fibres::Alpha::Premultiplied);
 shoulderTufts=LoadTextureFromImage(cells);
 if(shoulderTufts.id)SetTextureFilter(shoulderTufts,TEXTURE_FILTER_BILINEAR);
}
}
inline void paintTrunkMoss(std::vector<Color>& strip,bool loadTufts){
 static_assert(MossTop+MossRows<=turn::CellH[3]);
 if(!FileExists(MossPath))return;
 Image moss=LoadImage(MossPath);
 if(!moss.data)return;
 if(moss.width==ViewCount&&moss.height==MossRows){
  ImageFormat(&moss,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  const auto* src=static_cast<const Color*>(moss.data);
  if(loadTufts)keeper::loadShoulderTufts(src);
  for(int i=0;i<ViewCount*MossRows;++i){
   auto& wood=strip[MossTop*ViewCount+i];
   const auto tuft=src[i];
   if(!tuft.a)continue;
   const auto alpha=wood.a;
   wood=ColorLerp(wood,tuft,tuft.a/255.f);
   wood.a=alpha;
  }
 }
 UnloadImage(moss);
}
// The top of the mantle is cut into moving sprigs by the sleeve renderer.
// Tint the source views once, so a strand goes with its sprig as the arm
// lifts it. The wood revealed underneath must not carry a second copy.
inline constexpr int FringeTop=18,FringeRows=72;
inline constexpr char FringePath[]="assets/media/dzwonnik-wlokna/keeper-fringe.png";
inline std::vector<Vector4> loadMantleFringe(){
 std::vector<Vector4> fringe;
 if(!FileExists(FringePath))return fringe;
 Image atlas=LoadImage(FringePath);
 if(!atlas.data)return fringe;
 if(atlas.width==ViewCount&&atlas.height==FringeRows){
  ImageFormat(&atlas,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  const auto* src=static_cast<const Color*>(atlas.data);
  fringe.resize(ViewCount*FringeRows);
  // Filter premultiplied colours. Transparent gaps must not tint fine tips.
  std::transform(src,src+fringe.size(),fringe.begin(),[](Color c){
   const float a=c.a/255.f;
   return Vector4{c.r*a,c.g*a,c.b*a,a};
  });
 }
 UnloadImage(atlas);
 return fringe;
}
inline void layFibre(Color& c,Vector4 fibre){
 if(fibre.w<=0.f)return;
 const auto over=[&](unsigned char value,float pigment){
  return static_cast<unsigned char>(std::min(255.f,value*(1-fibre.w)+pigment+.5f));
 };
 c={over(c.r,fibre.x),over(c.g,fibre.y),over(c.b,fibre.z),c.a};
}
// The front and rear of the trunk pass through the same broad flat centre.
// Invert the projected arcs from the Blender tracks. All parts of one
// vertical strand keep their length, but slow and rise at the silhouette.
// Continue along the tangent before the derivative at the rim is singular.
inline Vector2 coatUV(float heading,float x){
 const auto& p=marsh_keeper_turn::Projection;
 const float dx=x/p[0],t=std::clamp(dx,-p[2],p[2]);
 const float depth=std::sqrt(1.f-t*t),extra=(dx-t)/depth;
 return {heading+(std::asin(t)+extra)*p[3],p[1]*(1.f-depth+t*extra)};
}
// The directional drawings have different amounts of moss on each side.
// Register only their cut edges, once at import. Pigment remains in the
// unscaled coordinate system of coatUV, as do the shoulder sockets.
inline void registerKeeperOutline(const Painting& painting,int page,Image& image){
 using namespace marsh_keeper_stride;
 constexpr int centre=turn::AnchorX[3],height=turn::CellH[3];
 auto* pixels=static_cast<Color*>(image.data);
 const auto ease=[](float x){x=std::clamp(x,0.f,1.f);return x*x*(3-2*x);};
 for(int i=0;i<ViewCount;++i){
  const auto& r=painting.views[i];
  if(r.page!=page||r.x+r.w>image.width||r.y+r.h>image.height||
     r.top+r.h>height||r.left>=centre||r.left+r.w<=centre)continue;
  const float angle=float(i)/ViewCount;
  const float scale=field_motion::sample(field_motion::keeperWidth,angle);
  const float forward=std::cos(2*PI*angle);
  keeper::fibres::sharpen(pixels+r.y*image.width+r.x,image.width,r.w,r.h,.86f);
  const float profile=forward*forward;
  // A small perspective allowance for the overhanging hood seen in profile.
  const float taper=.10f*profile*(std::sin(2*PI*angle)-profile);
  for(int side:{-1,1}){
   const int origin=centre-r.left-(side<0);
   const int count=side<0?origin+1:r.w-origin;
   if(count<4||count>turn::CellW[3])continue;
   std::array<float,height> span{};
   for(int y=0;y<r.h;++y){
    const auto* line=pixels+(r.y+y)*image.width+r.x+origin;
    unsigned sum=0;
    for(int x=0;x<count;++x)sum+=line[side*x].a;
    span[r.top+y]=sum/255.f;
   }
   for(int k=0;k<int(Profile.size());++k){
    const int row=FirstRow+k;
    if(row<r.top||row>=r.top+r.h)continue;
    const auto p=Profile[k];
    const float weight=ease(k/7.f)*ease((122-row)/8.f);
    if(weight<=0)continue;
    // Keep fine leaf tips. Only the broad lobes of the outline are shared.
    const float detail=span[row]-.25f*(span[row-2]+span[row-1]+span[row+1]+span[row+2]);
    const float target=(p.radius+side*forward*p.forward+taper)/scale;
    // These rows are solid up to one partially covered texel. Move the
    // subpixel edge once, without resampling the old alpha or the fibres.
    const float end=std::clamp(Lerp(span[row],target+.48f*detail,weight),0.f,count-1.f);
    auto* line=pixels+(r.y+row-r.top)*image.width+r.x+origin;
    for(int x=0;x<count;++x)
     line[side*x].a=static_cast<unsigned char>(255.f*std::clamp(end-x,0.f,1.f)+.5f);
   }
  }
  if(r.top<=21&&r.top+r.h>46)
   keeper::fibres::crest(pixels+r.y*image.width+r.x,image.width,r.w,r.left-centre,r.top,scale,2*PI*angle);
 }
}
inline void paintMantleFringe(const Painting& painting,int page,Image& image,const std::vector<Vector4>& fringe){
 if(fringe.empty())return;
 auto* rgba=static_cast<Color*>(image.data);
 for(int i=0;i<ViewCount;++i){
  const auto& r=painting.views[i];
  if(r.page!=page||r.x+r.w>image.width||r.y+r.h>image.height)continue;
  const float width=field_motion::sample(field_motion::keeperWidth,float(i)/ViewCount);
  const float heading=float(i)/ViewCount;
  for(int x=0;x<r.w;++x){
   const auto uv=coatUV(heading,(r.left+x+.5f-turn::AnchorX[3])*width);
   const float column=uv.x*ViewCount;
   const int whole=int(std::floor(column)),a=(whole%ViewCount+ViewCount)%ViewCount,b=(a+1)%ViewCount;
   const float tx=column-whole;
   const float top=FringeTop+4-uv.y;
   const int start=int(std::ceil(top));
   const float ty=start-top;
   const int end=std::min(int(r.h),start-r.top+FringeRows-1);
   for(int y=std::max(0,std::max(start,FringeTop)-r.top);y<end;++y){
    auto& c=rgba[(r.y+y)*image.width+r.x+x];
    if(!c.a)continue;
    const auto* row=fringe.data()+(r.top+y-start)*ViewCount;
    layFibre(c,Vector4Lerp(Vector4Lerp(row[a],row[b],tx),
                          Vector4Lerp(row[ViewCount+a],row[ViewCount+b],tx),ty));
   }
  }
 }
}
inline void composeBark(std::vector<Color>& strip,const std::vector<Vector4>& fringe,bool loadTufts=false){
 // A central sample and linear texture filtering each integrate a fraction
 // of a texel. Restore small luminance details on the cyclic strip only.
 const auto samples=strip;
 auto luminance=[&](int i){auto c=samples[i];return .27f*c.r+.64f*c.g+.09f*c.b;};
 for(int y=1;y<turn::CellH[3]-1;++y)for(int x=0;x<ViewCount;++x){
  const int row=y*ViewCount,i=row+x;
  const float sides=luminance(row+(x+ViewCount-2)%ViewCount)+luminance(row+(x+2)%ViewCount);
  const float topBottom=luminance(i-ViewCount)+luminance(i+ViewCount);
  const float delta=std::clamp(.65f*(luminance(i)-.25f*(sides+topBottom)),-21.f,21.f);
  auto sharpen=[&](unsigned char v){return static_cast<unsigned char>(std::clamp(v+delta+.5f,0.f,255.f));};
  Color c=samples[i];strip[i]={sharpen(c.r),sharpen(c.g),sharpen(c.b),c.a};
 }
 // Anchor the loose fibres on the same continuous material as the bark.
 // Keep the angular strip at native resolution until the final projection.
 constexpr int collar=FringeTop+4;
 static_assert(collar+FringeRows<=turn::CellH[3]);
 for(std::size_t i=0;i<fringe.size();++i)layFibre(strip[collar*ViewCount+i],fringe[i]);
 paintTrunkMoss(strip,loadTufts);
 // Second half: the same trunk before adding any moss. Moving hems expose
 // this material through their masks, never a different baked facing.
 strip.insert(strip.end(),samples.begin(),samples.end());
}
// Paint once around the trunk. The two sides meet under the shoulders
// at bearings 0 and 1/2. Keep the old crown, ragged hem, and bare wood
// under the movable leaves, including their original silhouette.
inline bool paintKeeperCoat(std::vector<Color>& strip){
 constexpr int width=320,height=104,top=29,overlap=width-ViewCount/2;
 static_assert(top+height<=turn::CellH[3]&&overlap==64);
 auto panel=[](const char* path){
  Image image=FileExists(path)?LoadImage(path):Image{};
  if(!image.data)return Image{};
  if(image.width!=width||image.height!=height){UnloadImage(image);return Image{};}
  ImageFormat(&image,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  return image;
 };
 auto front=panel("assets/media/dzwonnik-tulow/keeper-front.png");
 auto back=panel("assets/media/dzwonnik-tulow/keeper-back.png");
 const bool complete=front.data&&back.data;
 if(complete){
  const auto* leaves=static_cast<const Color*>(front.data);
  const auto* roots=static_cast<const Color*>(back.data);
  const auto channel=[](float v){return static_cast<unsigned char>(std::clamp(v+.5f,0.f,255.f));};
  for(int x=0;x<ViewCount;++x){
   const int f=(x+overlap/2)%ViewCount,b=(f+ViewCount/2)%ViewCount;
   const float foliage=marsh_leech::ease((std::min(f,width-1-f)-16.f)/32.f);
   for(int y=0;y<height;++y){
    auto& wood=strip[(y+top)*ViewCount+x];
    const auto alpha=wood.a;
    const float fade=marsh_leech::ease(std::min(y/19.f,(height-1-y)/14.f));
    // Keep the fern shadows cool against the warmer ridges on the back.
    Color pigment{};
    if(b<width){
     const auto c=roots[y*width+b];
     pigment={channel(1.17f*c.r-3),channel(1.26f*c.g-3),channel(1.32f*c.b+1),255};
    }
    if(f<width){
     const auto c=leaves[y*width+f];
     const Color moss{channel(1.09f*c.r-3),channel(1.19f*c.g-2),channel(1.31f*c.b+.117f*c.g+4),255};
     pigment=ColorLerp(pigment,moss,foliage);
    }
    wood=ColorLerp(wood,pigment,fade);
    wood.a=alpha;
   }
  }
 }
 if(front.data)UnloadImage(front);
 if(back.data)UnloadImage(back);
 return complete;
}
inline void lightKeeperMoss(std::vector<Color>& strip){
 // Only the dressed half receives the hanging fronds. The other half is
 // revealed by the moving shoulder and must stay bare.
 const auto original=std::vector<Color>(strip.begin(),strip.begin()+ViewCount*turn::CellH[3]);
 for(int y=30;y<132;++y)for(int x=0;x<ViewCount;++x){
  const auto at=[&](int dx,int dy){
   return original[(y+dy)*ViewCount+(x+dx*3+ViewCount)%ViewCount];
  };
  strip[y*ViewCount+x]=keeper::fibres::relief(at(0,0),at);
 }
}
// Band-limit the 512 meridians of the coat in material space. Filter
// all four loops once at load time. Wrap each row independently
// to keep the seam and the outline stable. No averaging of animation frames.
inline void filterBark(std::vector<Color>& strip){
 static_assert(ViewCount==512);
 constexpr int height=turn::CellH[3];
 constexpr int area=ViewCount*height;
 using keeper::fibres::Alpha;
 for(std::size_t offset=0;offset<strip.size();offset+=area){
  const auto alpha=offset>=2*area?Alpha::Premultiplied:Alpha::Straight;
  keeper::fibres::sharpen<true>(strip.data()+offset,ViewCount,ViewCount,height,1.30f,alpha);
 }
 // Symmetric 49-tap Kaiser sinc (cutoff .121 cycles/texel, beta 6.4).
 // 1.93 * low-pass - .93 * Gaussian(sigma 3.2), each normalized to unit DC.
 // Preserve contrast below the cutoff without accentuating crawling fibres.
 constexpr float barkTap[]={
  0.35110127654f, 0.31076218421f, 0.20519325440f, 0.07358719664f, -0.03888429316f,
 -0.10040897049f, -0.10400891350f, -0.06636075683f, -0.01606300665f, 0.02139928048f,
 0.03407695027f, 0.02514914898f, 0.00685603345f, -0.00829568922f, -0.01382908339f,
 -0.01052352876f, -0.00344087483f, 0.00231935352f, 0.00438043342f, 0.00332375310f,
 0.00116235138f, -0.00040641952f, -0.00084283834f, -0.00054645225f, -0.00014975118f
 };
 // Projected tips travel farther per angle than the wood below them.
 // Match the bandwidth to the outer radius. Same window, cutoff .1055,
 // gain 2, Gaussian sigma 3.5. Filter coverage with the same weights.
 constexpr float mossTap[]={
  0.30796960390f, 0.28030498533f, 0.20570705668f, 0.10625570119f, 0.00967730607f,
 -0.06032814346f,-0.09153992588f,-0.08571261447f,-0.05563344259f,-0.01857274522f,
  0.01074313241f, 0.02474569369f, 0.02383192629f, 0.01386042443f, 0.00215876875f,
 -0.00589744055f,-0.00842966549f,-0.00660268888f,-0.00299214291f, 0.00010212363f,
  0.00159359460f, 0.00161428211f, 0.00092582275f, 0.00025781822f,-0.00005462865f
 };
 static_assert(std::size(barkTap)==std::size(mossTap));
 std::array<Color,ViewCount> row;
 auto byte=[](float v){return static_cast<unsigned char>(std::clamp(v+.5f,0.f,255.f));};
 for(std::size_t offset=0;offset<strip.size();offset+=ViewCount){
  std::copy_n(strip.data()+offset,ViewCount,row.begin());
  const bool raised=offset>=2*ViewCount*turn::CellH[3];
  const auto& tap=raised?mossTap:barkTap;
  for(int x=0;x<ViewCount;++x){
   const auto c=row[x];
   float r=tap[0]*c.r,g=tap[0]*c.g,b=tap[0]*c.b,alpha=tap[0]*c.a;
   for(int d=1;d<int(std::size(tap));++d){
    const auto a=row[(x+ViewCount-d)%ViewCount],z=row[(x+d)%ViewCount];
    r+=tap[d]*(a.r+z.r);g+=tap[d]*(a.g+z.g);b+=tap[d]*(a.b+z.b);
    if(raised)alpha+=tap[d]*(a.a+z.a);
   }
   const auto opacity=raised?byte(alpha):c.a;
   auto channel=[&](float v){return raised?std::min(opacity,byte(v)):byte(v);};
   strip[offset+x]={channel(r),channel(g),channel(b),opacity};
  }
 }
}
inline void uploadBark(std::vector<Color>& strip,const std::vector<Vector4>& fringe){
 composeBark(strip,fringe,true);
 if(paintKeeperCoat(strip))lightKeeperMoss(strip);
 keeper::fibres::appendCurtains<ViewCount,turn::CellH[3]>(strip);
 filterBark(strip);
 Image image{strip.data(),ViewCount,4*turn::CellH[3],1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
 barkStrip=LoadTextureFromImage(image);
 if(barkStrip.id){SetTextureWrap(barkStrip,TEXTURE_WRAP_REPEAT);SetTextureFilter(barkStrip,TEXTURE_FILTER_BILINEAR);}
}
inline bool loadPaintings(int s,Painting& painting,bool walk,const char* alternate=nullptr,startup_images::Batch* batch=nullptr){
 char path[96];
 const char* prefix=alternate?alternate:walk?"walk":"views";
 const int pad=walk?2*WalkMargin:0;
 const int w=turn::CellW[s]+pad,h=turn::CellH[s]+pad;
 std::snprintf(path,sizeof(path),"assets/media/mokradla-obrot/%s-%d.bin",prefix,s);
 const bool cropped=FileExists(path);
 if(cropped){
  if(!readViews(s,painting,path,walk?Facings*WalkFrames:ViewCount))return false;
 }else{
  if(walk||alternate)return false;
  // Earlier installations have 128 full-size, evenly spaced paintings.
  painting.pages.resize(Facings/PageCells);
  for(int b=0;b<Facings;b++)
   painting.views.push_back({std::uint16_t(b/PageCells),std::uint16_t(b%8*w),
      std::uint16_t(b%PageCells/8*h),std::uint16_t(w),std::uint16_t(h),0,0});
 }
 std::vector<Color> strip;
 if(s==3&&!walk&&int(painting.views.size())==ViewCount)strip.resize(ViewCount*turn::CellH[3]);
 const auto fringe=strip.empty()?std::vector<Vector4>{}:loadMantleFringe();
 for(int i=0;i<int(painting.pages.size());i++){
  std::snprintf(path,sizeof(path),"assets/media/mokradla-obrot/%s-%d-%d.png",cropped?prefix:"neutral",s,i);
  Image image=batch?batch->take(path):LoadImage(path);
  if(!image.data)return false;
  if(image.width<=0||image.height<=0||image.width>2048||image.height>2048||
     (!cropped&&(image.width!=w*8||image.height!=h*8))){UnloadImage(image);return false;}
  ImageFormat(&image,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  if(!strip.empty()){
   readBarkMeridians(painting,i,image,strip);
   registerKeeperOutline(painting,i,image);
   paintMantleFringe(painting,i,image,fringe);
  }
  auto& page=painting.pages[i];
  page.texture=LoadTextureFromImage(image);
  if(!page.texture.id){UnloadImage(image);return false;}
  SetTextureFilter(page.texture,TEXTURE_FILTER_BILINEAR);
  page.alpha.load(static_cast<const Color*>(image.data),image.width,image.height);
  UnloadImage(image);
 }
 painting.occupancy.clear();painting.occupancy.reserve(painting.views.size());
 for(const auto& rect:painting.views){
  if(rect.page>=painting.pages.size()||rect.w<2||rect.h<2||rect.left+rect.w>w||rect.top+rect.h>h)return false;
  const auto& texture=painting.pages[rect.page].texture;
  if(rect.x+rect.w>texture.width||rect.y+rect.h>texture.height)return false;
  painting.occupancy.push_back(paintedCells(painting.pages[rect.page],rect,w,h));
 }
 if(!strip.empty())uploadBark(strip,fringe);
 return true;
}
inline void loadToadPaint(const char* path,Texture2D& texture,std::vector<unsigned char>& alpha){
 Image image=LoadImage(path);
 if(!image.data)return;
 if(image.width==6*toad::PartW&&image.height==2*toad::PartH){
  ImageFormat(&image,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  texture=LoadTextureFromImage(image);
  if(texture.id){
   SetTextureFilter(texture,TEXTURE_FILTER_BILINEAR);
   const auto* color=static_cast<const Color*>(image.data);
   alpha.resize(image.width*image.height);
   std::transform(color,color+alpha.size(),alpha.begin(),[](Color c){return c.a;});
  }
 }
 UnloadImage(image);
}
inline bool loadToadFront(startup_images::Batch& batch){
 constexpr const char* path="assets/media/mokradla-obrot/toad-front.bin";
 if(!FileExists(path))return false;
 int size=0;
 auto* data=LoadFileData(path,&size);
 constexpr int bytesPerKey=2*sizeof(toad::FrontStep);
 int count=0;
 if(data&&size==4+toad::FrontSamples*bytesPerKey&&!std::memcmp(data,"TFL2",4))count=toad::FrontSamples;
 if(data&&size==4+clips::Frames*bytesPerKey&&!std::memcmp(data,"TFL1",4))count=clips::Frames;
 if(count)std::memcpy(toad::frontKeys.data(),data+4,count*bytesPerKey);
 if(data)UnloadFileData(data);
 if(!count)return false;
 for(int i=0;i<count;i++)for(const auto& leg:toad::frontKeys[i])
  if(!(leg.reach>=0&&leg.reach<=28&&leg.spread>=0&&leg.spread<=12&&leg.drop>=6&&leg.drop<=23&&
       leg.lead>=4&&leg.lead<=18&&leg.toeDrop>=3&&leg.toeDrop<=12))return false;
 constexpr const char* dorsal="assets/media/mokradla-obrot/toad-front-dorsal.png";
 if(FileExists(dorsal))loadToadPaint(dorsal,toad::frontInk,toad::frontAlpha);
 toad::frontDorsal=toad::frontInk.id!=0;
 if(!toad::frontDorsal)loadToadPaint("assets/media/mokradla-obrot/toad-front.png",toad::frontInk,toad::frontAlpha);
 if(toad::frontInk.id&&loadPaintings(0,toad::body,false,"toad-chest",&batch)){
  toad::frontKeyCount=count;
  return true;
 }
 if(toad::frontInk.id)UnloadTexture(toad::frontInk);
 toad::frontInk={};toad::frontAlpha.clear();
 toad::frontDorsal=false;
 for(const auto& page:toad::body.pages)if(page.texture.id)UnloadTexture(page.texture);
 toad::body={};
 return false;
}
inline void loadToadLegs(startup_images::Batch& batch){
 if(!FileExists("assets/media/mokradla-obrot/toad-hind.bin"))return;
 int size=0;
 auto* data=LoadFileData("assets/media/mokradla-obrot/toad-hind.bin",&size);
 const bool valid=data&&size==4+int(sizeof(toad::keys))&&!std::memcmp(data,"THL1",4);
 if(valid)std::memcpy(toad::keys.data(),data+4,sizeof(toad::keys));
 if(data)UnloadFileData(data);
 if(!valid)return;
 for(const auto& step:toad::keys)for(const auto& leg:step)
  if(!std::isfinite(leg.advance)||std::abs(leg.advance)>45.f||
     !(leg.lift>=0.f&&leg.lift<=28.f)||!std::isfinite(leg.pitch)||std::abs(leg.pitch)>1.65f)return;
 constexpr const char* dorsal="assets/media/mokradla-obrot/toad-hind-dorsal.png";
 if(FileExists(dorsal))loadToadPaint(dorsal,toad::limbInk,toad::alpha);
 toad::hindDorsal=toad::limbInk.id!=0;
 if(!toad::hindDorsal)loadToadPaint("assets/media/mokradla-obrot/toad-hind.png",toad::limbInk,toad::alpha);
 if(toad::limbInk.id&&!loadToadFront(batch)&&!loadPaintings(0,toad::body,false,"toad-body"))toad::unload();
}

inline bool loadSpecies(int s,startup_images::Batch& batch){
 char path[96];
 if(!loadPaintings(s,paintings[s],false,nullptr,&batch))return false;
 if(needsWalkCels(s)&&!loadPaintings(s,walkingPaintings[s],true,nullptr,&batch))return false;
 // RGBA bytes carry two signed 16-bit vertex coordinates. This PNG is CPU
 // geometry, so its pixels are decoded without filtering, color space conversion or upload.
 std::snprintf(path,sizeof(path),"assets/media/mokradla-obrot/motion-%d.png",s);
 Image motion=batch.take(path);
 if(!motion.data)return false;
 if(motion.width!=Facings*Side||motion.height!=Poses*Side||
    motion.format!=PIXELFORMAT_UNCOMPRESSED_R8G8B8A8){UnloadImage(motion);return false;}
 auto& rig=rigs[s];
 rig.offsets.resize(Facings*Poses*Vertices);
 const auto* bytes=static_cast<const unsigned char*>(motion.data);
 for(int b=0;b<Facings;b++)for(int k=0;k<Poses;k++)for(int y=0;y<Side;y++)
  std::memcpy(&rig.offsets[((b*Poses+k)*Side+y)*Side],
              bytes+((k*Side+y)*motion.width+b*Side)*4,Side*4);
 UnloadImage(motion);
 std::snprintf(path,sizeof(path),"assets/media/mokradla-obrot/support-%d.bin",s);
 int size=0;
 auto* file=LoadFileData(path,&size);
 if(!file)return false;
 const int yawBytes=Facings*Vertices*sizeof(Offset),markBytes=Facings*Poses*sizeof(Marks);
 bool valid=size==8+yawBytes+markBytes&&std::memcmp(file,"MRP2",4)==0&&
            file[4]==s&&file[5]==Side&&file[6]==Facings&&file[7]==Poses;
 if(valid){
  // The source rig also records a sparse angular derivative. The single-view renderer
  // only needs the sockets here.
  rig.marks.resize(Facings*Poses);
  std::memcpy(rig.marks.data(),file+8+yawBytes,markBytes);
 }
 UnloadFileData(file);
 if(!needsWalkCels(s))return valid;
 if(!valid)return false;
 std::snprintf(path,sizeof(path),"assets/media/mokradla-obrot/walk-support-%d.bin",s);
 file=LoadFileData(path,&size);
 if(!file)return false;
 std::uint16_t header[2]{};
 valid=size==8+Facings*WalkFrames*int(sizeof(Marks))&&!std::memcmp(file,"MWS1",4);
 if(valid){std::memcpy(header,file+4,4);valid=header[0]==s&&header[1]==Facings*WalkFrames;}
 if(valid){
  walkingMarks[s].resize(Facings*WalkFrames);
  std::memcpy(walkingMarks[s].data(),file+8,walkingMarks[s].size()*sizeof(Marks));
 }
 UnloadFileData(file);return valid;
}
inline PaintPage loadBellPaint(const char* path,startup_images::Batch& batch){
 if(!FileExists(path))return {};
 auto image=batch.take(path);
 if(!image.data)return {};
 PaintPage paint;
 if(bellLayout(image.width,image.height).columns){
  ImageFormat(&image,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  keeper::fibres::sharpenTiles(image,BellTileW,BellTileH,.90f);
  paint.texture=LoadTextureFromImage(image);
  if(paint.texture.id){
   const auto* color=static_cast<const Color*>(image.data);
   paint.alpha.load(color,image.width,image.height);
   SetTextureFilter(paint.texture,TEXTURE_FILTER_BILINEAR);
  }
 }else{
  TraceLog(LOG_WARNING,"MARSH: ignoring incompatible bell atlas %s (%d x %d)",path,image.width,image.height);
 }
 UnloadImage(image);
 return paint;
}
inline void compileActors();
inline void loadActors(){
 if(ready())return;
 unloadActors();
 leech::load();
 startup_images::Batch batch;
 for(int s=0;s<int(paintings.size());++s){
  char path[96];
  for(const char* prefix:{"views","walk"}){
   if(prefix[0]=='w'&&!needsWalkCels(s))continue;
   for(int page=0;;++page){
    std::snprintf(path,sizeof(path),"assets/media/mokradla-obrot/%s-%d-%d.png",prefix,s,page);
    if(!batch.queue(path))break;
   }
  }
  std::snprintf(path,sizeof(path),"assets/media/mokradla-obrot/motion-%d.png",s);
  batch.queue(path);
 }
 for(const char* atlas:{"keeper-bell-turn","keeper-shoulder-grass","keeper-arm-skin","toad-chest-0-0"}){
  char path[96];
  std::snprintf(path,sizeof(path),"assets/media/mokradla-obrot/%s.png",atlas);
  batch.queue(path);
 }
 batch.during(compileActors);
 if(!bodyInk.id)return;
 for(int s=0;s<int(paintings.size());s++)if(!loadSpecies(s,batch)){unloadActors();return;}
 for(const char* bellPath:{"assets/media/mokradla-obrot/keeper-bell-turn.png","assets/media/mokradla-obrot/keeper-bell.png"}){
  bellPaint=loadBellPaint(bellPath,batch);
  if(bellPaint.texture.id)break;
 }
 keeper::load(batch);
 keeper::loadFeet();
 keeper::loadBellMotion();
 loadToadLegs(batch);
}
inline void compileActors(){
 constexpr char paintedSurface[]=R"GLSL(#version 330
 in vec3 vertexPosition;
 in vec2 vertexTexCoord;
 in vec4 vertexColor;
 uniform mat4 mvp;
 out vec2 fragTexCoord;
 out vec4 fragColor;
 out vec2 posedPosition;
 void main(){
  fragTexCoord=vertexTexCoord;
  fragColor=vertexColor;
  posedPosition=vertexPosition.xy;
  gl_Position=mvp*vec4(vertexPosition,1.);
 }
 )GLSL";
 constexpr char pigment[]=R"GLSL(#version 330
 in vec2 fragTexCoord;
 in vec4 fragColor;
 in vec2 posedPosition;
 uniform sampler2D texture0, bellTexture;
 uniform ivec4 bellFrames;
 uniform vec4 viewLimits;
 uniform sampler2D barkStrip;
 uniform vec4 barkFrame;
 uniform vec4 coatProjection;
 uniform vec2 mossRelief;
 uniform vec4 bellPose;
 uniform vec3 bellView;
 uniform vec4 bellCloak;
 uniform vec4 bellCellOrigin;
 uniform vec3 bellCoverRows;
 uniform vec4 limbReveal;
 uniform vec4 limbPlane;
 uniform vec4 mantleSockets;
 uniform float lowerSleeve;
 uniform vec4 foliage;
 uniform vec4 foliageRoots;
 uniform vec2 foliageView;
 uniform vec4 foliageHinge;
 uniform vec2 foliageSprigs;
 uniform int mantlePass;
 uniform float sleeveVolume;
 uniform float gripBlend;
 uniform vec4 skinSocket;
 uniform float castSeat;
 uniform vec4 barkDivision;
 uniform float barkWrap;
 uniform sampler2D mossStencil;
 uniform float mossFacing;
 uniform vec2 leafTips;
 uniform vec2 leafAxis;
 uniform vec4 armLeaves;
 uniform float grassSide;
 uniform vec2 grassCovers;
 uniform sampler2D grassPaint;
 uniform vec4 grassSource;
 uniform float grassToPaint;
 uniform vec4 grassContact;
 uniform vec4 grassArc;
 uniform vec4 walkYoke;
 uniform vec3 walkMantle;
 uniform vec3 sleeveFrame;
 uniform vec4 sleeveTufts;
 uniform float sleeveSeat[33];
 uniform float sleeveOpening[33];
 uniform float grassRidgeLift[17];
 uniform sampler2D grassHem;
 uniform int mode;
 out vec4 finalColor;
 vec4 bellTile(vec2 p,float tile,vec2 grid){
  // A reciprocal rounded down by the driver can put column zero in
  // the previous row. Classify the tile centre, then reuse that row.
  float row=floor((tile+.5)/grid.x);
  return texture(bellTexture,(p+vec2(tile-row*grid.x,row))/grid);
 }
 vec4 directionalBell(vec2 uv,vec2 grid,float facings,float openings){
  float heading=fract(bellView.x)*facings,lift=bellView.z*(openings-1.);
  float yaw0=floor(heading),yaw1=mod(yaw0+1.,facings);
  float low=floor(lift),high=min(low+1.,openings-1.);
  vec4 a=mix(bellTile(uv,yaw0*openings+low,grid),bellTile(uv,yaw0*openings+high,grid),fract(lift));
  vec4 b=mix(bellTile(uv,yaw1*openings+low,grid),bellTile(uv,yaw1*openings+high,grid),fract(lift));
  return mix(a,b,fract(heading));
 }
 vec4 bronzeView(vec2 uv){
  if(any(notEqual(textureSize(bellTexture,0),bellFrames.xy*ivec2(72,84))))return vec4(0.);
  return directionalBell(uv,vec2(bellFrames.xy),float(bellFrames.z),float(bellFrames.w));
 }
 float mantleAt(vec2 pixel,vec2 socket,float sleeveSide){
  vec2 local=pixel-socket;
  float across=abs(local.x);
  float hem=22.25-.014*local.x*local.x;
  if(mossFacing>=0. && across<25.){
   float cell=(sleeveSide>0.?8.:7.)*64.+mossFacing;
   vec2 tile=vec2(mod(cell,32.)*52.,floor(cell/32.)*104.);
   hem=40.*texture(mossStencil,(tile+vec2(26.+local.x,63.5))/vec2(1664.,1872.)).r;
  }
  return (1.-smoothstep(19.5,24.5,across))*(1.-smoothstep(hem-.6,hem+.7,local.y));
 }
 float leafCut(vec2 local,float sleeveSide){
  return mantleAt(local,vec2(0.),sleeveSide)*smoothstep(6.,11.,local.y);
 }
 vec4 layerOver(vec4 back,vec4 top){
  float exposed=back.a*(1.-top.a),alpha=top.a+exposed;
  return vec4((top.rgb*top.a+back.rgb*exposed)/max(.0001,alpha),alpha);
 }
 vec2 leafLocal(vec2 at,float pressure,float outward,float twig){
  vec2 pivot=vec2(-outward*foliageHinge.x-twig*foliageSprigs.x,foliageHinge.y);
  float a=-pressure*(outward*foliageHinge.z+twig*foliageSprigs.y),c=cos(a),s=sin(a);
  return pivot+mat2(c,-s,s,c)*(at-pivot);
 }
 vec2 onCoat(vec2 delta){return mat2(leafAxis.x,-leafAxis.y,leafAxis.y,leafAxis.x)*delta;}
 vec2 bladeCut(vec2 local,float side,float twig){
  if(abs(local.x)>25.||local.y< -4.||local.y>31.)return vec2(0.);
  float cell=(side>0.?8.:7.)*64.+max(mossFacing,0.);
  vec2 tile=vec2(mod(cell,32.)*52.,floor(cell/32.)*104.);
  vec4 mask=texture(mossStencil,(tile+vec2(26.,70.)+local)/vec2(1664.,1872.));
  if(mossFacing>=0.&&mask.a>.5){
   // The two cuts only overlap along the slanted seam. Low residuals in
   // the other channel must not drag a ghost fibre across the moving leaf.
   float across=twig*(local.x+.16*(local.y-16.));
   float cut=twig<0.?mask.r:mask.g;
   return vec2(cut*smoothstep(-5.,-4.,across),mask.b);
  }
  float split=smoothstep(-.7,.7,local.x);
  return vec2(leafCut(local,side)*(twig<0.?1.-split:split),1.);
 }
 // One opaque band across the full width of the shoulders. Advance its
 // edge a few paint pixels as the nearer arm turns out of profile.
 float fixedMantle(vec2 pixel){
  if(walkYoke.w<=0.||barkFrame.w<=0.)return 0.;
  float edge=mix(75.85,79.15,walkMantle.z);
  return (1.-smoothstep(edge-.85,edge+.85,pixel.y-barkFrame.y))*walkYoke.w;
 }
 // The loose ends ride on the upper link. Their contact edge turns about
 // the same socket as the bark, never about the centre of the chest.
 float sleeveFringe(vec2 local){
  float pos=clamp(dot(local,vec2(sleeveFrame.y,-sleeveFrame.x))+16.,0.,32.);
  int i=min(31,int(pos));
  float x=clamp((pos-16.)*sleeveTufts.w/8.,-1.,1.);
  float rise=mix(sleeveTufts.y,x<0.?sleeveTufts.x:sleeveTufts.z,abs(x));
  float tip=mix(sleeveSeat[i],sleeveSeat[i+1],pos-float(i))-mix(sleeveFrame.z,rise,.8);
  return 1.-walkYoke.w*smoothstep(tip-.65,tip+.65,dot(local,sleeveFrame.xy));
 }
 // The light stays on the rounded form as the painted roots turn past it.
 // Match coatUV at the tips, and keep the ribcage at a constant scale.
 // Project each painted loop at its own distance from the bark. The
 // foreground tips pass in front of the smaller clumps as the keeper turns.
 vec2 loopUV(float x,float y,float layer,float relief,vec2 size){
  float dx=x/(coatProjection.x+relief);
  float t=clamp(dx,-coatProjection.z,coatProjection.z);
  float depth=sqrt(1.-t*t);
  float extra=(dx-t)/depth;
  float u=barkFrame.z+(asin(t)+extra)*coatProjection.w;
  float row=y+(coatProjection.y+relief*.34)*(1.-depth+t*extra);
  return vec2(u+.5/size.x,row/size.y+layer*.25);
 }
 vec3 coatGrain(vec2 pixel,vec3 base,bool bare){
  if(barkFrame.w<=0.)return base;
  vec2 local=pixel-barkFrame.xy;
  float y=local.y;
  float coverage=smoothstep(31.,32.,y)*(1.-smoothstep(129.,130.,y));
  if(coverage<=0.)return base;
  vec2 scale=vec2(textureSize(barkStrip,0));
  float x=local.x*barkFrame.w;
  vec2 uv=loopUV(x,y,0.,0.,scale);
  float rim=(uv.y*scale.y-y)/coatProjection.y;
  float light=1.-min(rim,1.)*(x<0.?.21:.35);
  vec3 wood=texture(barkStrip,uv+vec2(0.,bare?.25:0.)).rgb;
  if(!bare){
   vec4 lower=texture(barkStrip,loopUV(x,y,2.,mossRelief.x,scale));
   vec4 top=texture(barkStrip,loopUV(x,y,3.,mossRelief.y,scale));
   wood=lower.rgb+(1.-lower.a)*wood;
   wood=top.rgb+(1.-top.a)*wood;
  }
  return mix(base,wood*light,coverage);
 }
 vec4 leafSprig(vec2 socket,vec2 at,float pressure,float outward,float twig,float sleeveSide,vec2 size){
  vec2 local=leafLocal(at,pressure,outward,twig);
  float cut=bladeCut(local,sleeveSide,twig).x;
  if(cut<=0.)return vec4(0.);
  vec2 source=socket+local/vec2(barkFrame.w>0.?barkFrame.w:1.,1.);
  vec4 leaf=texture(texture0,clamp(source/size,viewLimits.xy,viewLimits.zw));
  // Only the forward, moving leaves contribute pigment. The lower
  // pass needs the very same silhouette to open the moving seam.
  if(mantlePass>0&&mantlePass!=2&&leaf.a>0.)leaf.rgb=coatGrain(source,leaf.rgb,false);
  return vec4(leaf.rgb,leaf.a*cut);
 }
 vec4 leafPlate(vec2 socket,vec2 root,float lift,float lag,float sleeveSide,vec2 size){
  vec2 local=onCoat((posedPosition-root)*foliageView.x);
  if(abs(local.x)>41.||local.y< -12.||local.y>41.)return vec4(0.);
  float outward=clamp(sleeveSide*foliageView.y-foliage.z*foliageHinge.w,-1.,1.);
  vec4 left=leafSprig(socket,local,lift,outward,-1.,sleeveSide,size);
  vec4 right=leafSprig(socket,local,lag,outward,1.,sleeveSide,size);
  return outward>0.?layerOver(left,right):layerOver(right,left);
 }
 float strikeFront(float t,float row){
  if(t<=0.||t>=1.)return clamp(t,0.,1.);
  float seam=mix(110.,-6.,t);
  return smoothstep(seam-4.,seam+4.,row);
 }
 float sleeveLight(vec2 pixel){
  float row=mod(pixel.y,104.);
  float side=mod(floor(pixel.x/52.),2.)*2.-1.;
  bool lower=mod(pixel.y,208.)>=104.;
  float center=26.+side*(lower?mix(5.5,2.5,smoothstep(60.,76.,row)):
                               mix(-2.5,4.5,smoothstep(25.,50.,row)));
  float radius=lower?mix(11.,5.5,smoothstep(63.,85.,row)):13.;
  float across=clamp((mod(pixel.x,52.)-center)/radius,-1.,1.);
  return .76+.31*sqrt(1.-across*across)-.08*across;
 }
 // Where a shoulder rolls out from under the fixed coat, the loose ends
 // rest on the arm itself. Sample the painted clumps in upper-link space,
 // so their support, visibility and depth always follow the same sleeve.
 vec4 shoulderLock(float x,float y,float column){
  vec2 uv=vec2(column+clamp(x,-9.5,9.5),clamp(y+6.,.5,31.5));
  return texture(grassPaint,uv/vec2(40.,32.));
 }
 vec4 drapeShoulder(vec4 bark,vec2 pixel){
  vec2 p=mod(pixel,vec2(52.,104.))-vec2(26.,16.);
  p.x*=sleeveTufts.w;
  vec4 inner=shoulderLock(-p.x-8.-.12*sleeveTufts.x,p.y+sleeveTufts.x,10.);
  vec4 outer=shoulderLock( p.x-8.-.12*sleeveTufts.z,p.y+sleeveTufts.z,10.);
  vec4 core=shoulderLock(-p.x,p.y-1.+sleeveTufts.y,30.);
  // The cut-outs have premultiplied edges. Keep them rigid as they slide
  // under the collar, with a small moving contact shadow on the wood.
  vec4 leaf=core+(1.-core.a)*(inner+(1.-inner.a)*outer);
  float top=max(0.,8.-p.y);
  leaf*=smoothstep(-1.,1.,16.5-.01*top*top-abs(p.x))*smoothstep(-6.,2.,p.y);
  leaf.rgb*=vec3(1.19,1.21,1.10)*(1.-.19*smoothstep(6.,17.,abs(p.x)));
  bark.rgb*=.72+.28*smoothstep(16.,26.,p.y+sleeveTufts.y);
  float under=(1.-leaf.a)*bark.a;
  return vec4((leaf.rgb+under*bark.rgb)/max(.0001,leaf.a+under),leaf.a+under);
 }
 vec4 handInk(vec2 pixel,vec2 size,float stage,bool leftHand){
  // The upper sleeve stays in the open-hand drawing. Only the wrist band changes.
  float shift=leftHand&&stage>0.?208.*(stage-6.)-60.:leftHand?0.:208.*stage;
  return texture(texture0,(pixel+vec2(0.,shift))/size);
 }
 void main(){
  // Each side of the cropped rectangle has a transparent gutter. Keep the
  // complete animation mesh while sampling only this one facing on the page.
  vec4 color=texture(texture0,grassSource.z>0.?fragTexCoord:clamp(fragTexCoord,viewLimits.xy,viewLimits.zw));
  vec2 size=vec2(textureSize(texture0,0));
  vec2 pixel=fragTexCoord*size;
  // Grip poses reuse rows inside other atlas cells. Clamp to the last texel
  // centre before applying their offset so filtering cannot borrow the next row.
  if(skinSocket.z>0.)pixel=clamp(pixel,viewLimits.xy*size,viewLimits.zw*size);
  if(mantlePass>0){
   // Beyond the sockets and yoke, only the bell and a moving
   // leaf can add coverage. Bounds include a small filtering margin
   // around mantleAt, fixedMantle, the 36x42 bell and leafPlate.
   vec2 a=pixel-mantleSockets.xy,b=pixel-mantleSockets.zw;
   bool fixedA=abs(a.x)<25.&&a.y<=41., fixedB=abs(b.x)<25.&&b.y<=41.;
   if(!fixedA&&!fixedB&&pixel.y-barkFrame.y>81.){
    vec2 bell=(posedPosition-bellPose.xy)*bellView.y;
    bool bronze=bellPose.w!=0. && dot(bell,bell)<42.*42.;
    vec2 u=onCoat((posedPosition-foliageRoots.xy)*foliageView.x);
    vec2 v=onCoat((posedPosition-foliageRoots.zw)*foliageView.x);
    bool loose=foliage.w>0. && ((abs(u.x)<=42.&&u.y>=-13.&&u.y<=42.)||
                                (abs(v.x)<=42.&&v.y>=-13.&&v.y<=42.));
    if(!bronze&&!loose)discard;
   }
  }
  if(mantlePass==2){
   // The top seam is confined to the ridge mask computed at the end.
   vec2 local=pixel-(grassSide>0.?mantleSockets.xy:mantleSockets.zw);
   if(abs(local.x)>=31.||local.y<=-43.||local.y>=2.)discard;
  }
  if(mantlePass<=0&&barkFrame.w>0.&&grassSource.z<=0.)color.rgb=coatGrain(pixel,color.rgb,false);
  if(grassSource.z>0.){
   // Test the signed silhouette before sampling the garment at every
   // transparent corner. The bell masks this layer but never adds coverage.
   if(grassArc.w>0.){
    float other=texture(texture0,fragTexCoord+grassArc.xy).r;
    float edge=mix(color.r,other,grassArc.z);
    color.a=clamp((edge*255.-127.5)/16.+.5,0.,1.);
   }
   if(color.a==0.)discard;
   // Read the pigment from the very torso painting that the frond peeled off.
   vec2 rest=mod(pixel,64.);
   vec2 source=grassSource.xy+(rest-vec2(32.,24.))*vec2(grassToPaint,1.);
   vec2 local=onCoat((posedPosition-grassContact.xy)*grassContact.z);
   float chestCover=0.;
   if(grassArc.w>0. && grassContact.z>0.){
    // Keep the roots on the garment. Drawing a second copy from the
    // sleeve's plane over the curved chest shifts the fibres by a texel.
    vec2 garment=grassSource.xy+local*vec2(grassToPaint,1.);
    float held=fixedMantle(garment);
    float across=abs(garment.x-barkFrame.x)*barkFrame.w;
     // Keep the original contour, but only the tips resting on the arm
     // can carry paint. The other fibres sample the exact garment texel.
     float lateral=abs(dot(local,vec2(sleeveFrame.y,-sleeveFrame.x)));
     float freeEdge=max(smoothstep(34.,37.,across),1.-smoothstep(.43,.98,walkMantle.z));
     float loose=smoothstep(8.,21.,local.y)*(1.-held)*freeEdge*(1.-smoothstep(11.,17.,lateral));
     source=mix(garment,source,loose);
    float reach=mix(-.75,30.5,held*(1.-walkMantle.x));
    chestCover=smoothstep(-.75,.75,reach-across);
   }
   vec4 pigment=texture(grassPaint,clamp(source*grassSource.zw,viewLimits.xy,viewLimits.zw));
   pigment.rgb=coatGrain(source,pigment.rgb,false);
   if(grassArc.w>0.){
    color=vec4(pigment.rgb,(1.-chestCover)*color.a);
   }else color.rgb=mix(color.rgb,pigment.rgb,smoothstep(.15,.80,pigment.a));
   int tile=int(floor(pixel.y/64.))*32+int(floor(pixel.x/64.));
   if(grassContact.z>0. && color.a>0.){
    // Compare the moved texel with the painted hem at its destination on the coat.
    // R/G follow the two sides of each row. B follows the fixed ridge above it.
    vec2 at=local+vec2(32.,24.);
    float column=(float(tile%128)+.5)/128.;
    vec2 scan=clamp(at,vec2(.5),vec2(63.5))/64.;
    vec2 edges=texture(grassHem,vec2(column,scan.y)).rg*63.75;
    float crown=texture(grassHem,vec2(column,scan.x)).b*63.75;
    if(grassArc.w>0.){
     float nextColumn=column+grassArc.w-1.;
     edges=mix(edges,texture(grassHem,vec2(nextColumn,scan.y)).rg*63.75,grassArc.z);
     crown=mix(crown,texture(grassHem,vec2(nextColumn,scan.x)).b*63.75,grassArc.z);
    }
    float side=grassContact.w;
    float medial=side>0.?edges.x-at.x:at.x-edges.y;
    float chest=smoothstep(-.65,.65,medial)*smoothstep(.06,.48,abs(side));
    // The raised sleeve carries the short crest in front of its old
    // ridge. The chest and the bell still mask the inner part of the hem.
    float ridgeColumn=clamp((local.x+32.)/4.,0.,16.);
    int lo=min(int(ridgeColumn),15);
    float lift=.90*mix(grassRidgeLift[lo],grassRidgeLift[lo+1],ridgeColumn-float(lo));
    float aboveRidge=crown-at.y-lift;
    float ridge=smoothstep(-.65,.65,aboveRidge);
    vec2 uv=(grassSource.xy+local*vec2(grassToPaint,1.))*grassSource.zw;
    float cloth=texture(grassPaint,clamp(uv,viewLimits.xy,viewLimits.zw)).a;
    float ridgeDepth=max(aboveRidge,medial*smoothstep(.06,.48,abs(side)));
    if(ridgeDepth>1.){
     // The cutout follows the laid-on shoulder, while the coat is projected
     // on its own mesh. Sample the inner seam conservatively between them.
     vec2 pixel=grassSource.zw*1.35;
     cloth=max(cloth,texture(grassPaint,clamp(uv+vec2(pixel.x,pixel.y),viewLimits.xy,viewLimits.zw)).a);
     cloth=max(cloth,texture(grassPaint,clamp(uv+vec2(-pixel.x,pixel.y),viewLimits.xy,viewLimits.zw)).a);
     cloth=max(cloth,texture(grassPaint,clamp(uv-vec2(pixel.x,pixel.y),viewLimits.xy,viewLimits.zw)).a);
     cloth=max(cloth,texture(grassPaint,clamp(uv+vec2(pixel.x,-pixel.y),viewLimits.xy,viewLimits.zw)).a);
    }
    // Keep the paint at the stitches. Only displaced fibres can cross the
    // ridge of the fixed coat, where their tips must tuck behind it.
    float offset=length(local-(rest-vec2(32.,24.)));
    float moved=grassArc.w>0.?smoothstep(0.,.85,offset):smoothstep(.005,.045,offset);
    // Inside the hem the stationary chest is always in front. Keep the
    // pigment-based feather at its edge, where the leaf can meet the sleeve.
    float innerCoat=smoothstep(1.25,2.60,max(aboveRidge,medial*smoothstep(.04,.36,abs(side))))*
                    smoothstep(-1.,.5,at.y)*(1.-smoothstep(63.5,65.,at.y));
    color.a*=1.-moved*max(innerCoat,max(chest,ridge)*smoothstep(.26,.85,cloth));
    if(grassArc.w>0.)color.a*=sleeveFringe(local);
   }
  }
  if(mode==0 && skinSocket.z>0. && color.a>.95){
   // Enhance the bark inside the sleeve, leaving its silhouette and the
   // independently posed grip untouched. Stay within the same atlas cell.
   vec2 sheet=clamp(pixel/size,viewLimits.xy+1./size,viewLimits.zw-1./size);
   vec3 around=textureOffset(texture0,sheet,ivec2(-1,0)).rgb+textureOffset(texture0,sheet,ivec2(1,0)).rgb
              +textureOffset(texture0,sheet,ivec2(0,-1)).rgb+textureOffset(texture0,sheet,ivec2(0,1)).rgb;
   color.rgb=clamp(color.rgb+clamp(.40*(color.rgb-.25*around),-.055,.055),0.,1.);
  }
  if(skinSocket.z>0. && sleeveTufts.w!=0. && mod(pixel.y,104.)<42.)
   color=drapeShoulder(color,pixel);
  if(gripBlend!=0. && mod(pixel.y,104.)>72.){
   float grip=abs(gripBlend),stage=floor(grip);
   vec4 held=handInk(pixel,size,stage,gripBlend<0.);
   vec4 next=handInk(pixel,size,min(stage+1.,5.),gripBlend<0.);
   vec4 ink=mix(vec4(held.rgb*held.a,held.a),vec4(next.rgb*next.a,next.a),grip-stage);
   color=vec4(ink.rgb/max(.0001,ink.a),ink.a);
  }
  if(mode==0 && skinSocket.z>0. && mod(pixel.y,104.)<37.){
   // The sewn root belongs to the coat. Only bark near the socket goes under
   // it: a raised forearm can freely cross this same screen position.
   vec2 v=(posedPosition-skinSocket.xy)*skinSocket.z;
   float cs=cos(skinSocket.w),sn=sin(skinSocket.w);
   vec2 local=mat2(cs,-sn,sn,cs)*(v+vec2(0.,6.));
   float stitch=(1.-smoothstep(3.,7.,abs(local.x)))*smoothstep(-6.,-2.,local.y)*
                (1.-smoothstep(5.,11.,local.y));
   color.a*=1.-stitch;
  }
  if(mode==0 && armLeaves.w!=0. && mod(pixel.y,104.)<51.){
   vec2 local=onCoat((posedPosition-skinSocket.xy)*skinSocket.z);
   if(abs(local.x)<41. && abs(local.y)<41.){
    float side=sign(armLeaves.w);
    vec2 l=bladeCut(leafLocal(local,armLeaves.x,armLeaves.z,-1.),side,-1.);
    vec2 r=bladeCut(leafLocal(local,armLeaves.y,armLeaves.z,1.),side,1.);
    float cover=1.-(1.-l.x*l.y)*(1.-r.x*r.y);
    color.a*=1.-cover*abs(armLeaves.w)*(1.-smoothstep(41.,51.,mod(pixel.y,104.)));
   }
  }
  if(lowerSleeve>0.){
   float top=strikeFront(lowerSleeve,mod(pixel.y,104.));
   color.a*=(1.-top)/max(.0001,1.-color.a*fragColor.a*top);
  }
  if(limbReveal.x!=0.){
   float texelY=pixel.y;
   if(limbReveal.y<=-1.){
    // Give the attachment a shallow contact shadow without erasing the sleeve.
    if(skinSocket.z>0.?mod(texelY,104.)<52.:mod(texelY,208.)<104.){
     float seam=smoothstep(limbReveal.z,limbReveal.w,length(posedPosition-limbPlane.xy));
     color.rgb*=mix(.90,1.,seam);
    }
    color.a*=strikeFront(limbReveal.x,mod(texelY,104.));
   }else{
    float row=limbReveal.y>0.?mod(texelY,limbReveal.y):dot(posedPosition,limbPlane.xy)+limbPlane.z;
    float actionFront=smoothstep(limbReveal.z,limbReveal.w,row);
    // Both links of the walking sleeve use the same camera depth. The
    // action clips can still move a separate portion in front of the coat.
    float front=actionFront;
    if(limbReveal.y<0.){
     // Uncover the near arm from its outside edge. At most one texel
     // straddles the coat, rather than fading the entire sleeve through it.
     float depth=abs(limbPlane.w);
     float across=dot(posedPosition-skinSocket.xy,vec2(limbPlane.y,-limbPlane.x))*sign(limbPlane.w);
     float lip=mix(38.,-38.,depth);
     float exposed=depth<=0.?0.:depth>=1.?1.:smoothstep(lip-.5,lip+.5,across);
     front=mix(actionFront,exposed,-2.*limbReveal.y);
    }
    // At the raised shoulder the bark remains sewn under its collar.
    // Both passes share the same feather, leaving the free arm visible.
    if(skinSocket.z>0.)front*=mix(1.,smoothstep(33.,60.,mod(pixel.y,104.)),castSeat);
    if(limbReveal.x>0.)color.a*=limbReveal.x*front;
    else{
     // Match source-over opacity when both passes meet on a transparent edge.
     color.a*= (1.-front)/max(.0001,1.-color.a*fragColor.a*front);
    }
   }
  }
  if(skinSocket.z>0. && barkDivision.y>0.){
   float row=mod(pixel.y,104.),edge=abs(barkDivision.x);
   float front=smoothstep(edge-barkDivision.y,edge+barkDivision.y,row);
   if(barkDivision.x>0.)color.a*=front;
   else color.a*=(1.-front)/max(.0001,1.-fragColor.a*color.a*front);
  }
  if(skinSocket.z>0. && barkDivision.w>0.){
   // Only the part in contact slides underneath the lifted shoulder pad.
   // Its two passes reconstitute the original edge on transparent texels.
   float row=mod(pixel.y,104.),edge=abs(barkDivision.z);
   float front=smoothstep(edge-barkDivision.w,edge+barkDivision.w,row);
   float distance=length(posedPosition-skinSocket.xy)*skinSocket.z;
   front*=1.-barkWrap*(1.-smoothstep(24.,30.,distance));
   if(barkDivision.z>0.)color.a*=front;
   else color.a*=(1.-front)/max(.0001,1.-fragColor.a*color.a*front);
  }
  // Both sleeves emerge from one curved yoke. The sewn roots are under
  // its edge. The hem opens out below the seam to let the elbows swing.
  if(walkYoke.w>0. && (skinSocket.z>0. || grassSource.z>0.)){
   vec3 ref=skinSocket.z>0.?skinSocket.xyz:grassContact.xyz;
   // Only cloth originally inside the collar can be lifted by the arm.
   // Cut in the atlas before movement so the tips can go beyond the seam.
   vec2 local=grassSource.z>0. && grassArc.w<0. ? mod(pixel,64.)-vec2(32.,24.)
                                                : onCoat((posedPosition-ref.xy)*ref.z);
   vec2 at=walkYoke.xy+local;
   // The fringe ends against the coat. The wood underneath needs a
   // separate, rounded opening all the way from the shoulder to the elbow.
   float span,weight=walkYoke.w;
   if(skinSocket.z>0.){
    weight*=1.-smoothstep(18.,30.,length(local));
    float row=clamp(at.y,0.,32.);
    int i=min(31,int(row));
    span=mix(sleeveOpening[i],sleeveOpening[i+1],row-float(i));
   }else{
    float flare=1.-walkMantle.y*(1.-smoothstep(15.75,20.75,at.y));
    float curve=.023+.011*smoothstep(16.,20.,at.y);
    span=walkYoke.z+at.y*at.y*(at.y<0.?0.:curve*flare);
   }
   if(at.y<0.)span-=.044*at.y*at.y;
   color.a*=mix(1.,smoothstep(-.75,.75,span-abs(at.x)),weight);
   if(mode==0 && skinSocket.z>0.){
    // Contact shadows move in sleeve space, with no change to opacity.
    float light=smoothstep(35.,45.,mod(pixel.y,104.));
    color.rgb*=1.-.15*walkYoke.w*(1.-light);
   }
  }
  if(mode==2){if(color.a<.62)discard;finalColor=vec4(fragColor.a);return;}
  if(mode==0&&sleeveVolume>0.)
   color.rgb*=sleeveLight(pixel);
  vec4 metal=vec4(0.);
  float metalFront=0.;
  if(bellPose.w!=0.){
   vec2 delta=(posedPosition-bellPose.xy)*bellView.y;
   float c=cos(bellPose.z),s=sin(bellPose.z);
   // Use the posed plane so the animated cloth cannot stretch the metal.
   vec2 p=mat2(c,-s,s,c)*delta+vec2(18.,6.);
   const vec2 cellSize=vec2(36.,42.);
   if(all(greaterThanEqual(p,vec2(0.)))&&all(lessThan(p,cellSize))){
    // The leading mantle follows the painted collar in torso texture space.
    vec2 coat=bellPose.w<0.?bellCellOrigin.xy+onCoat(delta)*vec2(grassToPaint,1.):pixel-bellCellOrigin.xy;
    vec2 t=clamp((coat.y-bellCoverRows.xy)/(bellCoverRows.yz-bellCoverRows.xy),0.,1.);
    float barkEdge=mix(bellCloak.x,bellCloak.y,t.x)+(bellCloak.z-bellCloak.y)*t.y;
    metalFront=smoothstep(-.5,.5,coat.x*bellCloak.w-barkEdge);
    metal=bronzeView(p/cellSize);
    // The shoulder blades lie against the coat, behind the hanging bronze.
    // Mask only their pigment. A foreground arm can still pass over the bell.
    if(bellPose.w<0.){
     vec2 torsoUV=(bellCellOrigin.zw+onCoat(delta)*vec2(grassToPaint,1.))*grassSource.zw;
     float cloth=texture(grassPaint,clamp(torsoUV,viewLimits.xy,viewLimits.zw)).a;
     // The finished coat already includes the antialiased bronze edge.
     // Avoid laying another copy of the seated moss across that edge.
     float opacity=metal.a*(1.-cloth*(1.-metalFront));
     color.a*=1.-mix(opacity,smoothstep(0.,.04,opacity),walkYoke.w);
     metal=vec4(0.);
    }
   }
  }
  float stationary=1.;
  if(mantlePass!=0){
   // The lappets are cut from the same painted torso UVs. Composite them
   // in front of the sleeves and preserve the body's original edge alpha.
   vec2 supported=max(grassCovers,vec2(max(0.,grassSide),-min(0.,grassSide)));
   float left=mantleAt(pixel,mantleSockets.xy,1.),right=mantleAt(pixel,mantleSockets.zw,-1.);
   float cover=max(left,right),frontAlpha=color.a*cover;
   vec4 movingInk=vec4(0.);
   if(foliage.w>0.){
    // The two socket masks above already contain the sampled seam.
    float leftCut=left*smoothstep(6.,11.,pixel.y-mantleSockets.y);
    float rightCut=right*smoothstep(6.,11.,pixel.y-mantleSockets.w);
    bool rightNear=foliage.z>0.;
    float side=smoothstep(.16,.62,abs(foliage.z))*foliage.w;
    float leftFixed=left-leftCut*foliage.w,rightFixed=right-rightCut*foliage.w;
    float fixedCover=mix(max(leftFixed,rightFixed),rightNear?rightFixed:leftFixed,side);
    vec4 a=supported.x>=1.?vec4(0.):leafPlate(mantleSockets.xy,foliageRoots.xy,foliage.x,leafTips.x,1.,size);
    vec4 b=supported.y>=1.?vec4(0.):leafPlate(mantleSockets.zw,foliageRoots.zw,foliage.y,leafTips.y,-1.,size);
    a.a*=1.-supported.x;
    b.a*=1.-supported.y;
    vec4 nearLeaf=rightNear?b:a,farLeaf=rightNear?a:b;
    float front=nearLeaf.a*foliage.w,back=farLeaf.a*foliage.w*(1.-side)*(1.-front);
    float floating=front+back;
    float moving=min(floating,1.-fixedCover);
    stationary=1.-smoothstep(0.,.12,moving);
    cover=fixedCover+moving;
    // A shifted frond carries its own silhouette past the edge of the chest.
    // Multiplying it by the old torso alpha would cut holes in it over the shoulder.
    frontAlpha=color.a*fixedCover+moving;
    if(mantlePass>0&&mantlePass!=2&&moving>0.){
     vec3 pigment=(nearLeaf.rgb*front+farLeaf.rgb*back)/floating;
     movingInk=vec4(pigment,moving/frontAlpha);
    }else if(mantlePass<0){
     // Reveal a stationary piece of bark under the cutout's resting edge.
     float rest=mix(max(leftCut,rightCut),rightNear?rightCut:leftCut,side)*foliage.w;
     // The action cut-out exposes bare bark. The walking sleeve leaves
     // the original trunk intact, including between the tips of the moss.
     float open=max(0.,rest-moving)*(1.-walkYoke.w);
     if(open>0.){
      vec2 barkAt=(pixel+vec2(0.,14.))/size;
      vec4 bark=texture(texture0,clamp(barkAt,viewLimits.xy,viewLimits.zw));
      color.rgb=mix(color.rgb,coatGrain(pixel,bark.rgb,true),open*smoothstep(.82,.98,bark.a));
     }
    }
   }
   // The walking fringe replaces the resting cut-out below the stitches.
   // Do not let the baked, direction-quantised edge hide the arm as well.
   frontAlpha*=1.-walkYoke.w*smoothstep(69.,73.,pixel.y-barkFrame.y);
   float held=fixedMantle(pixel);
   frontAlpha=mix(frontAlpha,color.a,held*smoothstep(54.,61.,pixel.y-barkFrame.y));
   if(mantlePass>0&&frontAlpha==0.&&metal.a==0.)discard;
   if(mantlePass>0){
    // Unlike the swinging sleeves, the outer mantle has no colour
    // stages before its masks. Sample its bark only for visible texels.
    color.a=frontAlpha;
    if(movingInk.a!=1.)color.rgb=coatGrain(pixel,color.rgb,false);
    if(movingInk.a>0.)color.rgb=mix(color.rgb,movingInk.rgb,movingInk.a);
   }
   else color.a=max(0.,color.a-frontAlpha)/max(.0001,1.-fragColor.a*frontAlpha);
   for(int layer=0;layer<2;layer++){
    bool left=layer==0;
    float support=(left?supported.x:supported.y)*(1.-walkYoke.w);
    if(support<=0.)continue;
    // The underpainting belongs behind the lifted grass. On the fixed
    // ridge (pass 2) it can cut coverage but must not stain the sewn edge.
    vec2 local=pixel-(left?mantleSockets.xy:mantleSockets.zw);
    if(barkFrame.w>0.)local.x*=barkFrame.w;
    local+=vec2(32.,24.);
    if(all(greaterThanEqual(local,vec2(0.)))&&all(lessThan(local,vec2(64.)))){
     float cell=(left?64.:0.)+mossFacing;
     vec2 tile=vec2(mod(cell,32.),floor(cell/32.))*64.;
     vec4 bark=texture(grassPaint,(tile+local)/vec2(textureSize(grassPaint,0)));
     if(mantlePass!=2&&bark.a>0.)color.rgb=mix(color.rgb,coatGrain(pixel,bark.rgb,true),(1.-held)*bark.a*support);
     stationary*=1.-smoothstep(0.,.12,bark.a*support);
    }
   }
  }
  if(metal.a>0.){
   // The bronze is its own layer. Put it behind the whole coat or in front
   // of the finished mantle so that the moving leaves cannot colour it.
   float exposed=metal.a*metalFront;
   if(mantlePass<=0){
    float behind=(metal.a-exposed)/max(.0001,1.-exposed*fragColor.a);
    color=layerOver(vec4(metal.rgb,behind),color);
   }
   if(mantlePass>=0)color=layerOver(color,vec4(metal.rgb,exposed));
   stationary*=1.-smoothstep(0.,.12,exposed);
  }
  if(mantlePass>=2){
   // Divide the original painted front layer between the two sides of the
   // biceps. Its antialiased outer edge must contribute exactly once.
   vec2 local=pixel-(grassSide>0.?mantleSockets.xy:mantleSockets.zw);
   float across=abs(local.x);
   float ridge=(1.-smoothstep(24.,31.,across))*smoothstep(-43.,-36.,local.y)
               *(1.-smoothstep(-6.,2.,local.y+.008*across*across));
   float top=color.a*stationary*ridge*smoothstep(.68,.94,foliageView.y);
   if(mantlePass==2)color.a=top;
   else color.a=(color.a-top)/max(.0001,1.-fragColor.a*top);
  }
  finalColor=vec4(mode==1?fragColor.rgb:color.rgb*fragColor.rgb,fragColor.a*color.a);
 }
 )GLSL";
 bodyInk=startup_shaders::memory("keeper",paintedSurface,pigment);
 if(!bodyInk.id||bodyInk.id==rlGetShaderIdDefault()){bodyInk={};unloadActors();return;}
 plainInk.load(paintedSurface);
 inkLimits=GetShaderLocation(bodyInk,"viewLimits");
 inkBark=GetShaderLocation(bodyInk,"barkStrip");inkBarkFrame=GetShaderLocation(bodyInk,"barkFrame");
 inkCoatProjection=GetShaderLocation(bodyInk,"coatProjection");
 SetShaderValue(bodyInk,inkCoatProjection,marsh_keeper_turn::Projection.data(),SHADER_UNIFORM_VEC4);
 SetShaderValue(bodyInk,GetShaderLocation(bodyInk,"mossRelief"),keeper::fibres::MossRelief.data(),SHADER_UNIFORM_VEC2);
 inkMode=GetShaderLocation(bodyInk,"mode");
 inkBell=GetShaderLocation(bodyInk,"bellTexture");
 inkBellLayout=GetShaderLocation(bodyInk,"bellFrames");
 inkBellPose=GetShaderLocation(bodyInk,"bellPose");
 inkBellView=GetShaderLocation(bodyInk,"bellView");
 inkBellCloak=GetShaderLocation(bodyInk,"bellCloak");
 inkBellCellOrigin=GetShaderLocation(bodyInk,"bellCellOrigin");
 SetShaderValue(bodyInk,GetShaderLocation(bodyInk,"bellCoverRows"),bell_fit::Rows.data(),SHADER_UNIFORM_VEC3);
 inkLimbReveal=GetShaderLocation(bodyInk,"limbReveal");
 inkLimbPlane=GetShaderLocation(bodyInk,"limbPlane");
 inkMantleSockets=GetShaderLocation(bodyInk,"mantleSockets");
 inkMantlePass=GetShaderLocation(bodyInk,"mantlePass");
 inkClothMotion=GetShaderLocation(bodyInk,"lowerSleeve");
 inkArmLeaves=GetShaderLocation(bodyInk,"armLeaves");
 inkGrassSide=GetShaderLocation(bodyInk,"grassSide");
 inkGrassCovers=GetShaderLocation(bodyInk,"grassCovers");
 inkGrassPaint=GetShaderLocation(bodyInk,"grassPaint");
 inkGrassSource=GetShaderLocation(bodyInk,"grassSource");
 inkGrassToPaint=GetShaderLocation(bodyInk,"grassToPaint");
 inkGrassArc=GetShaderLocation(bodyInk,"grassArc");
 inkWalkYoke=GetShaderLocation(bodyInk,"walkYoke");
 inkWalkMantle=GetShaderLocation(bodyInk,"walkMantle");
 inkSleeveFrame=GetShaderLocation(bodyInk,"sleeveFrame");
 inkSleeveTufts=GetShaderLocation(bodyInk,"sleeveTufts");
 inkSleeveSeat=GetShaderLocation(bodyInk,"sleeveSeat[0]");
 constexpr auto& seat=marsh_keeper_stride::SleeveSeat;
 static_assert(seat.size()==33);
 SetShaderValueV(bodyInk,inkSleeveSeat,seat.data(),SHADER_UNIFORM_FLOAT,int(seat.size()));
 constexpr auto& opening=marsh_keeper_stride::SleeveOpening;
 static_assert(opening.size()==33);
 SetShaderValueV(bodyInk,GetShaderLocation(bodyInk,"sleeveOpening[0]"),opening.data(),SHADER_UNIFORM_FLOAT,int(opening.size()));
 inkGrassContact=GetShaderLocation(bodyInk,"grassContact");
 inkGrassRidgeLift=GetShaderLocation(bodyInk,"grassRidgeLift[0]");
 inkGrassHem=GetShaderLocation(bodyInk,"grassHem");
 inkLeafTips=GetShaderLocation(bodyInk,"leafTips");
 inkLeafAxis=GetShaderLocation(bodyInk,"leafAxis");
 inkFoliage=GetShaderLocation(bodyInk,"foliage");
 inkFoliageRoots=GetShaderLocation(bodyInk,"foliageRoots");
 inkFoliageView=GetShaderLocation(bodyInk,"foliageView");
 SetShaderValue(bodyInk,GetShaderLocation(bodyInk,"foliageHinge"),marsh_keeper_shoulder::FoliageHinge,SHADER_UNIFORM_VEC4);
 SetShaderValue(bodyInk,GetShaderLocation(bodyInk,"foliageSprigs"),marsh_keeper_shoulder::FoliageSprigs,SHADER_UNIFORM_VEC2);
 inkSleeveVolume=GetShaderLocation(bodyInk,"sleeveVolume");
 inkGripBlend=GetShaderLocation(bodyInk,"gripBlend");
 inkSkinSocket=GetShaderLocation(bodyInk,"skinSocket");
 inkCastSeat=GetShaderLocation(bodyInk,"castSeat");
 inkBarkDivision=GetShaderLocation(bodyInk,"barkDivision");
 inkBarkWrap=GetShaderLocation(bodyInk,"barkWrap");
 inkMossStencil=GetShaderLocation(bodyInk,"mossStencil");
 inkMossFacing=GetShaderLocation(bodyInk,"mossFacing");
}
}
