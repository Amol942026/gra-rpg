#pragma once
#include "generated/caldera_magma_motion.hpp"

namespace caldera_magma {
constexpr const char* AtlasPath="assets/media/kaldera-rozpryski/kule-magmy.png";
constexpr int Cell=112;
struct Vent {
 V source;
 int river;
 float period,start,seconds,loft,width,drift;
 unsigned seed;
};
struct Spray {float rise,width,opacity,heat,age;};
inline Texture2D atlas{};
inline std::vector<Vent> vents;

inline bool awayFromDeck(int river,float y){
 for(size_t i=0;i<VolcanoBridges.size();++i)
  if(VolcanoBridgeRivers[i]==river&&std::abs(VolcanoBridges[i].y-y)<VolcanoBridgeHalfDepth+1.15f)
   return false;
 return true;
}

inline std::vector<Vent> placeVents(float first,float last){
 std::vector<Vent> result;
 constexpr float stride=2.7f;
 result.reserve(int((last-first)/stride)*3);
 for(int river=0;river<2;++river){
  for(int section=0;first+section*stride<last;++section){
   const float local=first+section*stride;
   const float pressure=.52f+.28f*std::sin(local*.188f+river*1.69f)+.17f*std::cos(local*.41f-river*.86f);
   const int count=pressure>.64f?2:1;
   for(int n=0;n<count;++n){
    const unsigned seed=Game::hash(section*2+n+97,river+818);
    const float y=std::min(last-.16f,local+stride*(n==0?.14f+(seed%61)*.0065f:.66f+(seed%41)*.006f));
    if(!awayFromDeck(river,y))continue;
    const V source{lavaCenter(river,y)+(int((seed>>13)%171)-85)*.012f,y};
    const float period=3.0f+float((seed>>7)%37)*.06f-1.10f*pressure+.60f*n;
    const float lifetime=.76f+float((seed>>18)%31)*.014f;
    result.push_back({source,river,period,period*(seed%983)/983.f,lifetime,
                       70.f+float((seed>>8)%44)+16*pressure-15*n,
                       14.f+float((seed>>11)%8)+3*pressure-2.2f*n,
                       float(int((seed>>25)%61)-30)*.60f,seed});
   }
  }
 }
 return result;
}
template<size_t Count>
inline Vector4 motionAt(const float (&frames)[Count][4],float progress){
 const int last=int(Count)-1;
 const float key=progress*last;
 const int before=std::min(int(key),last-1);
 const auto channel=[&](int i){return frames[before][i]+(frames[before+1][i]-frames[before][i])*(key-before);};
 return {channel(0),channel(1),channel(2),channel(3)};
}

inline Spray sample(const Vent& vent,float time){
 const float clock=std::fmod(std::max(time,0.f)+vent.start,vent.period);
 const float age=clock/vent.seconds;
 if(age>=1)return {0,0,0,0,1};
 const auto shape=motionAt(caldera_magma_motion::Droplet,age);
 return {shape.x*vent.loft,shape.y*vent.width,shape.z,shape.w,age};
}

inline Vector4 sampleSplash(float sinceLaunch){
 using namespace caldera_magma_motion;
 if(sinceLaunch<0||sinceLaunch>=BurstSeconds)return {};
 return motionAt(SurfaceBurst,sinceLaunch/BurstSeconds);
}

inline void load(float first,float last){
 atlas=LoadTexture(AtlasPath);
 if(!atlas.id)return;
 GenTextureMipmaps(&atlas);
 SetTextureFilter(atlas,TEXTURE_FILTER_TRILINEAR);SetTextureWrap(atlas,TEXTURE_WRAP_CLAMP);
 vents=placeVents(first,last);
}
inline void unload(){if(atlas.id)UnloadTexture(atlas);atlas={};vents.clear();}

inline void pigment(int cell,Vector2 at,float size,float spin,Color tint){
 DrawTexturePro(atlas,{float(cell*Cell),0,Cell,Cell},{at.x,at.y,size,size},
                {size*.5f,size*.5f},spin,tint);
}
inline Vector2 launchPoint(const Vent& vent,Vector2 origin){
 const auto p=vent.source;
 return {origin.x+(p.x-p.y)*40,origin.y+(p.x+p.y)*20+VolcanoRiverDepth};
}

inline void drawSurfaceSplash(const Vent& vent,Vector2 base,Vector4 burst){
 if(burst.w<.015f)return;
 constexpr std::array<Vector2,7> fan={{{1,0},{.60f,.80f},{-.29f,.95f},{-.91f,.41f},
                                       {-.86f,-.51f},{-.05f,-1},{.67f,-.74f}}};
 const float rotation=float(vent.seed%360),turn=rotation*PI/180.f;
 const float cs=std::cos(turn),sn=std::sin(turn);
 const float spread=2.f+(17.f+vent.width*.38f)*burst.x;
 const float height=(9.f+vent.width*.45f)*burst.y;
 std::array<Vector2,fan.size()> rim{},peaks{};
 for(size_t i=0;i<fan.size();++i){
  const auto d=fan[i];
  const float x=d.x*cs-d.y*sn,y=d.x*sn+d.y*cs;
  const float bead=.76f+((vent.seed>>(i*4))&15)*.031f;
  rim[i]={base.x+x*spread*bead,base.y+y*spread*.46f*bead};
  peaks[i]={rim[i].x+x*height*.25f,rim[i].y-height*bead};
 }
 // A hot patch under the crown ties the splash to the moving surface.
 const float churn=(11.f+spread*.86f)*burst.z;
 const float churnHeight=churn*.44f;
 DrawTexturePro(atlas,{2*Cell,0,Cell,Cell},{base.x,base.y,churn,churnHeight},
                {churn*.5f,churnHeight*.5f},0,Fade(rgb(255,147,72),burst.w*.64f));
 const auto ember=Fade(rgb(246,92,25),burst.w*(.52f+.36f*burst.z));
 const auto gold=Fade(rgb(255,177,70),burst.w*burst.z*.96f);
 for(size_t i=0;i<rim.size();++i){
  const auto foot=rim[i],lip=rim[(i+1)%rim.size()],peak=peaks[i];
  // Short, curved pieces of the surface wave peel apart as the splash widens.
  const Vector2 curve{(foot.x+lip.x)*.5f-base.x,(foot.y+lip.y)*.5f-base.y};
  const auto point=[&](float t){
   const float bulge=t*(1-t)*.77f;
   return Vector2{foot.x+(lip.x-foot.x)*t+curve.x*bulge,foot.y+(lip.y-foot.y)*t+curve.y*bulge};
  };
  const float stop=.54f+((vent.seed>>(i*3))&7)*.043f;
  const auto wave=Fade(rgb(227,83,23),burst.w*(.26f+.62f*burst.z));
  auto last=point(.03f);
  for(int segment=1;segment<=4;++segment){
   const auto next=point(.03f+(stop-.03f)*segment*.25f);
   DrawLineEx(last,next,.60f+burst.z*(1.9f-.24f*segment),wave);
   last=next;
  }
  if(i%3!=1&&burst.z>.32f)DrawLineEx(point(.22f),point(.44f),.8f,gold);
  if(height<1.f||(i+vent.seed)%4==2)continue;
  const Vector2 root{base.x+(foot.x-base.x)*.63f,base.y+(foot.y-base.y)*.63f};
  const Vector2 bend{root.x+(peak.x-root.x)*.32f,root.y+(peak.y-root.y)*.57f};
  const Vector2 lipTip{root.x+(peak.x-root.x)*.68f,root.y+(peak.y-root.y)*.87f};
  const float width=1.25f+2.2f*burst.y;
  poly({{root.x-width,root.y},{bend.x-width*.61f,bend.y},{lipTip.x-width*.30f,lipTip.y},
        {lipTip.x+width*.27f,lipTip.y},{bend.x+width*.78f,bend.y},{root.x+width*.84f,root.y}},ember);
  poly({{lipTip.x-width*.30f,lipTip.y},peak,{lipTip.x+width*.27f,lipTip.y}},gold);
  DrawLineEx(bend,lipTip,.86f,gold);
 }
 if(height<1.6f)return;
 for(size_t i=0;i<peaks.size();i+=2){
  const auto point=peaks[i];
  const Vector2 fleck{point.x+(point.x-base.x)*.17f,point.y-(1.f+.24f*height)};
  pigment(2,fleck,3.3f+2.7f*burst.z,rotation+i*33,Fade(rgb(255,189,111),burst.w*.86f));
 }
}

inline void drawSpray(){
 if(!atlas.id)return;
 const Vector2 origin=screenFlat({0,0});
 for(const auto& vent:vents){
  if(int(vent.seed%100)>=graphicsQuality.detail().particlePercent)continue;
  const Vector2 base=launchPoint(vent,origin);
  if(base.x<-56||base.x>WorldW+56||base.y<-45||base.y>WorldH+149)continue;
  const Spray spray=sample(vent,game.time);
  drawSurfaceSplash(vent,base,sampleSplash(spray.age*vent.seconds));
  if(spray.opacity<.009f)continue;
  const float age=spray.age;
  const Vector2 ball{base.x+vent.drift*age,base.y-spray.rise};
  const float fullSize=spray.width*(112.f/92);
  const Color tint=rgb(int(168+87*spray.heat),int(135+120*spray.heat),int(116+139*spray.heat));
  pigment(int(vent.seed%3),ball,fullSize,(vent.seed%360)+age*97.f,Fade(tint,spray.opacity));
  for(int i=0;i<3;++i){
   const float spark=std::clamp((age-.18f-.08f*i)/(.74f-.08f*i),0.f,1.f);
   if(spark<=0||spark>=1.f)continue;
   const float width=std::max(2.f,6.6f-i*1.3f)*(1-.56f*spark);
   const float spread=(int((vent.seed>>(i*5))%17)-8)*2.1f;
   const Vector2 at{ball.x+(spread*(.1f+spark)),ball.y+(9+5.f*i)*spark+7*spark*spark};
   const float alpha=.68f*std::min(1.f,spark*6)*(1-spark)*spray.opacity;
   pigment(2,at,width,age*210+i*66,Fade(rgb(255,215,155),alpha));
  }
 }
}
}
