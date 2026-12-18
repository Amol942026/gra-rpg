#pragma once
#include "../src/scrolling_surface.hpp"

// Keep this independent of the GPU: mark every texel with the world pixel
// it represents. A pan must refresh exactly the newly exposed area.
void scrollingSurfaceTests(){
 scrolling_surface::Window window;
 constexpr int w=34,h=26;
 std::array<std::pair<int,int>,w*h> pixels{};
 std::mt19937 rng(95731);
 int x=-4201,y=-641;
 for(int i=0;i<1000;i++){
  if(i==460||i==870)window={}; // a different ice seal or display scale
  const int dx=i%39?int(rng()%13)-6:340,dy=i%45?int(rng()%17)-8:-261;
  const int expected=window.w?w*h-std::max(0,w-std::abs(dx))*std::max(0,h-std::abs(dy)):w*h;
  x+=dx;y+=dy;
  int area=0;
  window.move(x,y,w,h,[&](int u,int v,int width,int height,int px,int py){
   check(u>=0&&v>=0&&u+width<=w&&v+height<=h&&width>0&&height>0,"ridge update stays inside the texture");
   for(int a=0;a<width;a++)for(int b=0;b<height;b++)pixels[(v+b)*w+u+a]={px+a,py+b};
   area+=width*height;
  });
  check(area==expected&&window.contains(x,y,w,h),"ridge scroll reuses the whole overlap");
  bool same=true;
  for(int a=x;a<x+w;a++)for(int b=y;b<y+h;b++)
   same&=pixels[window.row(b)*w+window.column(a)]==std::make_pair(a,b);
  check(same,"scrolling and full ridge redraw agree across both wrap seams");
 }
}

void routeIndexTests(){
 Game g(1337151);
 std::mt19937 rng(61811);
 auto random=[&](){return float(rng()%1000000)/1000000.f;};
 for(auto location:{WorldLocation::Forest,WorldLocation::Desert,WorldLocation::Volcano,WorldLocation::Swamp,WorldLocation::Ridge}){
  g.activateField(location);
  check(!g.props.empty(),"navigation fixture has scenery in every realm");
  for(float radius:{.17f,.44f,.83f,1.31f}){
   Game::RouteObstacles grid(g,radius);
   for(int i=0;i<360;i++){
    const auto& prop=g.props[rng()%g.props.size()];
    const V from=prop.pos+V{random()*6-3,random()*6-3};
    const float step=i%7?1.f:6.f;
    const V to=from+V{(random()*2-1)*step,(random()*2-1)*step};
    check(g.enemyPositionClear(from,radius)==g.enemyPositionClear(from,radius,.003f,&grid),"return grid preserves body clearance");
    const bool clear=g.clearEnemySegment(from,to,radius);
    check(clear==g.clearEnemySegment(from,to,radius,nullptr,&grid),"route grid preserves diagonal, edge and shortcut tests");
    if(clear){
     for(const auto& p:g.props)if(!g.inRidge()||p.type!=RidgeRefuge){
      const auto touches=[&](V contact,float pad){return segmentCircle(from,to-from,contact,pad+radius)<=1;};
      if(anyPropContact(p,touches))check(false,"broad phase missed part of a prop");
     }
    }
   }
  }
 }
 // Include the edges of cells, the narrow bridge and subpixel distances
 // on either side of the irregular coast. Always compare to exact geometry.
 for(int y=0;y<MapSize;++y)for(int x=0;x<MapSize;++x){
  for(V p:{V{float(x),float(y)},V{x+random(),y+random()}}){
   const float pad=random()*1.6f;
   check(ridge::outsideLand(p,.12f+pad)==(ridge::margin(p)<.12f+pad),"ridge bounds preserve the exact cliff");
   const bool channel=std::abs(p.x-lavaCenter(0,p.y))<1.6f+pad||std::abs(p.x-lavaCenter(1,p.y))<1.6f+pad;
   const bool lava=channel&&p.y>=1-pad&&p.y<=MapSize-1+pad&&distance(p,VolcanoBossHome)>=7.5f-pad&&!volcanoBridge(p,pad);
   check(volcanoLava(p,pad)==lava,"lava bounds preserve both rivers and all bridge crossings");
  }
 }
}
