#pragma once
#include "generated/marsh_duck_motion.hpp"

namespace marsh_ducks {
constexpr int CellWidth=112,CellHeight=88,Views=17,Species=3;
constexpr Vector2 Anchor{56,65};
constexpr float Lengths[Species]={34.f,28.f,31.f};
constexpr const char* AtlasPath="assets/media/mokradla-kaczki/kaczki.png";
inline Texture2D atlas{};

struct SwimLane{V center,axis;float width;int count,firstSpecies;};
// One sheltered reach per lake. The groups near the landing and the fishing huts
// can be seen from walkable ground, with room for their wakes before the bank.
constexpr SwimLane Lanes[]={
 {{25.5f,92},{1.95f,-1.12f},.60f,3,0}, {{47,85},{2.35f,.90f},.64f,2,2},
 {{49.5f,50},{2.55f,-.65f},.59f,2,1}, {{93.75f,40},{1.2f,2.1f},.65f,1,0},
 {{78,91},{2.35f,-1},.60f,2,0}, {{35.25f,127.25f},{2.25f,.65f},.64f,2,1},
 {{127,59},{1.25f,2.45f},.59f,2,2}, {{17,31},{1.1f,1.9f},.65f,1,2},
 {{114,125},{2.2f,-.55f},.60f,2,0}, {{38.5f,110.25f},{1.55f,-.6f},.64f,2,1},
 {{83.25f,76.25f},{1.1f,.2f},.59f,1,2}, {{116,98},{1.8f,-1},.65f,1,1},
 {{21.25f,124.25f},{1.45f,-.58f},.60f,2,0}, {{121,27},{1.35f,1.45f},.64f,1,2},
};
static_assert(std::size(Lanes)==std::size(marsh::Pools));
constexpr int Population=[]{int total=0;for(auto lane:Lanes)total+=lane.count;return total;}();

struct Swimmer{V position;Vector2 facing;Vector4 stroke;int species;float size;};
inline float circuitPeriod(int lake){return 29.f+((lake*7)%13);}
inline Swimmer sample(int lake,int member,float time){
 const auto& lane=Lanes[lake];
 const int species=(lane.firstSpecies+member)%Species;
 const auto stroke=marsh_art::sampleMotion(marsh_duck_motion::Stroke,marsh_duck_motion::Period,
      time*(.92f+.07f*species+.013f*member)+lake*.37f+member*.61f);
 const float sign=lake%2?-1.f:1.f,period=circuitPeriod(lake);
 // Convert the stroke at its reference swimming speed into a change of time along
 // the lane. Even on the tightest turn the hull continues forward along its tangent.
 const float clock=std::fmod(time,period)+stroke.z/.55f;
 const float angle=sign*(2*PI*clock/period+lake*1.41f-member*1.32f);
 const float bend=2*angle+lake*.83f;
 const V across=V{-lane.axis.y,lane.axis.x}*lane.width;
 const V point=lane.center+lane.axis*std::cos(angle)+across*(std::sin(angle)+.10f*std::sin(bend));
 const V tangent=normalized(lane.axis*(-std::sin(angle))+across*(std::cos(angle)+.20f*std::cos(bend)))*sign;
 constexpr float invSqrt2=.70710678f;
 return {point,{(tangent.x-tangent.y)*invSqrt2,(tangent.x+tangent.y)*invSqrt2},
         stroke,species,Lengths[species]*(.98f+.013f*((lake+member)%4))};
}
inline int view(Vector2 facing){
 return std::clamp(int(std::lround(std::atan2(std::abs(facing.x),facing.y)*((Views-1)/PI))),0,Views-1);
}
inline Vector2 project(V p,Vector2 origin){return {origin.x+(p.x-p.y)*40,origin.y+(p.x+p.y)*20};}
inline void load(){
 atlas=LoadTexture(AtlasPath);
 if(atlas.id){GenTextureMipmaps(&atlas);SetTextureFilter(atlas,TEXTURE_FILTER_TRILINEAR);SetTextureWrap(atlas,TEXTURE_WRAP_CLAMP);}
}
inline void unload(){if(atlas.id)UnloadTexture(atlas);atlas={};}

struct Visible{Swimmer bird;Vector2 surface;};
inline void wake(const Visible& at){
 const auto& b=at.bird;
 const auto point=[&](float aft,float side){
  return Vector2{at.surface.x+b.size*(-aft*b.facing.x-side*b.facing.y),
                 at.surface.y+.50f*b.size*(-aft*b.facing.y+side*b.facing.x)};
 };
 // The two shallow arcs diverge from the hull and fade into the surface, aft.
 const float strength=b.stroke.w;
 for(float side:{-1.f,1.f}){
  Vector2 a=point(.15f,.145f*side),b1=point(.38f,.25f*side),c=point(.63f,.325f*side),d=point(.88f,.38f*side);
  DrawLineEx(a,b1,1.25f,Fade(Color{154,183,176,255},.56f*strength));
  DrawLineEx(b1,c,1.f,Fade(Color{153,181,176,255},.34f*strength));
  DrawLineEx(c,d,.8f,Fade(Color{145,173,171,255},.17f*strength));
 }
 DrawEllipse(int(std::round(at.surface.x)),int(std::round(at.surface.y+1)),b.size*(.21f+.12f*std::abs(b.facing.x)),
             b.size*.086f,Color{23,44,43,82});
}
inline void draw(){
 if(!atlas.id)return;
 const Vector2 origin=screenFlat({0,0});
 std::array<Visible,Population> visible;int count=0;
 for(int i=0;i<int(std::size(Lanes));++i){
  const auto center=project(Lanes[i].center,origin);
  if(center.x<-205||center.x>WorldW+205||center.y<-115||center.y>H+115)continue;
  for(int j=0;j<Lanes[i].count;++j){
   auto bird=sample(i,j,game.time);auto at=project(bird.position,origin);
   if(at.x>=-40&&at.x<=WorldW+40&&at.y>=-30&&at.y<=H+30)visible[count++]={bird,at};
  }
 }
 if(!count)return;
 std::sort(visible.begin(),visible.begin()+count,[](const Visible& a,const Visible& b){return a.surface.y<b.surface.y;});
 const bool fog=marsh_art::floorReady&&marsh_art::waterfowlLoc>=0;
 auto beginLayer=[&](int layer){
  BeginShaderMode(marsh_art::floorShader);
  SetShaderValue(marsh_art::floorShader,marsh_art::waterfowlLoc,&layer,SHADER_UNIFORM_INT);
  SetShaderValueTexture(marsh_art::floorShader,marsh_art::detailLoc,marsh_art::land);
  if(marsh_art::mistBanks.id)SetShaderValueTexture(marsh_art::floorShader,marsh_art::mistBanksLoc,marsh_art::mistBanks);
 };
 if(fog)beginLayer(1);
 for(int i=0;i<count;++i)wake(visible[i]);
 if(fog){EndShaderMode();beginLayer(2);}
 for(int i=0;i<count;++i){
  const auto& b=visible[i].bird;const auto at=visible[i].surface;
  const float scale=b.size/94.f;
  const Rectangle cell{float(view(b.facing)*CellWidth),float(b.species*CellHeight),
                       b.facing.x<0?-float(CellWidth):float(CellWidth),float(CellHeight)};
  DrawTexturePro(atlas,cell,{at.x,at.y-b.stroke.x,CellWidth*scale,CellHeight*scale},
                 {Anchor.x*scale,Anchor.y*scale},-b.stroke.y*b.facing.x,WHITE);
 }
 if(fog){
  EndShaderMode();
  const int off=0;SetShaderValue(marsh_art::floorShader,marsh_art::waterfowlLoc,&off,SHADER_UNIFORM_INT);
 }
}
}
