#pragma once
#include <limits>
#include "generated/tower_idle_data.hpp"

namespace tower_idle {
using tower_idle_data::Rig;
struct Pose {
 std::array<Vector2,tower_idle_data::MaxVertices> points{};
 std::array<float,4> weights{};
 float time=std::numeric_limits<float>::lowest();
};

inline const Pose& pose(const Rig& rig,float time){
 static Pose mage,trader;
 Pose& result=(&rig==&tower_idle_data::Eldrin)?mage:trader;
 if(result.time==time)return result;
 float clock=std::fmod(time,rig.period);
 if(clock<0)clock+=rig.period;
 const float frame=clock*(rig.count-1)/rig.period;
 const int index=std::min(int(frame),rig.count-2);
 for(int ch=0;ch<4;++ch){
  const int a=rig.frames[index].channel[ch],b=rig.frames[index+1].channel[ch];
  result.weights[ch]=(a+(b-a)*(frame-index))/127.f;
 }
 for(int row=0;row<rig.rows;++row)for(int col=0;col<rig.cols;++col){
  const int i=row*rig.cols+col;
  Vector2 point{float(rig.x[col]),float(rig.y[row])};
  for(int ch=0;ch<4;++ch){
   point.x+=result.weights[ch]*rig.shapes[i].xy[2*ch]*tower_idle_data::OffsetUnit;
   point.y+=result.weights[ch]*rig.shapes[i].xy[2*ch+1]*tower_idle_data::OffsetUnit;
  }
  result.points[i]=point;
 }
 result.time=time;
 return result;
}

// Use the deformed grid so unused transparent margins in the large merchant
// texture do not raise the cost of the filter. Resolve the hover outline once.
template<class Paint>
inline void drawFiltered(const Rig& rig,Texture2D texture,Rectangle target,float time,bool hover,Paint&& paint){
 const auto& skin=pose(rig,time);
 Vector2 low=skin.points[0],high=low;
 for(int i=1;i<rig.rows*rig.cols;i++){
  const auto p=skin.points[i];
  low.x=std::min(low.x,p.x);low.y=std::min(low.y,p.y);
  high.x=std::max(high.x,p.x);high.y=std::max(high.y,p.y);
 }
 const auto screenPoint=[&](Vector2 p){
  return Vector2{target.x+p.x*target.width/texture.width,target.y+p.y*target.height/texture.height};
 };
 if(!actor_art::drawWithEdgeCoverage(hover?Gold:BLANK,screenPoint(low),screenPoint(high),paint))paint();
}

inline void draw(const Rig& rig,Texture2D texture,Rectangle target,bool inverted,float time,Color tint){
 const auto& skin=pose(rig,time);
 const float du=1.f/texture.width,dv=1.f/texture.height;
 const float sx=target.width*du,sy=target.height*dv;
 rlCheckRenderBatchLimit(4*(rig.rows-1)*(rig.cols-1));
 rlSetTexture(texture.id);rlBegin(RL_QUADS);rlColor4ub(tint.r,tint.g,tint.b,tint.a);
 const auto vertex=[&](int row,int col){
  const auto p=skin.points[row*rig.cols+col];
  rlTexCoord2f(rig.x[col]*du,inverted?1.f-rig.y[row]*dv:rig.y[row]*dv);
  rlVertex2f(target.x+p.x*sx,target.y+p.y*sy);
 };
 for(int row=0;row<rig.rows-1;++row)for(int col=0;col<rig.cols-1;++col){
  vertex(row,col);vertex(row+1,col);vertex(row+1,col+1);vertex(row,col+1);
 }
 rlEnd();rlSetTexture(0);
}

// Invert the same two triangles per cell used for the art and hover outline.
inline bool sourceAt(const Rig& rig,float time,Vector2 point,Vector2& source){
 const float pad=rig.reach;
 if(point.x<rig.x[0]-pad||point.x>rig.x[rig.cols-1]+pad||
    point.y<rig.y[0]-pad||point.y>rig.y[rig.rows-1]+pad)return false;
 const auto& skin=pose(rig,time);
 for(int row=0;row<rig.rows-1;++row){
  if(point.y<rig.y[row]-pad||point.y>rig.y[row+1]+pad)continue;
  for(int col=0;col<rig.cols-1;++col){
   if(point.x<rig.x[col]-pad||point.x>rig.x[col+1]+pad)continue;
   const int i=row*rig.cols+col;
   const Vector2 a=skin.points[i],diagonal=skin.points[i+rig.cols+1];
   const float ax=point.x-a.x,ay=point.y-a.y,dx=diagonal.x-a.x,dy=diagonal.y-a.y;
   const bool lower=ax*dy-ay*dx<=0;
   const auto side=skin.points[i+(lower?rig.cols:1)];
   const float sx=side.x-a.x,sy=side.y-a.y,det=sx*dy-sy*dx;
   const float sideWeight=(ax*dy-ay*dx)/det,diagonalWeight=(sx*ay-sy*ax)/det;
   if(sideWeight<-.00001f||diagonalWeight<-.00001f||sideWeight+diagonalWeight>1.00001f)continue;
   source={rig.x[col]+(rig.x[col+1]-rig.x[col])*(diagonalWeight+(lower?0:sideWeight)),
           rig.y[row]+(rig.y[row+1]-rig.y[row])*(diagonalWeight+(lower?sideWeight:0))};
   return true;
  }
 }
 return false;
}
}
