#pragma once
#include <cstdint>
#include <cstring>
#include "raymath.h"
#include "generated/field_motion.hpp"
#include "generated/marsh_keeper_bell_fit_data.hpp"
#include "generated/marsh_keeper_shoulder_data.hpp"
#include "generated/marsh_turn_frames.hpp"
#include "marsh_leech_art.hpp"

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
 std::vector<unsigned char> alpha;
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
inline Texture2D barkStrip{};
inline int inkBark=-1,inkBarkFrame=-1;
inline int inkLimits=-1,inkMode=-1,inkLimbReveal=-1,inkLimbPlane=-1;
inline int inkMantleSockets=-1,inkMantlePass=-1,inkClothMotion=-1,inkFoliage=-1;
inline int inkFoliageRoots=-1,inkFoliageView=-1;
inline int inkSleeveVolume=-1;
inline int inkGripBlend=-1;
inline int inkSkinSocket=-1,inkCastSeat=-1,inkBarkDivision=-1,inkBarkWrap=-1,inkMossStencil=-1,inkMossFacing=-1;
inline int inkLeafTips=-1,inkLeafAxis=-1,inkArmLeaves=-1;
inline int inkGrassSide=-1,inkGrassCovers=-1,inkGrassPaint=-1,inkGrassSource=-1;
inline int inkGrassToPaint=-1,inkGrassContact=-1,inkGrassHem=-1,inkGrassRidgeLift=-1;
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
inline Texture2D shoulderHem{};
inline std::vector<unsigned char> grassAlpha;
inline std::vector<unsigned char> skinAlpha;
struct BarkMotion {float grip,canopy,extension,tips;};
inline std::array<BarkMotion,65> barkMotion{};
inline bool hasBarkMotion=false;
struct MossMotion {float middle,carry,nearCurl,farCurl,middleCurl;};
inline std::array<MossMotion,257> mossMotion{};
inline bool hasMossMotion=false;

