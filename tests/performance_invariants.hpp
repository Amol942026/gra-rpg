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
  // Sweeping a crowd near a cache boundary must give exactly the same
  // result as checking every fixed interaction in the original order.
  {
   float reach=.004f;
   for(const auto& e:g.enemies)reach=std::max(reach,e.radius()+.004f);
   auto sites=g.contactSites(reach);
   Game::RouteObstacles routeGrid(g,reach);
   SceneryIndex::Scope field(g.sceneryIndex,g.props);
   auto verify=[&](V at,float radius){
    for(const auto& e:g.enemies)for(V dir:{V{1,0},V{-1,0},V{0,1},V{0,-1}}){
     Enemy a=e,b=e;
     const V from=at+dir*(radius+e.radius()+.001f);
     check(sites.contains(from),"a subpixel contact must be present in the site cells");
     // The first cell may be a whole search edge away from the contact.
     const V near=from-dir*.002f;
     check(!g.clearEnemySegment(near+dir,near,e.radius(),nullptr,&routeGrid),
           "the route cannot enter a fixed site at the end of a full step");
     check(g.clearEnemySegment(from+dir,from,e.radius())==
           g.clearEnemySegment(from+dir,from,e.radius(),nullptr,&routeGrid),
           "the route index preserves clearance just outside the contact");
     a.pos=b.pos=from;
     auto d=g.constrainEnemy(a);
     auto f=g.constrainEnemy(b,&g.sceneryIndex.steps,nullptr,&sites);
     check(d==f&&a.pos.x==b.pos.x&&a.pos.y==b.pos.y,"separation near sites preserves both coordinates and clearance");
    }
   };
   if(g.inDesert())verify(DesertOasis,OasisRadius);
   if(g.hasFountains())for(auto f:g.fountains())verify(f,FountainRadius);
   for(const auto& c:g.chests)if(c.location==g.location)verify(c.pos,ChestRadius);
   for(int k=0;k<Game::ShrineCount;++k)if(const auto* s=g.shrine(k))verify(s->pos,Game::ShrineRadius);
  }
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
    const bool feet=g.walkable(from),body=g.enemyPositionClear(from,radius);
    const float shot=g.solidContact(from,to-from,radius);
    const float slide=g.footprintContact(from,to-from,radius,true).fraction;
    {
     SceneryIndex::Scope field(g.sceneryIndex,g.props);
     check(feet==g.walkable(from)&&body==g.enemyPositionClear(from,radius),"shared field grid preserves both body footprints");
     check(clear==g.clearEnemySegment(from,to,radius)&&shot==g.solidContact(from,to-from,radius)&&
           slide==g.footprintContact(from,to-from,radius,true).fraction,"shared field grid preserves first contacts, sight and floor slides");
    }
    if(clear){
     for(const auto& p:g.props)if(!g.inRidge()||p.type!=RidgeRefuge){
      const auto touches=[&](V contact,float pad){return segmentCircle(from,to-from,contact,pad+radius)<=1;};
      if(anyPropContact(p,touches))check(false,"broad phase missed part of a prop");
     }
    }
   }
  }
 }
 // Moving a single prop without resizing the container must invalidate the
 // index before the next simulation. A nested move must leave it active.
 {
  Game field;
  field.props={{{24,24},0,1}};
  field.enemies.clear();
  for(float x:{24.f,72.f,24.f}){
   field.props[0].pos.x=x;
   SceneryIndex::Scope frame(field.sceneryIndex,field.props);
   {SceneryIndex::Scope nested(field.sceneryIndex,field.props);}
   check(field.sceneryIndex.active&&field.solidContact({x-2,24},{4,0},0)<=1,
         "same-size scenery edits are visible across nested steps");
  }
  check(!field.sceneryIndex.active,"the grid cannot mask edits outside the frame");
 }
 // Compare the convex shortcut with an independent, uncached sweep.
 // Cover the posts and both banks as well as a chase beside the rails.
 {
  Game g;g.activateField(WorldLocation::Ridge);
  const V axis=normalized(ridge::BridgeB-ridge::BridgeA),left{-axis.y,axis.x};
  for(float size:{0.f,HeroBodyRadius,.66f})for(float sign:{-1.f,1.f})
   for(float gap:{-.0001f,.00005f,.012f})for(int i=-4;i<80;i++){
    const V from=ridge::BridgeA+axis*(i*.25f)+left*((ridge::DeckHalfWidth-.12f-size-gap)*sign);
    const V travel=axis*(i%3==0?.04f:.54f);
    const float exact=interiorContact(from,travel,[&](V p,float extra){
     return g.ridgeLight.structureBlocked(p,size+extra)||ridge::margin(p)<.12f+(size+extra);
    });
    check(exact==g.groundInterior(from,travel,size),"bridge shortcut preserves contact at rails and landings");
   }
  // Several pursuers line up near one rail. Only the end of
  // this segment needs the exact shoreline test.
  const V start{60.633675f,73.185837f},end{58.763932f,74.789917f};
  for(float shift:{-.05f,-.00015f,0.f,.00015f,.05f})for(bool back:{false,true}){
   const V last=end+left*shift,from=back?last:start,step=(back?start:last)-from;
   auto blocked=[&](V at,float extra){return g.ridgeLight.blocked(at,.58f+extra);};
   const float exact=interiorContact(from,step,blocked);
   check(g.groundInterior(from,step,.58f)==exact,"partial bridge sweep keeps the first contact in both directions");
  }
 }
 // Reuse a long approach only while the same seals are open. Check both
 // orders and repeat the same query after each change.
 {
  Game g;g.activateField(WorldLocation::Ridge);
  for(unsigned i=0;i<3;i++){
   const auto& wall=ridge::Barriers[i];
   V p=wall.center-wall.forward*2.f,step=wall.forward*4.f;
   for(bool open:{false,true,false}){
    g.ridgeLight={i!=0||open,i!=1||open,i!=2||open};
    const float r=.58f;
    const auto exact=interiorContact(p,step,[&](V at,float extra){return g.ridgeLight.blocked(at,r+extra);});
    check((exact>1)==open&&g.groundInterior(p,step,r)==exact&&g.groundInterior(p,step,r)==exact,
          "changing one ice seal invalidates a repeated terrain sweep");
   }
  }
  for(const auto& post:ridge::bridgePosts())for(V joint:{post.center,post.brace,post.base})
   for(float r:{0.f,.58f,.8f})for(int i=-20;i<=20;i++)for(bool front:{false,true}){
    const V at=joint+V{float(i)*.08f,float(5-i)*.063f};
    check(ridge::bridgePostBlocked(at,r,front)==(ridge::bridgePostDistance(at,r,nullptr,front)<r),
          "post bounds preserve the separating distance on uprights and braces");
   }
 }
 // Include the edges of cells, the narrow bridge and subpixel distances
 // on either side of the irregular coast. Always compare to exact geometry.
 for(int y=0;y<MapSize;++y)for(int x=0;x<MapSize;++x){
  for(V p:{V{float(x),float(y)},V{x+random(),y+random()}}){
   const float pad=random()*1.6f;
   check(marsh::deep(p,pad)==(marsh::shore(p)<pad-.55f),"dry tiles preserve the exact marsh shoreline and causeways");
   check(ridge::outsideLand(p,.12f+pad)==(ridge::margin(p)<.12f+pad),"ridge bounds preserve the exact cliff");
   const V q=p+V{random()-.5f,random()-.5f};
   const V lo{std::min(p.x,q.x),std::min(p.y,q.y)},hi{std::max(p.x,q.x),std::max(p.y,q.y)};
   bool ground=false,overlaps=false;
   for(const auto& lip:caldera_rifts::outlines){
    ground|=lip.blocks(p,pad);
    overlaps|=lip.overlaps(lo,hi,pad);
   }
   check(ground==caldera_rifts::blocked(p,pad)&&overlaps==caldera_rifts::possible(p,q,pad),
         "fissure cells preserve every branch of the exact outline and its bounds");
   const bool channel=std::abs(p.x-lavaCenter(0,p.y))<1.6f+pad||std::abs(p.x-lavaCenter(1,p.y))<1.6f+pad;
   const bool lava=channel&&p.y>=1-pad&&p.y<=MapSize-1+pad&&distance(p,VolcanoBossHome)>=7.5f-pad&&!volcanoBridge(p,pad);
   check(volcanoLava(p,pad)==lava,"lava bounds preserve both rivers and all bridge crossings");
  }
 }
}
