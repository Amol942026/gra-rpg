#pragma once
#include "generated/marsh_pond_motion.hpp"

namespace marsh_pond_life {
constexpr const char* AtlasPath="assets/media/sceneria-zycie-jeziorek/lilie-i-zaba.png";
constexpr int DrawType=20,CellW=160,CellH=128,PatchesPerLake=5;
constexpr Vector2 FrogAnchor{83,92};
inline Texture2D atlas{};

struct Lily {V anchor;int lake,design;float size,angle,phase;};
inline std::vector<Lily> lilies;

inline int lakeAt(V point){
 int index=-1;
 float nearest=100;
 for(int i=0;i<int(std::size(marsh::Pools));++i){
  const auto& lake=marsh::Pools[i];
  const V offset{(point.x-lake.center.x)/lake.extent.x,(point.y-lake.center.y)/lake.extent.y};
  const float distance=(length(offset)-1)*std::min(lake.extent.x,lake.extent.y);
  if(distance<nearest){nearest=distance;index=i;}
 }
 return index;
}
inline std::vector<Lily> plantLilies(){
 std::vector<Lily> result;
 result.reserve(std::size(marsh::Pools)*PatchesPerLake);
 for(int i=0;i<int(std::size(marsh::Pools));++i){
  const auto& pond=marsh::Pools[i];
  int placed=0;
  for(int n=0;n<128&&placed<PatchesPerLake;++n){
   const float angle=i*.71f+n*2.39996323f;
   const float radius=.49f+float((n*13+i*7)%29)*.014f;
   const V p=pond.center+V{pond.extent.x*std::cos(angle),pond.extent.y*std::sin(angle)}*radius;
   const float depth=marsh::shore(p);
   if(depth>-1.67f||depth<-5.0f||lakeAt(p)!=i)continue;
   if(std::any_of(result.begin(),result.end(),[&](const Lily& old){return distance(old.anchor,p)<2.f;}))continue;
   if(std::any_of(std::begin(marsh_ducks::Lanes),std::end(marsh_ducks::Lanes),[&](const auto& lane){
    return distance(lane.center,p)<length(lane.axis)+.83f;
   }))continue;
   result.push_back({p,i,(placed+i)%3,.35f+float((n*3+i*5)%11)*.012f,
                     float(int((n*41+i*17)%47)-23)*.41f,float((n*7+i*13)%31)*.17f});
   ++placed;
  }
 }
 return result;
}

struct LeafPose {V position;float lift,tilt,flattening;};
inline LeafPose leafPose(const Lily& lily,float time,Vector4 water){
 const auto idle=marsh_art::sampleMotion(marsh_pond_motion::Lily,marsh_pond_motion::LilyPeriod,time+lily.phase);
 const V p=lily.anchor+V{.105f*idle.x+.055f*idle.y,.074f*idle.y-.053f*idle.x};
 const float x=(p.x-p.y)*40,y=(p.x+p.y)*20;
 const float wave=x*.016f+y*.047f-water.x;
 const float chop=-x*.031f+y*.083f+water.y;
 return {p,1.05f*std::sin(wave)+.36f*std::sin(chop)+.38f*idle.z,
          lily.angle+2.55f*std::cos(wave)+1.55f*idle.w,1.f+.044f*std::sin(wave)+.022f*idle.z};
}

struct Crossing {V from,bank,to;int source,destination;float period,offset;};
constexpr Crossing Passages[]={
 {{39,118.35f},{39,116},{39,113.65f},5,9,24,19.1f},
 {{30.301f,125.751f},{27.5f,125},{25.23f,124.392f},5,12,22,6.f},
 {{43.5f,57.35f},{43.5f,55},{43.5f,52.65f},1,2,27,8.7f},
 // Cross the southern tip of the raised peat bank, from open water on both sides.
 {{73.5f,42.4f},{77.1f,41.6f},{79.77f,40.392f},2,3,28,12.4f},
 {{90.051f,83.051f},{88,81},{85.949f,78.949f},4,10,26,19.5f},
 {{103.071f,91.581f},{106.5f,92.5f},{109.929f,93.419f},4,11,30,4.7f}
};
constexpr float FrogClearance=.14f;
inline bool findCrossing(const Game& world,Crossing& route){
 if(marsh::shore(route.from)>-.9f||marsh::shore(route.to)>-.9f||
    lakeAt(route.from)!=route.source||lakeAt(route.to)!=route.destination)return false;
 const V forward=normalized(route.to-route.from);
 const V side{-forward.y,forward.x};
 for(float shift:{0.f,.44f,-.44f,.83f,-.83f,1.24f,-1.24f,1.66f,-1.66f,2.1f,-2.1f}){
  for(float along:{0.f,.34f,-.34f,.78f,-.78f,1.18f,-1.18f}){
   const V candidate=route.bank+side*shift+forward*along;
   if(marsh::shore(candidate)>.40f&&world.walkable(candidate)&&
      distance(route.from,candidate)<4.4f&&distance(route.to,candidate)<4.4f&&
      world.solidContact(route.from,candidate-route.from,FrogClearance)>1.f&&
      world.solidContact(candidate,route.to-candidate,FrogClearance)>1.f){
    route.bank=candidate;
    return true;
   }
  }
 }
 return false;
}
constexpr float Emerge=.28f,FirstLeap=.65f,Pause=.23f,SecondLeap=.71f;
constexpr float SplashAt=Emerge+FirstLeap+Pause+SecondLeap;
constexpr float SplashDuration=.82f;

struct FrogPose {V position,heading;float lift,extension,pitch,opacity;};
inline FrogPose leap(V from,V to,float phase,float loft){
 const auto& values=marsh_pond_motion::Leap;
 const int last=int(std::size(values))-1;
 const float frame=std::clamp(phase,0.f,1.f)*last;
 const int first=std::min(int(frame),last-1);
 const auto at=[&](int channel){return values[first][channel]+(values[first+1][channel]-values[first][channel])*(frame-first);};
 return {from+(to-from)*at(0),to-from,loft*at(1),at(2),at(3),1.f};
}
inline FrogPose frogPose(const Crossing& route,float age){
 const V direction=route.bank-route.from;
 if(age<Emerge)return {route.from,direction,0,-.25f,0,std::clamp(age/Emerge,0.f,1.f)};
 age-=Emerge;
 if(age<FirstLeap){
  const float phase=age/FirstLeap;
  auto pose=leap(route.from,route.bank,phase,23.f);
  const float settle=terrain_height::smooth(.76f,1.f,phase);
  pose.extension=pose.extension*(1-settle)-.26f*settle;
  pose.pitch*=1-settle;
  return pose;
 }
 age-=FirstLeap;
 if(age<Pause)return {route.bank,route.to-route.bank,0,-.26f,0,1};
 age-=Pause;
 if(age<SecondLeap)return leap(route.bank,route.to,age/SecondLeap,28.f);
 const float enter=std::clamp((age-SecondLeap)/.16f,0.f,1.f);
 return {route.to,route.to-route.bank,-4*enter,.48f,11,1-enter};
}

inline std::vector<FrogPose> frogs;
inline std::array<bool,std::size(Passages)> clearBank{};
inline std::array<Crossing,std::size(Passages)> crossings{};
inline const Prop* oldScenery=nullptr;
inline size_t oldCount=0;
inline std::array<V,Game::ShrineCount> cachedShrines{};
inline bool routesReady=false;

inline void load(){
 atlas=LoadTexture(AtlasPath);
 if(atlas.id){
  GenTextureMipmaps(&atlas);
  SetTextureFilter(atlas,TEXTURE_FILTER_TRILINEAR);SetTextureWrap(atlas,TEXTURE_WRAP_CLAMP);
  lilies=plantLilies();
  frogs.reserve(std::size(Passages));
 }
}
inline void unload(){
 if(atlas.id)UnloadTexture(atlas);
 atlas={};lilies.clear();frogs.clear();routesReady=false;
}

inline void ripples(Vector2 spot,float age){
 if(age<0||age>SplashDuration)return;
 const float time=age/SplashDuration;
 const float strength=(1-time)*(1-time);
 ellipseOutline(spot.x,spot.y,3+24*time,1.3f+9*time,Fade(Color{174,196,177,255},.71f*strength));
 if(time>.21f)ellipseOutline(spot.x,spot.y,2+18*(time-.21f),1+8*(time-.21f),Fade(Color{143,179,161,255},.47f*strength));
 if(age>=.31f)return;
 for(int i=0;i<5;++i){
  const float side=float(i-2)*.49f;
  const float t=age/.31f;
  DrawEllipse(int(spot.x+side*(4+16*t)),int(spot.y-3-(15-2*std::abs(side))*4*t*(1-t)),
              1.1f,.8f,Fade(Color{169,205,186,255},.76f*(1-t)));
 }
}

inline bool onView(Vector2 at,float margin){
 return at.x>=-margin&&at.x<=WorldW+margin&&at.y>=-margin&&at.y<=WorldH+margin;
}

inline void drawSurface(){
 frogs.clear();
 if(!game.inMarsh()||!atlas.id){routesReady=false;return;}
 const bool moved=game.refreshShrinePositions(cachedShrines);
 if(!routesReady||oldScenery!=game.props.data()||oldCount!=game.props.size()||moved){
  for(size_t i=0;i<std::size(Passages);++i){
   crossings[i]=Passages[i];clearBank[i]=findCrossing(game,crossings[i]);
  }
  oldScenery=game.props.data();oldCount=game.props.size();routesReady=true;
 }
 const Vector2 origin=screenFlat({0,0});
 const auto water=marsh_art::sampleMotion(marsh_water_data::Motion,marsh_water_data::Period,game.time);
 bool shading=false,inPass=false;
 const auto begin=[&]{if(!inPass){shading=marsh_art::beginWaterDetail(1);inPass=true;}};
 for(const auto& lily:lilies){
  if(!onView(marsh_ducks::project(lily.anchor,origin),49))continue;
  const auto pose=leafPose(lily,game.time,water);
  const auto at=marsh_ducks::project(pose.position,origin);
  const float w=CellW*lily.size,h=CellH*lily.size*pose.flattening;
  begin();
  DrawTexturePro(atlas,{float(lily.design*CellW),0,CellW,CellH},{at.x,at.y-pose.lift,w,h},
                 {w*.5f,h*.5f},pose.tilt,WHITE);
 }
 for(size_t i=0;i<std::size(Passages);++i){
  const auto& route=crossings[i];
  if(!clearBank[i]||!onView(marsh_ducks::project(route.bank,origin),210))continue;
  const float age=std::fmod(game.time+route.offset,route.period);
  if(age>=SplashAt+SplashDuration)continue;
  const auto pose=frogPose(route,age);
  const auto at=marsh_ducks::project(pose.position,origin);
  begin();
  if(age>=SplashAt)ripples(marsh_ducks::project(route.to,origin),age-SplashAt);
  if(pose.opacity>.001f&&onView(at,34)){
   const float weight=std::max(0.f,pose.lift)/30.f;
   ellipse(at.x+3*weight,at.y+.8f,7+2*weight,2.4f+weight,
           Fade(Color{18,30,24,255},.44f*pose.opacity*(1-.66f*weight)));
   frogs.push_back(pose);
  }
 }
 if(shading)marsh_art::endWaterDetail();
}

inline void appendVisible(std::vector<DrawObject>& objects){
 if(!game.inMarsh())return;
 for(int i=0;i<int(frogs.size());++i){
  const auto p=frogs[i].position;
  objects.push_back({p.x+p.y,DrawType,i});
 }
}

inline void drawFrog(int index){
 const auto& pose=frogs[index];
 const auto at=marsh_ducks::project(pose.position,screenFlat({0,0}));
 const int design=pose.extension>.66f?2:pose.extension>.15f?1:0;
 const float facing=(pose.heading.x-pose.heading.y)>0?1.f:-1.f;
 const float scale=.348f;
 const float squish=1+.12f*pose.extension;
 const float width=CellW*scale,height=CellH*scale*squish;
 const bool mist=marsh_art::beginWaterDetail(3);
 DrawTexturePro(atlas,{float(design*CellW),CellH,CellW*facing,CellH},{at.x,at.y-pose.lift,width,height},
                 {scale*(facing>0?FrogAnchor.x:CellW-FrogAnchor.x),scale*squish*FrogAnchor.y},
                 pose.pitch*facing,Fade(WHITE,pose.opacity));
 if(mist)marsh_art::endWaterDetail();
}
}
