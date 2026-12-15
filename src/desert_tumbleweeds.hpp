#pragma once
#include "generated/desert_tumbleweed_contact.hpp"
#include "generated/desert_tumbleweed_motion.hpp"

namespace desert_tumbleweeds {
constexpr int DrawType=19;
constexpr const char* AtlasPath="assets/media/pustynne-biegacze/biegacze.png";
constexpr V Downwind{.59f,-.807403f};
constexpr V Across{.807403f,.59f};
constexpr float Clearance=.76f;
constexpr float MinDiameter=42.f,MaxDiameter=53.f;
constexpr std::array<V,32> Crossings{{
 {13,20},{22,37},{45,22},{63,37},{82,17},{101,38},
 {127,22},{119,76},{79,83},{29,87},{25,123},{106,125},
 {31,10},{32,50},{12,64},{56,56},{61,12},{70,27},{102,12},
 {115,41},{133,58},{80,49},{96,63},{97,88},{132,109},
 {54,104},{63,76},{17,105},{48,125},{76,130},{122,133},{11,134},
}};

struct Route {
 V center;
 float halfLength,bend,passage,period,delay,diameter;
 int variant;
};

inline V path(const Route& route,float progress){
 return route.center+Downwind*(route.halfLength*(2*progress-1))
                    +Across*(route.bend*4*progress*(1-progress));
}

struct Obstacle {V center;float radius;};

inline bool pathClear(const Route& route,const std::vector<Obstacle>& obstacles){
 const auto inBounds=[](V point){
  return point.x>=MapWalkMin+.7f&&point.x<=MapWalkMax-.7f&&
         point.y>=MapWalkMin+.7f&&point.y<=MapWalkMax-.7f;
 };
 V previous=path(route,0);
 if(!inBounds(previous))return false;
 for(int i=1;i<=16;++i){
  const V next=path(route,i/16.f);
  if(!inBounds(next))return false;
  for(const auto& block:obstacles){
   const float r=block.radius;
   if(block.center.x<std::min(previous.x,next.x)-r||
      block.center.x>std::max(previous.x,next.x)+r||
      block.center.y<std::min(previous.y,next.y)-r||
      block.center.y>std::max(previous.y,next.y)+r)continue;
   if(segmentCircle(previous,next-previous,block.center,r)<=1)return false;
  }
  previous=next;
 }
 return true;
}

inline std::vector<Route> buildRoutes(const Game& world){
 std::vector<Obstacle> obstacles;
 obstacles.reserve(world.props.size()+world.chests.size()+FountainCount+1);
 for(const auto& prop:world.props)obstacles.push_back({prop.pos,propRadius(prop.type)+Clearance});
 for(const auto& chest:world.chests)if(chest.location==WorldLocation::Desert)
  obstacles.push_back({chest.pos,ChestRadius+Clearance});
 for(int k=0;k<Game::ShrineCount;k++)if(const auto* shrine=world.shrine(k))obstacles.push_back({shrine->pos,Game::ShrineRadius+Clearance});
 for(V fountain:DesertFountains)obstacles.push_back({fountain,FountainRadius+Clearance});
 obstacles.push_back({DesertOasis,2.45f+Clearance});

 std::vector<Route> routes;
 routes.reserve(Crossings.size());
 for(size_t i=0;i<Crossings.size();++i){
  // Keep the crossing near its landmark. Older scenery can occupy the
  // preferred line, so try nearby strips before shortening a crossing.
  const float bend=i%2==0?.58f:-.64f;
  const float diameter=MinDiameter+float((i*5)%int(MaxDiameter-MinDiameter+1));
  bool placed=false;
  const float along[]={0.f,1.8f,-1.8f,3.8f,-3.8f,5.45f,-5.45f};
  const float across[]={0.f,1.f,-1.f,2.f,-2.f,3.1f,-3.1f,4.2f,-4.2f,5.1f,-5.1f};
  for(float halfLength:{4.8f,3.8f,3.0f,2.45f}){
   const float passage=halfLength*(1.60f+.09f*float(i%3));
   const float period=passage+10.f+float((i*7)%11);
   for(float advance:along){
    for(float side:across){
     const V center=Crossings[i]+Across*side+Downwind*advance;
     const auto sector=[](V point){return std::pair{int(point.x/36),int(point.y/36)};};
     if(sector(center)!=sector(Crossings[i]))continue;
     Route route{center,halfLength,bend,passage,period,
                 i==0?passage*.38f:std::fmod(3.2f*float(i)+1.4f,period),
                 diameter,int(i%2)};
     if(!pathClear(route,obstacles))continue;
     routes.push_back(route);
     placed=true;
     break;
    }
    if(placed)break;
   }
   if(placed)break;
  }
 }
 return routes;
}

struct Pose {V position;float turn,lift,opacity;};

inline Pose sample(const Route& route,float elapsed){
 const float seconds=std::fmod(std::max(elapsed,0.f)+route.delay,route.period);
 if(seconds>=route.passage)return {path(route,1),0,0,0};
 const auto& gust=tumbleweed_motion::Gust;
 const int last=int(std::size(gust))-1;
 const float phase=seconds/route.passage*last;
 const int left=std::min(int(phase),last-1);
 const auto sampleChannel=[&](int channel){
  return gust[left][channel]+(gust[left+1][channel]-gust[left][channel])*(phase-left);
 };
 const float travel=sampleChannel(0);
 const V position=path(route,travel);
 const V move=position-path(route,0);
 const float advance=std::hypot((move.x-move.y)*40.f,(move.x+move.y)*20.f);
 const float turn=.81f+route.delay*.57f+advance/(route.diameter*.48f);
 return {position,turn,sampleChannel(1)*std::min(route.diameter*.16f,7.f),sampleChannel(2)};
}

inline float support(int variant,float radians){
 const auto& row=tumbleweed_contact::Depth[variant];
 const int count=int(std::size(row));
 float phase=radians*(count/(2*PI));
 phase-=std::floor(phase/count)*count;
 const int first=std::min(int(phase),count-1);
 return row[first]+(row[(first+1)%count]-row[first])*(phase-first);
}

struct Visible {
 Vector2 ground;
 Pose pose;
 float depth,scale;
 int variant;
};

inline Texture2D atlas{};
inline std::vector<Route> routes;
inline std::vector<Visible> visible;
inline const Prop* scenery=nullptr;
inline size_t propCount=0;
inline bool cached=false;
inline std::array<V,Game::ShrineCount> cachedShrines{};

inline void load(){
 atlas=LoadTexture(AtlasPath);
 if(atlas.id){
  GenTextureMipmaps(&atlas);
  SetTextureFilter(atlas,TEXTURE_FILTER_TRILINEAR);
  SetTextureWrap(atlas,TEXTURE_WRAP_CLAMP);
 }
}

inline void unload(){
 if(atlas.id)UnloadTexture(atlas);
 atlas={};
 routes.clear();
 visible.clear();
 cached=false;
}

inline void prepareVisible(){
 visible.clear();
 if(!game.inDesert()||!atlas.id){
  cached=false;
  return;
 }
 bool moved=false;
 for(int k=0;k<Game::ShrineCount;k++){
  const auto* s=game.shrine(k);
  const V at=s?s->pos:V{};
  if(distance(cachedShrines[k],at)>0){cachedShrines[k]=at;moved=true;}
 }
 if(!cached||scenery!=game.props.data()||propCount!=game.props.size()||moved){
  routes=buildRoutes(game);
  scenery=game.props.data();
  propCount=game.props.size();
  visible.reserve(routes.size());
  cached=true;
 }
 const Vector2 origin=screenFlat({0,0});
 for(const auto& route:routes){
  const Pose pose=sample(route,game.time);
  if(pose.opacity<=0)continue;
  const V p=pose.position;
  const float x=origin.x+(p.x-p.y)*40;
  const float flatY=origin.y+(p.x+p.y)*20;
  if(x<-54||x>WorldW+54||flatY<-16||flatY>WorldH+terrain_height::MaxPixels+70)continue;
  const float elevation=game.elevation(p);
  const float y=flatY-elevation*terrain_height::PixelsPerUnit;
  if(y<-16||y>WorldH+70)continue;
  visible.push_back({{x,y},pose,p.x+p.y+elevation*.8f,
                     route.diameter/tumbleweed_contact::Diameter,route.variant});
 }
}

inline Color premulTint(float opacity){
 const auto a=static_cast<unsigned char>(std::lround(255*std::clamp(opacity,0.f,1.f)));
 return {a,a,a,a};
}

inline void drawShadows(){
 if(visible.empty())return;
 BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
 const Rectangle tile{2.f*tumbleweed_contact::Cell,0,64,32};
 for(const auto& object:visible){
  const float lift=object.pose.lift;
  const float size=object.scale*tumbleweed_contact::Diameter;
  const float width=size*.93f+lift*.62f,height=size*.28f+lift*.20f;
  DrawTexturePro(atlas,tile,{object.ground.x+lift*.53f,object.ground.y+1.f,width,height},
                 {width*.5f,height*.5f},0,premulTint(object.pose.opacity*(.54f-lift*.045f)));
 }
 native_world::endBlendMode();
}

inline void appendVisible(std::vector<DrawObject>& objects){
 for(int i=0;i<int(visible.size());++i)objects.push_back({visible[i].depth,DrawType,i});
}

inline Vector2 bodyCenter(const Visible& object){
 const auto& pose=object.pose;
 return {object.ground.x,object.ground.y+.40f-pose.lift-object.scale*support(object.variant,pose.turn)};
}

inline void draw(int index){
 const auto& object=visible[index];
 const float cell=tumbleweed_contact::Cell;
 const float size=cell*object.scale;
 const Vector2 center=bodyCenter(object);
 BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
 DrawTexturePro(atlas,{object.variant*cell,0,cell,cell},{center.x,center.y,size,size},
                {size*.5f,size*.5f},object.pose.turn*RAD2DEG,premulTint(object.pose.opacity));
 native_world::endBlendMode();
}
}
