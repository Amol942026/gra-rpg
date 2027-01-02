#pragma once
#include <array>

// Shared antialiased world telegraphs. The centre of each line follows the
// combat shape. The two outer strips cover one actual framebuffer pixel.
namespace combat_markers {
inline Vector2 project(V p){return fractionalActorAnchor(p,screen(p));}
inline Vector2 normal(Vector2 a,Vector2 b){
 const float x=a.y-b.y,y=b.x-a.x,n=std::sqrt(x*x+y*y);
 return n<.0001f?Vector2{}:Vector2{x/n,y/n};
}
template<size_t N>
inline void stroke(const std::array<Vector2,N>& curve,bool loop,float width,Color tint){
 static_assert(N>=2);
 if(!tint.a||width<=0)return;
 const float pixel=1.1f/std::max(.4f,renderScale);
 const float core=.5f*std::max(0.f,width-pixel),edge=core+pixel;
 const unsigned char solid=static_cast<unsigned char>(tint.a*std::min(1.f,width/pixel));
 const unsigned char alpha[]={0,solid,solid,0};
 const float offsets[]={-edge,-core,core,edge};
 const auto section=[&](size_t i){
  const Vector2 p=curve[i];
  Vector2 a=normal(curve[(i+N-1)%N],p),b=normal(p,curve[(i+1)%N]);
  if(!loop&&i==0)a=b;
  if(!loop&&i==N-1)b=a;
  const float m=1.f/std::max(.38f,1.f+a.x*b.x+a.y*b.y);
  const Vector2 n{(a.x+b.x)*m,(a.y+b.y)*m};
  std::array<Vector2,4> v{};
  for(int j=0;j<4;++j)v[j]={p.x+n.x*offsets[j],p.y+n.y*offsets[j]};
  return v;
 };
 const auto vertex=[&](Vector2 v,int j){
  rlColor4ub(tint.r,tint.g,tint.b,alpha[j]);
  rlVertex2f(v.x,v.y);
 };
 auto a=section(0);
 rlSetTexture(0);
 rlBegin(RL_TRIANGLES);
 for(size_t i=1;i<N+size_t(loop);++i){
  auto b=section(i%N);
  for(int j=0;j<3;++j){
   if(j==1&&core==0)continue;
   vertex(a[j],j);vertex(a[j+1],j+1);vertex(b[j+1],j+1);
   vertex(a[j],j);vertex(b[j+1],j+1);vertex(b[j],j);
  }
  a=b;
 }
 rlEnd();
}
inline void strokeLine(Vector2 a,Vector2 b,float width,Color c){stroke(std::array<Vector2,2>{a,b},false,width,c);}
inline const auto& circle(){
 static const auto unit=[](){
  std::array<V,96> points{};
  for(size_t i=0;i<points.size();++i){
   const float angle=i*2.f*PI/points.size();
   points[i]={std::cos(angle),std::sin(angle)};
  }
  return points;
 }();
 return unit;
}
inline void oval(float x,float y,float rx,float ry,Color tint,float width=1.15f){
 std::array<Vector2,96> points{};
 for(size_t i=0;i<points.size();++i)points[i]={x+rx*circle()[i].x,y+ry*circle()[i].y};
 stroke(points,true,width,tint);
}
inline void ring(V center,float radius,Color tint,float width=1.15f){
 if(radius<.01f)return;
 std::array<Vector2,96> points{};
 for(size_t i=0;i<points.size();++i)points[i]=project(center+circle()[i]*radius);
 stroke(points,true,width,tint);
}
}
