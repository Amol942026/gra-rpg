#pragma once
#include "generated/forest_squirrel_tree_data.hpp"

float treeShift(const Prop& prop,float sourceY,float time);

namespace forest_squirrels {
using forest_squirrel_tree_data::Climb;
using forest_squirrel_tree_data::ClimbSeconds;
using forest_squirrel_tree_data::Leap;
using forest_squirrel_tree_data::LeapSeconds;
using forest_squirrel_tree_data::Pose;

constexpr int DrawType=18,Views=33,Frames=24,AtlasColumns=32,Cell=64;
constexpr int AtlasW=AtlasColumns*Cell,AtlasH=((Views*Frames+AtlasColumns-1)/AtlasColumns)*Cell;
static_assert(AtlasW<=2048&&AtlasH<=2048);
constexpr Vector2 Feet{32,54};
constexpr float SpriteScale=.35f,TurnAtlasScale=2.f/3.f;
// At the largest bend the curve deviates from its 12 chords by at most
// 5.25 / (2 * 12 * 12) tiles. Keep the whole footprint outside obstacles.
constexpr float Clearance=HeroBodyRadius+.02f,LandingGap=Clearance+.03f;
constexpr const char* AtlasPath="assets/media/wiewiorki-kniei/wiewiorki.png";
inline Texture2D atlas{};

struct Run {
 Prop treeA{},treeB{};
 V start{},bend{},end{};
 float length=0,seconds=0,waitA=0,waitB=0,offset=0,scale=1;
};
constexpr int SectorSize=24,SectorsPerSide=(MapSize+SectorSize-1)/SectorSize;
constexpr int SectorCount=SectorsPerSide*SectorsPerSide;
inline V midpoint(const Run& run){return (run.treeA.pos+run.treeB.pos)*.5f;}
inline int sector(V p){return int(p.y)/SectorSize*SectorsPerSide+int(p.x)/SectorSize;}
inline V routeAnchor(const FieldSite& site){
 // The entrance is on the cliff edge. Look for its first pair of trees
 // at the bend in the trail just inside the forest.
 if(distance(site.position,ForestArrival)<.01f)
  for(const auto& trail:ForestTrails)
   if(distance(trail.a,ForestArrival)<.01f)return trail.b;
 return site.position;
}
inline V point(const Run& run,float u){
 const float v=1-u;
 return run.start*(v*v)+run.bend*(2*v*u)+run.end*(u*u);
}
inline V tangent(const Run& run,float u){return (run.bend-run.start)*(1-u)+(run.end-run.bend)*u;}
inline float period(const Run& run){return run.seconds*2+run.waitA+run.waitB;}

struct Obstacle{V center;float radius;};
inline bool pathClear(const Run& run,const std::vector<Obstacle>& obstacles){
 // The whole curve stays inside the bounds of its control points.
 for(V p:{run.start,run.bend,run.end})
  if(p.x<MapWalkMin||p.y<MapWalkMin||p.x>MapWalkMax||p.y>MapWalkMax)return false;
 V previous=run.start;
 for(int i=1;i<=12;++i){
  const V next=point(run,i/12.f);
  for(const auto& block:obstacles){
   const float r=block.radius+Clearance;
   if(block.center.x<std::min(previous.x,next.x)-r||block.center.x>std::max(previous.x,next.x)+r||
      block.center.y<std::min(previous.y,next.y)-r||block.center.y>std::max(previous.y,next.y)+r)continue;
   if(segmentCircle(previous,next-previous,block.center,r)<=1.f)return false;
  }
  previous=next;
 }
 return true;
}

inline std::vector<Run> makeRuns(const Game& world){
 std::vector<Run> runs;
 if(world.location!=WorldLocation::Forest)return runs;
 runs.reserve(SectorCount);
 std::array<bool,SectorCount> occupied{};
 std::vector<const Prop*> trees;
 std::vector<Obstacle> nearby;
 const auto addRunNear=[&](V center,float radius,bool stayInSector,bool sparse){
  // Only widen the search in a clearing without a usable local pair.
  const std::size_t shortlist=sparse?64:28;
  const float maxGap=sparse?28.f:7.5f,runSpacing=sparse?7.f:10.f;
  const float treeRange=radius+maxGap*.5f;
  const float obstacleRange=treeRange+2.f;
  trees.clear();nearby.clear();
  for(const auto& prop:world.props){
   if(outsideCircleBounds(prop.pos-center,obstacleRange))continue;
   nearby.push_back({prop.pos,propRadius(prop.type)});
   if(forestCanopy(prop.type)&&distance(prop.pos,center)<=treeRange)trees.push_back(&prop);
  }
  for(const auto& chest:world.chests)if(chest.location==WorldLocation::Forest&&
       !outsideCircleBounds(chest.pos-center,obstacleRange))nearby.push_back({chest.pos,ChestRadius});
  for(int kind=0;kind<Game::ShrineCount;++kind){
   const auto* shrine=world.shrine(kind);
   if(shrine&&!outsideCircleBounds(shrine->pos-center,obstacleRange))
    nearby.push_back({shrine->pos,Game::ShrineRadius});
  }
  const auto byCenter=[&](const Prop* a,const Prop* b){return distance(a->pos,center)<distance(b->pos,center);};
  if(trees.size()>shortlist){std::partial_sort(trees.begin(),trees.begin()+shortlist,trees.end(),byCenter);trees.resize(shortlist);}
  else std::stable_sort(trees.begin(),trees.end(),byCenter);
  Run best{};
  float bestScore=1000.f;
  for(std::size_t a=0;a<trees.size();++a)for(std::size_t b=a+1;b<trees.size();++b){
   const auto& first=*trees[a];
   const auto& second=*trees[b];
   const V delta=second.pos-first.pos,mid=(first.pos+second.pos)*.5f;
   const float gap=length(delta),fromCenter=distance(mid,center);
   if(gap<2.8f||gap>maxGap||fromCenter>radius)continue;
   if(stayInSector&&sector(mid)!=sector(center))continue;
   if(std::any_of(runs.begin(),runs.end(),[&](const Run& old){
       return distance(mid,midpoint(old))<runSpacing||
              distance(first.pos,old.treeA.pos)<.01f||distance(first.pos,old.treeB.pos)<.01f||
              distance(second.pos,old.treeA.pos)<.01f||distance(second.pos,old.treeB.pos)<.01f;
   }))continue;
   // Favor a clear view across a glade, with the two roots still close enough
   // to read as the start and end of the run.
   const float score=fromCenter+(sparse?.85f:.32f)*std::abs(gap-4.8f)-.15f*std::abs(delta.x-delta.y);
   if(score>=bestScore)continue;
   const V along=delta*(1.f/gap),side{-along.y,along.x};
   for(float detour:{.75f,-.75f,1.35f,-1.35f,0.f,2.4f,-2.4f,3.8f,-3.8f,5.25f,-5.25f}){
    if(!sparse&&std::abs(detour)>1.35f)break;
    const V bend=mid+side*detour;
    const V from=first.pos+normalized(bend-first.pos)*(propRadius(first.type)+LandingGap);
    const V to=second.pos+normalized(bend-second.pos)*(propRadius(second.type)+LandingGap);
    Run run{first,second,from,bend,to};
    if(!pathClear(run,nearby))continue;
    run.length=distance(from,bend)*.45f+distance(bend,to)*.45f+distance(from,to)*.55f;
    const unsigned seed=Game::hash(int(first.pos.x*10),int(second.pos.y*10));
    run.seconds=run.length/(1.85f+.008f*(seed%38));
    run.waitA=ClimbSeconds+LeapSeconds+2.35f+.052f*(seed%65);
    run.waitB=ClimbSeconds+LeapSeconds+2.80f+.049f*((seed>>8u)%71);
    run.offset=period(run)*((seed>>16u)%100)/100.f;
    run.scale=.91f+.017f*((seed>>24u)%10);
    best=run;bestScore=score;
    break;
   }
  }
  if(best.seconds>0){
   occupied[sector(midpoint(best))]=true;
   runs.push_back(best);
  }
  return best.seconds>0;
 };
 // Place some runs where players pass through, then fill the parts of the
 // forest away from named locations. The gap between routes keeps them distinct.
 for(const auto& site:FieldSites){
  if(site.realm!=WorldLocation::Forest)continue;
  const V anchor=routeAnchor(site);
  if(std::none_of(runs.begin(),runs.end(),[&](const Run& run){return distance(midpoint(run),anchor)<=9.f;})&&
     !addRunNear(anchor,12.f,false,false))
   addRunNear(anchor,12.f,false,true);
 }
 for(int i=0;i<SectorCount;++i){
  if(occupied[i])continue;
  const V center{(i%SectorsPerSide+.5f)*SectorSize,(i/SectorsPerSide+.5f)*SectorSize};
  if(!addRunNear(center,SectorSize*.71f,true,false))addRunNear(center,SectorSize*.71f,true,true);
 }
 return runs;
}

struct Squirrel{
 V position{},heading{};
 float size=1,cycle=0;
 const Prop* tree=nullptr;
 V root{};
 Pose pose=Climb.front();
};

inline float interpolate(float a,float b,float part){return a+(b-a)*part;}
template<std::size_t N>
inline Pose motionPose(const std::array<Pose,N>& frames,float phase){
 const float index=std::clamp(phase,0.f,1.f)*(N-1);
 const std::size_t first=std::min(std::size_t(index),N-2);
 const float part=index-first;
 const auto& a=frames[first];
 const auto& b=frames[first+1];
 return {interpolate(a.attach,b.attach,part),interpolate(a.height,b.height,part),
         interpolate(a.pitch,b.pitch,part),interpolate(a.stride,b.stride,part),
         interpolate(a.cover,b.cover,part),interpolate(a.opacity,b.opacity,part),
         interpolate(a.shadow,b.shadow,part)};
}

inline Squirrel visitTree(const Prop& tree,V root,V incoming,float elapsed,float stop,float scale){
 Pose pose=Climb.back();
 V heading=incoming;
 if(elapsed<ClimbSeconds)pose=motionPose(Climb,elapsed/ClimbSeconds);
 else if(elapsed>=stop-LeapSeconds){
  pose=motionPose(Leap,(elapsed-stop+LeapSeconds)/LeapSeconds);
  heading=incoming*-1.f;
 }
 return {root+(tree.pos-root)*pose.attach,heading,scale,pose.stride,&tree,root,pose};
}

inline float easeTravel(float t){
 // Integrate an eased speed ramp at either end of a steady run.
 constexpr float ramp=.21f;
 const float tail=std::min(t,1-t);
 if(tail>=ramp)return (t-ramp*.5f)/(1-ramp);
 const float u=tail/ramp;
 const float distance=ramp*u*u*u*(1-u*.5f)/(1-ramp);
 return t<.5f?distance:1-distance;
}
inline Squirrel sample(const Run& run,float time){
 float clock=std::fmod(std::max(0.f,time)+run.offset,period(run));
 if(clock<run.waitA)return visitTree(run.treeA,run.start,tangent(run,0)*-1.f,clock,run.waitA,run.scale);
 clock-=run.waitA;
 const bool back=clock>=run.seconds;
 if(back){
  clock-=run.seconds;
  if(clock<run.waitB)return visitTree(run.treeB,run.end,tangent(run,1),clock,run.waitB,run.scale);
  clock-=run.waitB;
 }
 const float t=std::clamp(clock/run.seconds,0.f,1.f);
 const float traveled=easeTravel(t);
 const float u=back?1-traveled:traveled;
 return {point(run,u),tangent(run,u)*(back?-1.f:1.f),run.scale,
         traveled*std::max(1.f,std::round(run.length/.43f))};
}

struct CanopyMask{
 Shader shader{};
 int origin=-1,texture=-1,cover=-1,bends=-1;
};
inline CanopyMask canopyMask{};

inline void loadCanopyMask(){
 // Read the same displaced alpha as the tree renderer. At the crown,
 // overlapping leaves cover the squirrel without changing its draw order.
 const auto shader=LoadShaderFromMemory(R"GLSL(#version 330
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec4 vertexColor;
uniform mat4 mvp;
out vec2 fragTexCoord;
out vec4 fragColor;
out vec2 worldPoint;
void main() {
    fragTexCoord = vertexTexCoord;
    fragColor = vertexColor;
    worldPoint = vertexPosition.xy;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)GLSL",R"GLSL(#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
in vec2 worldPoint;
out vec4 finalColor;
uniform sampler2D texture0;
uniform sampler2D treeAlpha;
uniform vec3 treeOrigin;
uniform float cover;
uniform float bends[47];
void main() {
    vec2 p = (worldPoint - treeOrigin.xy) / treeOrigin.z + vec2(90.0, 208.0);
    float row = clamp(p.y / 5.0, 0.0, 45.999);
    int step = int(row);
    p.x -= mix(bends[step], bends[step + 1], fract(row));
    vec2 uv = p / vec2(180.0, 230.0);
    float leaf = 0.0;
    if (all(greaterThanEqual(uv, vec2(0.0))) && all(lessThanEqual(uv, vec2(1.0)))) {
        leaf = texture(treeAlpha, vec2(uv.x, 1.0 - uv.y)).a;
    }
    finalColor = texture(texture0, fragTexCoord) * fragColor * (1.0 - cover * leaf);
}
)GLSL");
 if(!IsShaderValid(shader)||shader.id==rlGetShaderIdDefault())return;
 canopyMask={shader,GetShaderLocation(shader,"treeOrigin"),GetShaderLocation(shader,"treeAlpha"),
             GetShaderLocation(shader,"cover"),GetShaderLocation(shader,"bends[0]")};
}

inline void load(){
 auto image=LoadImage(AtlasPath);
 if(!image.data)return;
 if(image.width!=AtlasW||image.height!=AtlasH){UnloadImage(image);return;}
 // Associate color with coverage before the GPU filters across the fur edge.
 ImageFormat(&image,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
 ImageAlphaPremultiply(&image);
 atlas=LoadTextureFromImage(image);
 UnloadImage(image);
 if(!atlas.id)return;
 GenTextureMipmaps(&atlas);
 SetTextureFilter(atlas,TEXTURE_FILTER_TRILINEAR);SetTextureWrap(atlas,TEXTURE_WRAP_CLAMP);
 loadCanopyMask();
}
inline void unload(){
 if(atlas.id)UnloadTexture(atlas);
 if(canopyMask.shader.id)UnloadShader(canopyMask.shader);
 atlas={};canopyMask={};
}

inline Vector2 project(V p,Vector2 origin){
 const float elevation=flatGroundProjection?0.f:terrain_height::pixels(game.location,p);
 return {origin.x+(p.x-p.y)*40.f,origin.y+(p.x+p.y)*20.f-elevation};
}
inline int headingFrame(V heading){
 const float angle=std::atan2(heading.x-heading.y,heading.x+heading.y);
 return std::clamp(int(std::lround(angle*(Views-1)/PI)),1-Views,Views-1);
}
struct TrunkPath{Vector2 grip,crown;};
constexpr std::array<TrunkPath,3> Trunks{{
 {{90,172},{91,130}}, // Spruce
 {{91,169},{66,111}}, // Birch, left fork
 {{78,171},{96,128}}, // Oak
}};

inline float depthAt(V p){return p.x+p.y+game.elevation(p)*.8f;}
struct Visible{
 Squirrel animal;
 Vector2 ground{},base{};
 float depth=0,cover=0;
};
inline Visible place(Squirrel animal,Vector2 origin){
 const Vector2 ground=project(animal.position,origin);
 Visible view{animal,ground,ground,depthAt(animal.position)};
 if(!animal.tree)return view;
 const auto& tree=*animal.tree;
 const auto& path=Trunks[forest_tree_art::slot(tree.type)];
 const auto& pose=animal.pose;
 const auto drawnTree=screen(tree.pos),projectedTree=project(tree.pos,origin);
 const float size=propArtSize(tree),y=interpolate(208.f,path.crown.y,pose.height);
 const float x=y>=path.grip.y?interpolate(90.f,path.grip.x,(208.f-y)/(208.f-path.grip.y)):
                interpolate(path.grip.x,path.crown.x,(path.grip.y-y)/(path.grip.y-path.crown.y));
 view.base.x+=pose.attach*(drawnTree.x-projectedTree.x+(x-90.f+treeShift(tree,y,game.time))*size);
 view.base.y+=pose.attach*(drawnTree.y-projectedTree.y)+(y-208.f)*size;
 const float treeDepth=depthAt(tree.pos);
 // Keep the paws on the bark in front. A root approached from the far
 // side starts behind its real silhouette and emerges as the paws reach it.
 view.depth=treeDepth+.01f;
 const float turn=std::clamp(pose.attach/.65f,0.f,1.f);
 const float farSide=depthAt(animal.root)<treeDepth?1-turn*turn*(3-2*turn):0.f;
 view.cover=std::max(pose.cover,farSide);
 return view;
}

inline std::vector<Run> routes;
inline std::vector<Visible> visible;
inline const Prop* scenery=nullptr;
inline std::size_t propCount=0;
inline std::array<V,Game::ShrineCount> cachedShrines{};
inline void forgetScenery(){scenery=nullptr;propCount=0;routes.clear();visible.clear();}
inline void appendVisible(std::vector<DrawObject>& objects){
 if(game.location!=WorldLocation::Forest){if(scenery)forgetScenery();return;}
 if(!atlas.id)return;
 const bool moved=game.refreshShrinePositions(cachedShrines);
 if(scenery!=game.props.data()||propCount!=game.props.size()||moved){
  routes=makeRuns(game);
  scenery=game.props.data();propCount=game.props.size();
  visible.reserve(routes.size());
 }
 visible.clear();
 const Vector2 origin=screenFlat({0,0});
 for(const auto& route:routes){
  const auto animal=sample(route,game.time);
  if(animal.pose.opacity<=0)continue;
  const auto view=place(animal,origin);
  const auto base=view.base;
  if(base.x<-32||base.x>WorldW+32||base.y<-8||base.y>WorldH+34)continue;
  objects.push_back({view.depth,DrawType,int(visible.size())});
  visible.push_back(view);
 }
}
inline void drawSprite(const Squirrel& animal,Vector2 base,float cover=0){
 const int direction=headingFrame(animal.heading);
 const float phase=animal.cycle-std::floor(animal.cycle);
 const int frame=int(std::lround(phase*Frames))%Frames;
 const int cell=frame*Views+std::abs(direction);
 const Rectangle tile{float((cell%AtlasColumns)*Cell),float((cell/AtlasColumns)*Cell),
                      direction<0?-float(Cell):float(Cell),float(Cell)};
 const float drawScale=SpriteScale*animal.size/TurnAtlasScale;
 const float dx=animal.heading.x-animal.heading.y,dy=animal.heading.x+animal.heading.y;
 const float roll=-animal.pose.pitch*dx/std::max(.001f,std::hypot(dx,dy));
 const auto alpha=static_cast<unsigned char>(std::lround(255*animal.pose.opacity));
 const Color tint{alpha,alpha,alpha,alpha};
 BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
 const bool clipped=animal.tree&&cover>.001f&&canopyMask.shader.id;
 if(clipped){
  const auto& tree=*animal.tree;
  const Vector2 position=screen(tree.pos);
  const Vector3 origin{position.x,position.y,propArtSize(tree)};
  std::array<float,47> bends{};
  for(std::size_t row=0;row<bends.size();++row)bends[row]=treeShift(tree,row*5.f,game.time);
  BeginShaderMode(canopyMask.shader);
  SetShaderValue(canopyMask.shader,canopyMask.origin,&origin,SHADER_UNIFORM_VEC3);
  SetShaderValue(canopyMask.shader,canopyMask.cover,&cover,SHADER_UNIFORM_FLOAT);
  SetShaderValueV(canopyMask.shader,canopyMask.bends,bends.data(),SHADER_UNIFORM_FLOAT,int(bends.size()));
  // Changing blend or shader flushes Raylib's extra texture slots.
  SetShaderValueTexture(canopyMask.shader,canopyMask.texture,propArt[tree.type].texture);
 }
 DrawTexturePro(atlas,tile,{base.x,base.y,Cell*drawScale,Cell*drawScale},
                {Feet.x*drawScale,Feet.y*drawScale},roll,tint);
 if(clipped)EndShaderMode();
 native_world::endBlendMode();
}
inline void draw(int index){
 const auto& view=visible[index];
 const auto& animal=view.animal;
 const float dx=animal.heading.x-animal.heading.y,dy=animal.heading.x+animal.heading.y;
 const float stretch=std::abs(dx)/std::max(.001f,std::hypot(dx,dy));
 const float shade=animal.pose.shadow*(1.f-view.cover);
 if(shade>.01f){
  const float scale=SpriteScale*animal.size/.40f*interpolate(.68f,1.f,animal.pose.shadow);
  const float shadow=(6.1f+2.6f*stretch)*scale;
  ellipse(view.ground.x,view.ground.y+.7f*scale,shadow,2.7f*scale,Fade(Color{15,22,17,255},shade*45/255));
  ellipse(view.ground.x,view.ground.y+.5f*scale,shadow*.72f,1.65f*scale,Fade(Color{15,22,17,255},shade*60/255));
 }
 drawSprite(animal,view.base,view.cover);
}
}