inline void loadSkin(){
 Image layers=LoadImage("assets/media/mokradla-obrot/keeper-shoulder-grass.png");
 if(layers.data){
  if(layers.width==GrassCols*GrassW&&(layers.height==8*GrassSheetHeight||layers.height==5*GrassSheetHeight)){
   ImageFormat(&layers,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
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
 Image image=LoadImage("assets/media/mokradla-obrot/keeper-arm-skin.png");
 if(!image.data)return;
 if(image.width==SkinColumns*SleeveW&&image.height==SkinRows*SleeveH){
  ImageFormat(&image,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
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
    const auto start=(rect.y+row-rect.top)*page.texture.width+rect.x;
    int lo=0,hi=rect.w-1;
    while(lo<rect.w&&page.alpha[start+lo]<156)lo++;
    while(hi>lo&&page.alpha[start+hi]<156)hi--;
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

inline void load(){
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
  loadSkin();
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
 if(bodyInk.id)UnloadShader(bodyInk);
 if(bellPaint.texture.id)UnloadTexture(bellPaint.texture);
 if(keeper::ink.id)UnloadTexture(keeper::ink);
 if(keeper::skin.id)UnloadTexture(keeper::skin);
 if(keeper::shoulderGrass.id)UnloadTexture(keeper::shoulderGrass);
 keeper::shoulderGrass={};
 if(keeper::shoulderHem.id)UnloadTexture(keeper::shoulderHem);
 keeper::shoulderHem={};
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
    const auto* start=page.alpha.data()+(rect.y+line)*page.texture.width+rect.x;
    if(std::any_of(start+l,start+r+1,[](unsigned char v){return v!=0;})){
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
inline void paintTrunkMoss(std::vector<Color>& strip){
 static_assert(MossTop+MossRows<=turn::CellH[3]);
 if(!FileExists(MossPath))return;
 Image moss=LoadImage(MossPath);
 if(!moss.data)return;
 if(moss.width==ViewCount&&moss.height==MossRows){
  ImageFormat(&moss,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  const auto* src=static_cast<const Color*>(moss.data);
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
inline void paintMantleFringe(const Painting& painting,int page,Image& image,const std::vector<Vector4>& fringe){
 if(fringe.empty())return;
 auto* rgba=static_cast<Color*>(image.data);
 for(int i=0;i<ViewCount;++i){
  const auto& r=painting.views[i];
  if(r.page!=page||r.x+r.w>image.width||r.y+r.h>image.height)continue;
  const float width=field_motion::sample(field_motion::keeperWidth,float(i)/ViewCount);
  for(int x=0;x<r.w;++x){
   // Follow coatGrain's angular scale, with a shallow drop across each shoulder.
   const float offset=(r.left+x+.5f-turn::AnchorX[3])*width/36.f;
   const float u=std::clamp(offset,-.83f,.83f);
   const float column=i+(std::asin(u)+(offset-u)*1.793f)*(ViewCount/(2.f*PI));
   const int whole=int(std::floor(column)),a=(whole%ViewCount+ViewCount)%ViewCount,b=(a+1)%ViewCount;
   const float tx=column-whole,top=FringeTop+4.5f*std::max(0.f,1.f-offset*offset);
   const int start=int(std::ceil(top));
   const float ty=start-top;
   const int end=std::min(int(r.h),start-r.top+FringeRows-1);
   for(int y=std::max(0,start-r.top);y<end;++y){
    auto& c=rgba[(r.y+y)*image.width+r.x+x];
    if(!c.a)continue;
    const auto* row=fringe.data()+(r.top+y-start)*ViewCount;
    const auto above=Vector4Lerp(row[a],row[b],tx);
    const auto below=Vector4Lerp(row[a+ViewCount],row[b+ViewCount],tx);
    const auto fibre=Vector4Lerp(above,below,ty);
    if(fibre.w<=0.f)continue;
    const auto over=[&](unsigned char value,float pigment){
     return static_cast<unsigned char>(std::min(255.f,value*(1-fibre.w)+pigment+.5f));
    };
    c={over(c.r,fibre.x),over(c.g,fibre.y),over(c.b,fibre.z),c.a};
   }
  }
 }
}
inline void uploadBark(std::vector<Color>& strip){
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
 // The angular image has no seam. A fixed coordinate scale preserves the
 // pitch of the grain even when the artwork narrows to let a sleeve pass.
 paintTrunkMoss(strip);
 Image image{strip.data(),ViewCount,turn::CellH[3],1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
 barkStrip=LoadTextureFromImage(image);
 if(barkStrip.id){SetTextureWrap(barkStrip,TEXTURE_WRAP_REPEAT);SetTextureFilter(barkStrip,TEXTURE_FILTER_BILINEAR);}
}
inline bool loadPaintings(int s,Painting& painting,bool walk,const char* alternate=nullptr){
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
  Image image=LoadImage(path);
  if(!image.data)return false;
  if(image.width<=0||image.height<=0||image.width>2048||image.height>2048||
     (!cropped&&(image.width!=w*8||image.height!=h*8))){UnloadImage(image);return false;}
  ImageFormat(&image,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  if(!strip.empty()){
   readBarkMeridians(painting,i,image,strip);
   paintMantleFringe(painting,i,image,fringe);
  }
  auto& page=painting.pages[i];
  page.texture=LoadTextureFromImage(image);
  if(!page.texture.id){UnloadImage(image);return false;}
  SetTextureFilter(page.texture,TEXTURE_FILTER_BILINEAR);
  page.alpha.resize(image.width*image.height);
  const auto* color=static_cast<const Color*>(image.data);
  std::transform(color,color+page.alpha.size(),page.alpha.begin(),[](Color c){return c.a;});
  UnloadImage(image);
 }
 painting.occupancy.clear();painting.occupancy.reserve(painting.views.size());
 for(const auto& rect:painting.views){
  if(rect.page>=painting.pages.size()||rect.w<2||rect.h<2||rect.left+rect.w>w||rect.top+rect.h>h)return false;
  const auto& texture=painting.pages[rect.page].texture;
  if(rect.x+rect.w>texture.width||rect.y+rect.h>texture.height)return false;
  painting.occupancy.push_back(paintedCells(painting.pages[rect.page],rect,w,h));
 }
 if(!strip.empty())uploadBark(strip);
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
inline bool loadToadFront(){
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
 if(toad::frontInk.id&&loadPaintings(0,toad::body,false,"toad-chest")){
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
inline void loadToadLegs(){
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
 if(toad::limbInk.id&&!loadToadFront()&&!loadPaintings(0,toad::body,false,"toad-body"))toad::unload();
}

inline bool loadSpecies(int s){
 char path[96];
 if(!loadPaintings(s,paintings[s],false))return false;
 if(needsWalkCels(s)&&!loadPaintings(s,walkingPaintings[s],true))return false;
 // RGBA bytes carry two signed 16-bit vertex coordinates. This PNG is CPU
 // geometry, so its pixels are decoded without filtering, color space conversion or upload.
 std::snprintf(path,sizeof(path),"assets/media/mokradla-obrot/motion-%d.png",s);
 Image motion=LoadImage(path);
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
inline PaintPage loadBellPaint(const char* path){
 if(!FileExists(path))return {};
 auto image=LoadImage(path);
 if(!image.data)return {};
 PaintPage paint;
 if(bellLayout(image.width,image.height).columns){
  ImageFormat(&image,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  paint.texture=LoadTextureFromImage(image);
  if(paint.texture.id){
   const auto* color=static_cast<const Color*>(image.data);
   paint.alpha.resize(std::size_t(image.width)*image.height);
   std::transform(color,color+paint.alpha.size(),paint.alpha.begin(),[](Color c){return c.a;});
   SetTextureFilter(paint.texture,TEXTURE_FILTER_BILINEAR);
  }
 }else{
  TraceLog(LOG_WARNING,"MARSH: ignoring incompatible bell atlas %s (%d x %d)",path,image.width,image.height);
 }
 UnloadImage(image);
 return paint;
}
inline void loadActors(){
 if(ready())return;
 unloadActors();
 leech::load();
 for(int s=0;s<int(paintings.size());s++)if(!loadSpecies(s)){unloadActors();return;}
 for(const char* bellPath:{"assets/media/mokradla-obrot/keeper-bell-turn.png","assets/media/mokradla-obrot/keeper-bell.png"}){
  bellPaint=loadBellPaint(bellPath);
  if(bellPaint.texture.id)break;
 }
 keeper::load();
 keeper::loadFeet();
 keeper::loadBellMotion();
 loadToadLegs();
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
  if(mossFacing>=0.&&mask.a>.5)return vec2(twig<0.?mask.r:mask.g,mask.b);
  float split=smoothstep(-.7,.7,local.x);
  return vec2(leafCut(local,side)*(twig<0.?1.-split:split),1.);
 }
 vec3 coatGrain(vec2 pixel,vec3 base){
  if(barkFrame.w<=0.)return base;
  // No lateral deformation of the painted rows. At the sides continue
  // with the tangent instead of stretching the last column to the outline.
  vec2 local=pixel-barkFrame.xy;
  float x=local.x*barkFrame.w/36.;
  float u=clamp(x,-.83,.83);
  float longitude=(asin(u)+(x-u)*1.793)*.15915494309;
  vec2 scale=vec2(textureSize(barkStrip,0));
  vec3 bark=texture(barkStrip,vec2(barkFrame.z+longitude+.5/scale.x,local.y/scale.y)).rgb;
  // The head and the pinned ridge are part of the collar. Keep them
  // on the same source as the separate leaves that hinge off its edge.
  float coverage=smoothstep(54.,69.,local.y)*(1.-smoothstep(127.,138.,local.y));
  return mix(base,bark,coverage);
 }
 vec4 leafSprig(vec2 socket,vec2 at,float pressure,float outward,float twig,float sleeveSide,vec2 size){
  vec2 local=leafLocal(at,pressure,outward,twig);
  float cut=bladeCut(local,sleeveSide,twig).x;
  if(cut<=0.)return vec4(0.);
  vec4 leaf=texture(texture0,clamp((socket+local)/size,viewLimits.xy,viewLimits.zw));
  return vec4(leaf.rgb,leaf.a*cut);
 }
 vec4 leafPlate(vec2 socket,vec2 root,float lift,float lag,float sleeveSide,vec2 size){
  vec2 local=onCoat((posedPosition-root)*foliageView.x);
  if(abs(local.x)>41.||local.y< -12.||local.y>41.)return vec4(0.);
  float outward=clamp(sleeveSide*foliageView.y-foliage.z*foliageHinge.w,-1.,1.);
  vec4 left=leafSprig(socket,local,lift,outward,-1.,sleeveSide,size);
  vec4 right=leafSprig(socket,local,lag,outward,1.,sleeveSide,size);
  vec4 lower=outward>0.?left:right,upper=outward>0.?right:left;
  // The two cuts share a bilinear stencil. A trace of the opposite blade
  // can tint a solid leaf as the tips pass. Preserve the outside silhouette.
  upper.a*=mix(1.,smoothstep(.04,.12,upper.a),smoothstep(.9,1.,lower.a));
  return layerOver(lower,upper);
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
  if(barkFrame.w>0.)color.rgb=coatGrain(pixel,color.rgb);
  if(grassSource.z>0.){
   // Read the pigment from the very torso painting that the frond peeled off.
   vec2 rest=mod(pixel,64.);
   vec2 source=(grassSource.xy+rest-vec2(32.,24.))*grassSource.zw;
   vec4 pigment=texture(grassPaint,clamp(source,viewLimits.xy,viewLimits.zw));
   color.rgb=mix(color.rgb,pigment.rgb,smoothstep(.15,.80,pigment.a));
   int tile=int(floor(pixel.y/64.))*32+int(floor(pixel.x/64.));
   if(grassContact.z>0. && color.a>0.){
    // Compare the moved texel with the painted hem at its destination on the coat.
    // R/G follow the two sides of each row. B follows the fixed ridge above it.
    vec2 local=onCoat((posedPosition-grassContact.xy)*grassContact.z);
    vec2 at=local+vec2(32.,24.);
    float column=(float(tile%128)+.5)/128.;
    vec2 scan=clamp(at,vec2(.5),vec2(63.5))/64.;
    vec2 edges=texture(grassHem,vec2(column,scan.y)).rg*63.75;
    float crown=texture(grassHem,vec2(column,scan.x)).b*63.75;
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
    float moved=smoothstep(.005,.045,length(local-(rest-vec2(32.,24.))));
    // Inside the hem the stationary chest is always in front. Keep the
    // pigment-based feather at its edge, where the leaf can meet the sleeve.
    float innerCoat=smoothstep(1.25,2.60,max(aboveRidge,medial*smoothstep(.04,.36,abs(side))))*
                    smoothstep(-1.,.5,at.y)*(1.-smoothstep(63.5,65.,at.y));
    color.a*=1.-moved*max(innerCoat,max(chest,ridge)*smoothstep(.26,.85,cloth));
   }
  }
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
    float front=limbReveal.y<0.?mix(actionFront,limbPlane.w,-2.*limbReveal.y):actionFront;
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
     color.a*=1.-metal.a*(1.-cloth*(1.-metalFront));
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
   if(foliage.w>0.){
    float leftCut=leafCut(pixel-mantleSockets.xy,1.),rightCut=leafCut(pixel-mantleSockets.zw,-1.);
    bool rightNear=foliage.z>0.;
    float side=smoothstep(.16,.62,abs(foliage.z))*foliage.w;
    float leftFixed=left-leftCut*foliage.w,rightFixed=right-rightCut*foliage.w;
    float fixedCover=mix(max(leftFixed,rightFixed),rightNear?rightFixed:leftFixed,side);
    vec4 a=leafPlate(mantleSockets.xy,foliageRoots.xy,foliage.x,leafTips.x,1.,size);
    vec4 b=leafPlate(mantleSockets.zw,foliageRoots.zw,foliage.y,leafTips.y,-1.,size);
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
    if(mantlePass>0&&moving>0.){
     vec3 pigment=(nearLeaf.rgb*front+farLeaf.rgb*back)/floating;
     color.rgb=mix(color.rgb,pigment,moving/frontAlpha);
    }else if(mantlePass<0){
     // Reveal a stationary piece of bark under the cutout's resting edge.
     float rest=mix(max(leftCut,rightCut),rightNear?rightCut:leftCut,side)*foliage.w;
     float open=max(0.,rest-moving);
     if(open>0.){
      vec2 barkAt=(pixel+vec2(0.,14.))/size;
      vec4 bark=texture(texture0,clamp(barkAt,viewLimits.xy,viewLimits.zw));
      color.rgb=mix(color.rgb,coatGrain(barkAt*size,bark.rgb),open*smoothstep(.82,.98,bark.a));
     }
    }
   }
   if(mantlePass>0)color.a=frontAlpha;
   else color.a=max(0.,color.a-frontAlpha)/max(.0001,1.-fragColor.a*frontAlpha);
   for(int layer=0;layer<2;layer++){
    bool left=layer==0;
    float support=left?supported.x:supported.y;
    if(support<=0.)continue;
    // Both coat passes expose the same underpainting so each leaf is drawn once.
    vec2 local=pixel-(left?mantleSockets.xy:mantleSockets.zw)+vec2(32.,24.);
    if(all(greaterThanEqual(local,vec2(0.)))&&all(lessThan(local,vec2(64.)))){
     float cell=(left?64.:0.)+mossFacing;
     vec2 tile=vec2(mod(cell,32.),floor(cell/32.))*64.;
     vec4 bark=texture(grassPaint,(tile+local)/vec2(textureSize(grassPaint,0)));
     color.rgb=mix(color.rgb,bark.rgb,bark.a*support);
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
 bodyInk=LoadShaderFromMemory(paintedSurface,pigment);
 if(!bodyInk.id||bodyInk.id==rlGetShaderIdDefault()){bodyInk={};unloadActors();return;}
 inkLimits=GetShaderLocation(bodyInk,"viewLimits");
 inkBark=GetShaderLocation(bodyInk,"barkStrip");inkBarkFrame=GetShaderLocation(bodyInk,"barkFrame");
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
