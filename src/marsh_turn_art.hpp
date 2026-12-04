#pragma once
#include <cstdint>
#include <cstring>
#include "generated/marsh_keeper_bell_fit_data.hpp"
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
inline int inkLimits=-1,inkMode=-1,inkLimbReveal=-1,inkLimbPlane=-1;
inline int inkMantleSockets=-1,inkMantlePass=-1,inkClothMotion=-1;
inline int inkSleeveVolume=-1;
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
inline std::vector<unsigned char> alpha;
inline Texture2D ink{};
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
 if(bodyInk.id)UnloadShader(bodyInk);
 if(bellPaint.texture.id)UnloadTexture(bellPaint.texture);
 if(keeper::ink.id)UnloadTexture(keeper::ink);
 if(keeper::footInk.id)UnloadTexture(keeper::footInk);
 bodyInk={};
 bellPaint={};
 keeper::ink={};
 keeper::footInk={};
 keeper::alpha.clear();
 keeper::footAlpha.clear();
 keeper::hasSockets=false;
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
 for(int i=0;i<int(painting.pages.size());i++){
  std::snprintf(path,sizeof(path),"assets/media/mokradla-obrot/%s-%d-%d.png",cropped?prefix:"neutral",s,i);
  Image image=LoadImage(path);
  if(!image.data)return false;
  if(image.width<=0||image.height<=0||image.width>2048||image.height>2048||
     (!cropped&&(image.width!=w*8||image.height!=h*8))){UnloadImage(image);return false;}
  ImageFormat(&image,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  auto& page=painting.pages[i];
  page.texture=LoadTextureFromImage(image);
  if(!page.texture.id){UnloadImage(image);return false;}
  SetTextureFilter(page.texture,TEXTURE_FILTER_BILINEAR);
  page.alpha.resize(image.width*image.height);
  const auto* color=static_cast<const Color*>(image.data);
  std::transform(color,color+page.alpha.size(),page.alpha.begin(),[](Color c){return c.a;});
  UnloadImage(image);
 }
 for(const auto& rect:painting.views){
  if(rect.page>=painting.pages.size()||rect.w<2||rect.h<2||rect.left+rect.w>w||rect.top+rect.h>h)return false;
  const auto& texture=painting.pages[rect.page].texture;
  if(rect.x+rect.w>texture.width||rect.y+rect.h>texture.height)return false;
 }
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
 uniform vec4 bellPose;
 uniform vec3 bellView;
 uniform vec4 bellCloak;
 uniform vec2 bellCellOrigin;
 uniform vec3 bellCoverRows;
 uniform vec4 limbReveal;
 uniform vec3 limbPlane;
 uniform vec4 mantleSockets;
 uniform vec3 clothMotion;
 uniform int mantlePass;
 uniform float sleeveVolume;
 uniform int mode;
 out vec4 finalColor;
 vec4 bellTile(vec2 p,float tile,vec2 grid){
  return texture(bellTexture,(p+vec2(mod(tile,grid.x),floor(tile/grid.x)))/grid);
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
 float mantleAt(vec2 pixel,vec2 socket){
  vec2 local=pixel-socket;
  float across=abs(local.x);
  float hem=22.25-.014*local.x*local.x;
  return (1.-smoothstep(19.5,24.5,across))*(1.-smoothstep(hem-.6,hem+.7,local.y));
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
 void main(){
  // Each side of the cropped rectangle has a transparent gutter. Keep the
  // complete animation mesh while sampling only this one facing on the page.
  vec4 color=texture(texture0,clamp(fragTexCoord,viewLimits.xy,viewLimits.zw));
  vec2 size=vec2(textureSize(texture0,0));
  vec2 pixel=fragTexCoord*size,rightMantlePixel=pixel;
  if(any(notEqual(clothMotion.xy,vec2(0.)))){
   // Move the painted moss and its hem together, tethered at the sides of the coat.
   vec2 local=pixel-mantleSockets.zw;
   float influence=1.-smoothstep(.42,1.,length((local-vec2(0.,9.))/vec2(29.,27.)));
   rightMantlePixel=pixel-clothMotion.xy*influence;
   vec4 moved=texture(texture0,clamp(rightMantlePixel/size,viewLimits.xy,viewLimits.zw));
   color.rgb=mix(color.rgb,moved.rgb,smoothstep(.25,.94,moved.a));
  }
  if(clothMotion.z>0.){
   // This sleeve also draws above the coat. Keep its total coverage as it rises.
   color.a*=(1.-clothMotion.z)/max(.0001,1.-color.a*fragColor.a*clothMotion.z);
  }
  if(limbReveal.x!=0.){
   float texelY=pixel.y;
   if(limbReveal.y<0.){
    // Give the attachment a shallow contact shadow without erasing the sleeve.
    if(mod(texelY,208.)<104.){
     float seam=smoothstep(limbReveal.z,limbReveal.w,length(posedPosition-limbPlane.xy));
     color.rgb*=mix(.90,1.,seam);
    }
    color.a*=limbReveal.x;
   }else{
    float row=limbReveal.y>0.?mod(texelY,limbReveal.y):dot(posedPosition,limbPlane.xy)+limbPlane.z;
    float front=smoothstep(limbReveal.z,limbReveal.w,row);
    if(limbReveal.x>0.)color.a*=limbReveal.x*front;
    else{
     // Match source-over opacity when both passes meet on a transparent edge.
     color.a*= (1.-front)/max(.0001,1.-color.a*fragColor.a*front);
    }
   }
  }
  if(mode==2){if(color.a<.62)discard;finalColor=vec4(fragColor.a);return;}
  if(mode==0&&sleeveVolume>0.)
   color.rgb*=sleeveLight(pixel);
  if(bellPose.w>0.){
   vec2 delta=(posedPosition-bellPose.xy)*bellView.y;
   float c=cos(bellPose.z),s=sin(bellPose.z);
   // Use the posed plane so the animated cloth cannot stretch the metal.
   vec2 p=mat2(c,-s,s,c)*delta+vec2(18.,6.);
   const vec2 cellSize=vec2(36.,42.);
   if(all(greaterThanEqual(p,vec2(0.)))&&all(lessThan(p,cellSize))){
    // The leading mantle follows the painted collar in torso texture space.
    vec2 coat=rightMantlePixel-bellCellOrigin;
    vec2 t=clamp((coat.y-bellCoverRows.xy)/(bellCoverRows.yz-bellCoverRows.xy),0.,1.);
    float barkEdge=mix(bellCloak.x,bellCloak.y,t.x)+(bellCloak.z-bellCloak.y)*t.y;
    float inFront=smoothstep(-.5,.5,coat.x*bellCloak.w-barkEdge);
    if(inFront>0.||color.a<1.){
     vec4 metal=bronzeView(p/cellSize);
     if(metal.a>0.){
      vec3 base=color.rgb*color.a*(1.-metal.a*inFront);
      vec3 bronze=metal.rgb*(1.-color.a*(1.-inFront));
      color.a=color.a*(1.-metal.a)+metal.a;
      color.rgb=(base+bronze)/max(color.a,.0001);
     }
    }
   }
  }
  if(mantlePass!=0){
   // The lappets are cut from the same painted torso UVs. Composite them
   // in front of the sleeves and preserve the body's original edge alpha.
   float cover=max(mantleAt(pixel,mantleSockets.xy),mantleAt(rightMantlePixel,mantleSockets.zw));
   if(mantlePass>0)color.a*=cover;
   else color.a*=(1.-cover)/max(.0001,1.-color.a*fragColor.a*cover);
  }
  finalColor=vec4(mode==1?fragColor.rgb:color.rgb*fragColor.rgb,fragColor.a*color.a);
 }
 )GLSL";
 bodyInk=LoadShaderFromMemory(paintedSurface,pigment);
 if(!bodyInk.id||bodyInk.id==rlGetShaderIdDefault()){bodyInk={};unloadActors();return;}
 inkLimits=GetShaderLocation(bodyInk,"viewLimits");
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
 inkClothMotion=GetShaderLocation(bodyInk,"clothMotion");
 inkSleeveVolume=GetShaderLocation(bodyInk,"sleeveVolume");
}
}
