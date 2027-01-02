#pragma once
#include "terrain_masks.hpp"
#include "generated/marsh_mist_data.hpp"
#include "generated/marsh_water_data.hpp"
#include "marsh_actor_art.hpp"
#include "marsh_footprints.hpp"
#include "marsh_mist_lakes.hpp"
#include "ground_cache.hpp"
namespace marsh_art {
constexpr char SceneryPath[]="assets/media/mokradla-osada/osada.png";
constexpr char WorksitePath[]="assets/media/mokradla-warsztaty/warsztaty.png";
constexpr char LandmarkPath[]="assets/media/mokradla-latarnia-upust/latarnia-i-upust.png";
// Cells share a ground anchor at 208 / 230 of their height. The hut uses double density.
constexpr Rectangle SceneryCells[]={{720,0,360,460},{1080,0,360,460},{0,0,720,920},{1440,0,360,460},
 {720,460,360,460},{1080,460,360,460},{1440,460,360,460},{0,920,360,460},{0,0,360,460},{360,0,360,460},
 {0,0,360,460},{360,0,360,460}};
constexpr int FirstWorksite=MarshFishTrap-MarshPropStart;
constexpr int FirstLandmark=MarshCausewayLantern-MarshPropStart;
static_assert(std::size(SceneryCells)==RidgePropStart-MarshPropStart);
constexpr Rectangle ChestRow={360,920,768,256};
inline Texture2D mini{},land{},peat{},waterDetail{},roadDetail{},mistBanks{},scenery{},worksites{},landmarks{};
inline Texture2D contacts{};
constexpr int ContactWidth=200,ContactHeight=116,ContactLeft=-10,ContactTop=124;
constexpr int ContactDensity=2,ContactColumns=4;
inline float softFoot(float dx,float dy,float rx,float ry){
 const float d=dx*dx/(rx*rx)+dy*dy/(ry*ry);
 const float edge=std::max(0.f,1-d);
 return edge*edge;
}
inline void prepareContacts(){
 using namespace marsh_footprints;
 constexpr int w=ContactWidth*ContactDensity,h=ContactHeight*ContactDensity;
 constexpr int rows=(int(std::size(profiles))+ContactColumns-1)/ContactColumns;
 Image im=GenImageColor(ContactColumns*w,rows*h,BLANK);
 auto pixels=static_cast<Color*>(im.data);
 for(int id=0;id<int(std::size(profiles));id++){
  const auto& p=profiles[id];
  const float left=p.feet[0].x,right=p.feet[p.count-1].x;
  for(int y=0;y<h;y++)for(int x=0;x<w;x++){
   float u=ContactLeft+(x+.5f)/ContactDensity,v=ContactTop+(y+.5f)/ContactDensity;
   float row=groundRow(p,u);
   // Diffuse occlusion beneath the mass, strongest behind its bearing edge.
   const float along=(u-(left+right)*.5f)/((right-left)*.5f+8);
   float a=.42f*softFoot(along,v-row+p.bedDepth*.78f,1.05f,p.bedDepth*1.9f);
   for(int i=0;i<p.count;i++){
    const auto& f=p.feet[i];float dx=u-f.x,dy=v-f.y;
    a=std::max(a,.83f*softFoot(dx,dy,f.rx*1.35f,f.ry*1.45f));
    a=std::max(a,.50f*softFoot(dx,dy,f.rx*2.2f,f.ry*2.2f));
   }
   if(id==4)a=std::max(a,.52f*softFoot(u-82,v-207,8,3)); // grounded paddle blade
   pixels[(id/ContactColumns*h+y)*im.width+id%ContactColumns*w+x]={15,19,13,(unsigned char)std::lround(255*a)};
  }
 }
 contacts=LoadTextureFromImage(im);SetTextureFilter(contacts,TEXTURE_FILTER_BILINEAR);UnloadImage(im);
}
inline void seatScenery(Image& im,int first,int limit){
 using namespace marsh_footprints;
 // Darken the damp material just above each actual bearing surface and let the
 // last fraction of a pixel meet the soil. Open spaces beneath decking stay clear.
 ImageFormat(&im,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
 auto px=static_cast<Color*>(im.data);
 for(int id=first;id<limit;id++){
  Rectangle cell=SceneryCells[id];const float density=cell.width/180;
  const auto& p=profiles[id];
  for(int x=0;x<int(cell.width);x++){
   const float u=(x+.5f)/density,row=groundRow(p,u);
   if(u<p.feet[0].x-3||u>p.feet[p.count-1].x+3)continue;
   int bottom=std::min(int(cell.height)-1,int((row+5)*density));
   while(bottom>=int((row-3)*density)&&px[(int(cell.y)+bottom)*im.width+int(cell.x)+x].a<32)bottom--;
   const float bottomRow=(bottom+.5f)/density;
   const bool bearing=std::abs(bottomRow-row)<3;
   const float edge=bottomRow-1.25f+.48f*std::sin(u*1.19f)+.24f*std::sin(u*2.09f);
   const int end=bearing?bottom:int((row+2)*density);
   for(int y=int((row-6)*density);y<=end;y++){
    Color& c=px[(int(cell.y)+y)*im.width+int(cell.x)+x];if(!c.a)continue;
    float above=(bearing?edge:row)-(y+.5f)/density;
    float damp=std::clamp(1.f-std::max(0.f,above)/5.f,0.f,1.f)*.34f;
    c.r=(unsigned char)(c.r*(1-damp)+23*damp);c.g=(unsigned char)(c.g*(1-damp)+29*damp);c.b=(unsigned char)(c.b*(1-damp)+20*damp);
    // Only bury bottom edges, never punch a slit through a projecting root or oar.
    if(bearing&&above<1)
     c.a=(unsigned char)(c.a*std::clamp(above+.8f,0.f,1.f));
   }
  }
 }
}
inline Shader floorShader{};

// Four corner values per lattice cell. The fragment program samples
// this field several times per pixel at different moving coordinates.
// One MiB on the GPU. Outside the table, or on allocation failure, the
// shader computes the same four samples from their signed world coordinates.
inline constexpr int NoiseSlot=5;
inline Texture2D noiseLattice{};
inline int latticeEnabledLoc=-1;
inline void prepareNoiseLattice(){
 const int sampler=GetShaderLocation(floorShader,"noiseLattice");
 latticeEnabledLoc=GetShaderLocation(floorShader,"useLattice");
 if(sampler<0||latticeEnabledLoc<0||!mistBanks.id)return;
 const auto knot=[](unsigned x,unsigned y){
  unsigned v=(x*1597334677u)^(y*3812015801u);
  v=(v^(v>>16u))*0x7feb352du;
  v=(v^(v>>15u))*0x846ca68bu;
  return float((v^(v>>16u))>>8u)*(1.f/16777215.f);
 };
 if(!noiseLattice.id){
  std::vector<Vector4> pixels(256*256);
  for(unsigned j=0;j<256;j++)for(unsigned i=0;i<256;i++){
   const unsigned x=i-112,y=j-16;
   pixels[j*256+i]={knot(x,y),knot(x+1,y),knot(x,y+1),knot(x+1,y+1)};
  }
  noiseLattice=LoadTextureFromImage({pixels.data(),256,256,1,PIXELFORMAT_UNCOMPRESSED_R32G32B32A32});
 }
 // Units 0..4 belong to the quad and the four textures on the raylib batch.
 SetShaderValue(floorShader,sampler,&NoiseSlot,SHADER_UNIFORM_INT);
}

inline int surfaceDetailLoc=-1,originLoc=-1,motionLoc=-1,mistLoc=-1,mistBanksLoc=-1,detailLoc=-1,waterLoc=-1,roadLoc=-1,breakerLoc=-1;
inline int peatReliefLoc=-1;
inline bool peatReliefReady=false;
inline int waterfowlLoc=-1,lampCountLoc=-1,lampsLoc=-1;
inline ground_cache::Layer peatLayer;
inline int layerLoc=-1,scrollLoc=-1;
inline int receiverPassLoc=-1,receiverBaseLoc=-1;
constexpr int MaxGroundLamps=8; // Matches the shader's visible light budget.
constexpr Vector2 LanternGroundOffset{24.f,5.f};
constexpr float LanternLightRadius=140.f;
constexpr float LanternGlassHeight=88.f;
constexpr Vector2 LanternPoleOffset{-LanternGroundOffset.x/LanternLightRadius,
                                    -2.f*LanternGroundOffset.y/LanternLightRadius};
inline std::array<Vector3,MaxGroundLamps> visibleLamps{};
inline int visibleLampCount=0;
inline Vector2 lampOrigin{};
inline constexpr Vector3 MistColor{.79f,.855f,.88f};
inline bool floorReady=false;

inline Vector3 lanternGroundLight(const Prop& prop){
 const auto anchor=screen(prop.pos);
 const float scale=propArtSize(prop);
 // The glass hangs to the right of the pole. Project it down to the peat.
 return {anchor.x+LanternGroundOffset.x*scale,anchor.y+LanternGroundOffset.y*scale,LanternLightRadius*scale};
}

inline void bindGroundLamps(Vector2 origin){
 lampOrigin=origin;
 visibleLampCount=0;
 for(const auto& prop:game.props){
  if(prop.type!=MarshCausewayLantern)continue;
  const auto light=lanternGroundLight(prop);
  const float radius=light.z;
  if(radius<=0||light.x+radius<0||light.x-radius>WorldW||
     light.y+radius*.5f<0||light.y-radius*.5f-210.f>WorldH)continue;
  visibleLamps[visibleLampCount++]={light.x-origin.x,light.y-origin.y,1.f/radius};
  if(visibleLampCount==MaxGroundLamps)break;
 }
 SetShaderValue(floorShader,lampCountLoc,&visibleLampCount,SHADER_UNIFORM_INT);
 if(visibleLampCount)SetShaderValueV(floorShader,lampsLoc,visibleLamps.data(),SHADER_UNIFORM_VEC3,visibleLampCount);
}

template<std::size_t N>
inline Vector4 sampleMotion(const float (&keys)[N][4],float period,float seconds){
 constexpr int last=int(N)-1;
 const float frame=last*std::fmod(std::max(seconds,0.f),period)/period;
 const int i=std::min(int(frame),last-1);
 const float t=frame-i;
 return {interpolate(keys[i][0],keys[i+1][0],t),interpolate(keys[i][1],keys[i+1][1],t),
         interpolate(keys[i][2],keys[i+1][2],t),interpolate(keys[i][3],keys[i+1][3],t)};
}
inline Texture2D loadScenery(const char* path,int width,int height,int first,int limit){
 Texture2D texture{};
 Image objects=LoadImage(path);
 if(objects.data&&objects.width==width&&objects.height==height){
  seatScenery(objects,first,limit);
  texture=LoadTextureFromImage(objects);SetTextureFilter(texture,TEXTURE_FILTER_BILINEAR);
 }
 if(objects.data)UnloadImage(objects);
 return texture;
}
inline void load(){
 scenery=loadScenery(SceneryPath,1800,1380,0,FirstWorksite);
 worksites=loadScenery(WorksitePath,720,460,FirstWorksite,FirstLandmark);
 landmarks=loadScenery(LandmarkPath,720,460,FirstLandmark,int(std::size(SceneryCells)));
 prepareContacts();
 loadActors();
}
inline void prop(int design,int w,int h){
 const auto& atlas=design>=FirstLandmark?landmarks:design>=FirstWorksite?worksites:scenery;
 DrawTexturePro(atlas,SceneryCells[design],{0,0,float(w),float(h)},{},0,WHITE);
}
inline terrain_masks::Pixels buildMasks(){
 constexpr int n=512;
 terrain_masks::Pixels result(n);
 for(int y=0;y<n;y++)for(int x=0;x<n;x++){
  V p{(x+.5f)*MapSize/n,(y+.5f)*MapSize/n};
  float shore=marsh::shore(p),road=marsh::road(p);
  Color mask=rgb(int(255*std::clamp(.5f+shore*.125f,0.f,1.f)),int(255*std::clamp(1-road/3.f,0.f,1.f)),0);
  result.field[y*n+x]=mask;
 }
 // Pack the slope of the shoreline into the spare channels of the terrain map.
 // Averaging across two texels keeps the wash moving with the bank between tiles.
 auto* mask=result.field.data();
 constexpr float gradientScale=8.f*n/(255.f*MapSize);
 const auto packSlope=[](float slope){
  return static_cast<unsigned char>(std::lround(255.f*std::clamp(.5f+.25f*slope,0.f,1.f)));
 };
 for(int y=0;y<n;y++)for(int x=0;x<n;x++){
  const int left=std::max(0,x-2),right=std::min(n-1,x+2);
  const int top=std::max(0,y-2),bottom=std::min(n-1,y+2);
  auto& at=mask[y*n+x];
  at.b=packSlope((int(mask[y*n+right].r)-mask[y*n+left].r)*gradientScale/(right-left));
  at.a=packSlope((int(mask[bottom*n+x].r)-mask[top*n+x].r)*gradientScale/(bottom-top));
 }
 return result;
}
inline void prepareFloor(std::future<terrain_masks::Pixels>& work){
 auto pixels=work.get();
 mistBanks=loadLakeMist(pixels.ground());
 land=LoadTextureFromImage(pixels.ground());
 mini=terrain_masks::Field.bake([&](V p){
  const Color mask=pixels.at(p);
  const float shore=(mask.r/255.f-.5f)*8,road=(1-mask.g/255.f)*3;
  return shore<-.55f?rgb(32,66,62):road<1.7f?rgb(143,126,83):rgb(74,83,57);
 });
 SetTextureFilter(land,TEXTURE_FILTER_BILINEAR);SetTextureWrap(land,TEXTURE_WRAP_CLAMP);
 if(FileExists("assets/media/mokradla-runo/torf-runo.png"))
  peat=LoadTexture("assets/media/mokradla-runo/torf-runo.png");
 peatReliefReady=peat.id!=0;
 if(!peat.id)peat=LoadTexture("assets/media/mokradla-torf/torf.png");
 waterDetail=LoadTexture("assets/media/mokradla-woda/fale.png");
 roadDetail=LoadTexture("assets/media/mokradla-groble/torf-drogi.png");
 if(mistBanks.id){
  GenTextureMipmaps(&mistBanks);
  SetTextureWrap(mistBanks,TEXTURE_WRAP_CLAMP);SetTextureFilter(mistBanks,TEXTURE_FILTER_TRILINEAR);
 }
 for(auto* texture:{&peat,&waterDetail,&roadDetail})if(texture->id){
  GenTextureMipmaps(texture);
  SetTextureWrap(*texture,TEXTURE_WRAP_REPEAT);SetTextureFilter(*texture,TEXTURE_FILTER_TRILINEAR);
 }
 floorShader=startup_shaders::files("marsh","assets/shaders/mokradla.vs","assets/shaders/mokradla.fs");
 if(!IsShaderValid(floorShader)||floorShader.id==rlGetShaderIdDefault())return;
 originLoc=GetShaderLocation(floorShader,"origin");motionLoc=GetShaderLocation(floorShader,"waterMotion");
 mistLoc=GetShaderLocation(floorShader,"mistMotion");
 surfaceDetailLoc=GetShaderLocation(floorShader,"surfaceDetail");
 mistBanksLoc=GetShaderLocation(floorShader,"mistBanks");
 waterfowlLoc=GetShaderLocation(floorShader,"waterfowlPass");
 layerLoc=GetShaderLocation(floorShader,"soilLayer");
 scrollLoc=GetShaderLocation(floorShader,"scroll");
 lampCountLoc=GetShaderLocation(floorShader,"groundLampCount");
 lampsLoc=GetShaderLocation(floorShader,"groundLamps[0]");
 receiverPassLoc=GetShaderLocation(floorShader,"lanternReceiverPass");
 receiverBaseLoc=GetShaderLocation(floorShader,"receiverBase");
 const int poleLoc=GetShaderLocation(floorShader,"lanternPole");
 const int heightLoc=GetShaderLocation(floorShader,"lanternHeight");
 detailLoc=GetShaderLocation(floorShader,"peat");waterLoc=GetShaderLocation(floorShader,"waterDetail");
 peatReliefLoc=GetShaderLocation(floorShader,"peatRelief");
 roadLoc=GetShaderLocation(floorShader,"roadDetail");
 breakerLoc=GetShaderLocation(floorShader,"shoreBreaker[0]");
 int sizeLoc=GetShaderLocation(floorShader,"mapSize");
 const int mistColorLoc=GetShaderLocation(floorShader,"mistColor");
 floorReady=originLoc>=0&&motionLoc>=0&&mistLoc>=0&&mistBanksLoc>=0&&mistColorLoc>=0&&detailLoc>=0&&
            waterLoc>=0&&roadLoc>=0&&breakerLoc>=0&&sizeLoc>=0&&lampCountLoc>=0&&lampsLoc>=0&&poleLoc>=0&&land.id&&peat.id;
 if(!floorReady)return;
 float worldSize=MapSize;SetShaderValue(floorShader,sizeLoc,&worldSize,SHADER_UNIFORM_FLOAT);
 SetShaderValue(floorShader,mistColorLoc,&MistColor,SHADER_UNIFORM_VEC3);
 const float poleDistance=std::hypot(LanternPoleOffset.x,LanternPoleOffset.y);
 const Vector3 pole{LanternPoleOffset.x/poleDistance,LanternPoleOffset.y/poleDistance,poleDistance};
 SetShaderValue(floorShader,poleLoc,&pole,SHADER_UNIFORM_VEC3);
 constexpr float height=LanternGlassHeight/LanternLightRadius;
 if(heightLoc>=0)SetShaderValue(floorShader,heightLoc,&height,SHADER_UNIFORM_FLOAT);
 static_assert(std::size(marsh_water_data::Breaker)==31);
 SetShaderValueV(floorShader,breakerLoc,marsh_water_data::Breaker,SHADER_UNIFORM_VEC4,int(std::size(marsh_water_data::Breaker)));
 prepareNoiseLattice();
}
inline void drawContact(int id,V position,float scale){
 const Vector2 base=screen(position);
 const Rectangle dst={base.x+(ContactLeft-90)*scale,base.y+(ContactTop-208)*scale,ContactWidth*scale,ContactHeight*scale};
 if(!contacts.id||dst.x+dst.width<0||dst.x>WorldW||dst.y+dst.height<0||dst.y>WorldH)return;
 constexpr int w=ContactWidth*ContactDensity,h=ContactHeight*ContactDensity;
 DrawTexturePro(contacts,{float(id%ContactColumns*w),float(id/ContactColumns*h),w,h},dst,{},0,WHITE);
 // A broken reflection touches submerged posts and roots, at their own water depths.
 if(marsh::shore(position)>6)return;
 const auto& p=marsh_footprints::profiles[id];
 for(int i=0;i<p.count;i+=p.count>4?2:1){
  const auto& f=p.feet[i];float dx=(f.x-90)*scale,dy=(f.y-208)*scale;
  const V foot=position+V{dx/80+dy/40,dy/40-dx/80};if(marsh::shore(foot)>-.4f)continue;
  const float shimmer=.5f+.5f*std::sin(game.time*(2.f*PI/marsh_water_data::Period)+foot.x*.9f+foot.y*1.3f);
  const float rx=(f.rx+2+shimmer)*scale,ry=(.75f+.4f*shimmer)*scale;
  const float x=base.x+dx,y=base.y+dy-.25f*scale;
  const Color water{110,132,115,(unsigned char)(35+42*shimmer)};
  DrawLineEx({x-rx,y-ry*.65f},{x-.68f*rx,y+ry*.35f},.9f*scale,water);
  DrawLineEx({x-.68f*rx,y+ry*.35f},{x-.14f*rx,y+ry},.9f*scale,water);
 }
}
inline bool beginWaterDetail(int pass){
 if(!floorReady||waterfowlLoc<0)return false;
 BeginShaderMode(floorShader);
 SetShaderValue(floorShader,waterfowlLoc,&pass,SHADER_UNIFORM_INT);
 SetShaderValueTexture(floorShader,detailLoc,land);
 if(mistBanks.id)SetShaderValueTexture(floorShader,mistBanksLoc,mistBanks);
 return true;
}
inline void endWaterDetail(){
 EndShaderMode();
 const int off=0;
 SetShaderValue(floorShader,waterfowlLoc,&off,SHADER_UNIFORM_INT);
}
inline int reliefEnabled(){return peatReliefReady&&graphicsQuality.detail().waterLayers>1;}
inline void prepareGround(){
 if(!floorReady)return;
 const ground_cache::View view{screenFlat({0,0}),reliefEnabled()};
 peatLayer.update(view,floorShader,layerLoc,scrollLoc,land,[&]{
  SetShaderValue(floorShader,peatReliefLoc,&view.variant,SHADER_UNIFORM_INT);
  SetShaderValueTexture(floorShader,detailLoc,peat);
  SetShaderValueTexture(floorShader,roadLoc,roadDetail.id?roadDetail:peat);
 },true);
}
inline void ground(bool withMist=true,bool withRelief=true,bool useCache=false){
 if(!land.id)return;
 Vector2 origin=screenFlat({0,0});
 if(!floorReady){
  const float sx=40.f*(MapSize-2)/78.f,sy=20.f*(MapSize-2)/48.f;
  DrawTexturePro(mini,{0,0,float(mini.width),float(mini.height)},
   {origin.x-90*sx,origin.y+40-6*sy,180*sx,112*sy},{},0,WHITE);
  return;
 }
 SetShaderValue(floorShader,originLoc,&origin,SHADER_UNIFORM_VEC2);
 const auto motion=sampleMotion(marsh_water_data::Motion,marsh_water_data::Period,game.time);
 const auto mist=withMist&&mistBanks.id?sampleMotion(marsh_mist_data::Motion,marsh_mist_data::Period,game.time):Vector4{};
 SetShaderValue(floorShader,motionLoc,&motion,SHADER_UNIFORM_VEC4);
 SetShaderValue(floorShader,mistLoc,&mist,SHADER_UNIFORM_VEC4);
 SetShaderValue(floorShader,surfaceDetailLoc,&graphicsQuality.detail().waterLayers,SHADER_UNIFORM_INT);
 const int relief=withRelief&&reliefEnabled();
 const ground_cache::View view{origin,relief};
 const int layer=useCache&&peatLayer.matches(view)?2:0;
 if(layerLoc>=0)SetShaderValue(floorShader,layerLoc,&layer,SHADER_UNIFORM_INT);
 if(layer){
  const auto scroll=peatLayer.coordinates(view);
  SetShaderValue(floorShader,scrollLoc,&scroll,SHADER_UNIFORM_VEC3);
 }
 SetShaderValue(floorShader,peatReliefLoc,&relief,SHADER_UNIFORM_INT);
 bindGroundLamps(origin);
 BeginShaderMode(floorShader);SetShaderValueTexture(floorShader,detailLoc,peat);
 SetShaderValueTexture(floorShader,waterLoc,waterDetail.id?waterDetail:peat);
 SetShaderValueTexture(floorShader,roadLoc,layer?peatLayer.surface.texture:(roadDetail.id?roadDetail:peat));
 if(mistBanks.id)SetShaderValueTexture(floorShader,mistBanksLoc,mistBanks);
 const int lattice=mist.w>0&&noiseLattice.id&&latticeEnabledLoc>=0;
 if(lattice){
  SetShaderValue(floorShader,latticeEnabledLoc,&lattice,SHADER_UNIFORM_INT);
  rlActiveTextureSlot(NoiseSlot);rlEnableTexture(noiseLattice.id);rlActiveTextureSlot(0);
 }
 DrawTexturePro(land,{0,0,float(land.width),float(land.height)},{0,0,WorldW,WorldH},{},0,WHITE);EndShaderMode();
 if(lattice){
  rlActiveTextureSlot(NoiseSlot);rlDisableTexture();rlActiveTextureSlot(0);
  const int off=0;SetShaderValue(floorShader,latticeEnabledLoc,&off,SHADER_UNIFORM_INT);
 }
}
inline void unload(){
 if(noiseLattice.id){UnloadTexture(noiseLattice);noiseLattice={};}
 peatLayer.unload();unloadActors();for(auto tex:{land,mini,peat,waterDetail,roadDetail,mistBanks,scenery,worksites,landmarks,contacts})if(tex.id)UnloadTexture(tex);if(floorShader.id&&floorShader.id!=rlGetShaderIdDefault())UnloadShader(floorShader);floorReady=false;}
}
