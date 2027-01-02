#pragma once
// Five separate floors share local coordinates, never their dropped items.
inline constexpr int TowerFloorCount=5;
inline constexpr V TowerCenter{12,12},TowerArrival{12,14},MagePosition{12,10};
inline constexpr int MerchantFloor=2,MerchantObjectType=13,CharmerObjectType=14;
inline constexpr V CharmerPosition{11.96f,7.72f};
inline constexpr V MerchantPosition=TowerCenter;
inline constexpr V TowerStairUp{12,16.5f},TowerStairDown{14.5f,14.2f};
inline constexpr float TowerRadius=7.2f,MageTalkRange=2.7f,TowerUseRange=2.3f;
inline constexpr int TowerBalconyFloor=TowerFloorCount-1;
// Radial terrace on the observatory's east side; coordinates match the Krita
// paintings. The collision inset leaves space for the stone balustrade.
inline V towerBalconyLocal(V p){return {(p.x-p.y)*.7071067812f,(p.x+p.y-24)*.7071067812f};}
inline V towerBalconyPoint(float outward,float across=0){return {12+(outward+across)*.7071067812f,12+(across-outward)*.7071067812f};}
// The same four lamp bases as in tower_balcony_art. The clearance
// includes the hero's feet, also on the room side of the entrance.
inline constexpr float TowerPostRadius=.64f;
inline constexpr float TowerPostX=249.f,TowerPostY=62.f;
inline V towerBalconyPost(int end,int side){
 return towerBalconyPoint(6.1f+end*TowerPostX/56.5685425f,side*TowerPostY/28.2842712f);
}
inline bool towerBalconyDeck(V p,float inset=0){V q=towerBalconyLocal(p);return q.x>=6.1f&&q.x<=11.12f-inset&&std::abs(q.y)<=2.12f-inset&&q.x+std::abs(q.y)<=12.6f-1.414214f*inset;}
inline constexpr int TowerStairSteps=14;
inline constexpr float TowerStairWidth=1.7f,TowerStairRun=2.6f,TowerStairRise=8.5f;
inline V towerStairBase(int direction){return direction==1?TowerStairUp:TowerStairDown;}
inline V towerStairApproach(int direction){return towerStairBase(direction)+V{direction==1?1.05f:-1.05f,direction==1?-1.f:0.f};}
// Reserve the full stride and the shoulders next to the rail caps.
inline constexpr float TowerStairPlayerRadius=.55f;
struct TowerStairFootprint {float left,right,halfWidth;};
inline TowerStairFootprint towerStairFootprint(int direction){
 // Includes the landing, post caps, coping and nosings of the cached artwork.
 return direction==1?TowerStairFootprint{-TowerStairRun-.3f,.18f,TowerStairWidth*.5f+.28f}:
                     TowerStairFootprint{-.18f,TowerStairRun+.18f,TowerStairWidth*.5f+.28f};
}
// Compare feet to the nearest part of the footprint. A single depth for
// the whole flight incorrectly draws a front post over a player at its mouth.
inline float towerStairDepth(V player,int direction){
 const auto box=towerStairFootprint(direction);
 const V base=towerStairBase(direction),q=player-base;
 return base.x+base.y+std::clamp(q.x,box.left,box.right)+std::clamp(q.y,-box.halfWidth,box.halfWidth);
}
inline bool towerStairBlocked(V p,int direction,float inset=0){
 V q=p-towerStairBase(direction);auto bounds=towerStairFootprint(direction);
 float dx=std::max({bounds.left-q.x,0.f,q.x-bounds.right}),dy=std::max(0.f,std::abs(q.y)-bounds.halfWidth);
 // A swept player's footprint stays outside every solid face and the shaft.
 const float radius=TowerStairPlayerRadius+inset;
 return dx*dx+dy*dy<=radius*radius;
}
struct TowerFloorInfo {const char* name;const char* theme;};
inline constexpr std::array<TowerFloorInfo,TowerFloorCount> TowerFloors={{{"Sala przybycia","KOMINEK / SCHRONIENIE"},{"Biblioteka","KRONIKI / WIEDZA"},{"Pracownia alchemiczna","ZIOŁA / MIKSTURY"},{"Sala pieczęci","RUNY / SERCE ŚWITU"},{"Obserwatorium","GWIAZDY / DOLINA ŚWITU"}}};
struct TowerFurniture {V pos;float radius;int type;};
inline const std::vector<TowerFurniture> TowerFurnishings={
 {{7.8f,8.2f},.65f,0},{{16.2f,7.8f},.65f,0},{{17.8f,10.2f},.65f,0},{{6.25f,11.3f},.65f,0},
 {{8.1f,11.3f},1.f,1},{{16.1f,11.7f},.75f,2},{{12,6.4f},1.f,3},{{15.4f,16.8f},.65f,4}
};
inline const std::vector<TowerFurniture>& towerFurnishings(int floor,bool visiting=false){
 if(floor==0&&visiting){
  static const auto arrival=[]{
   auto room=TowerFurnishings;
   room.push_back({CharmerPosition,.84f,CharmerObjectType});
   return room;
  }();
  return arrival;
 }
 static const std::array<std::vector<TowerFurniture>,4> upper={{{
  {{9,7.2f},1.1f,5},{{14.8f,7.5f},1.1f,5},{{17.3f,11},1.1f,5},{{12,10},.7f,6},{{8.1f,11.3f},1.f,1},{{6.25f,11.3f},.65f,0}
 },{
  {{12,10},.95f,7},{{8.1f,10},1.f,1},{{16.3f,10.5f},.9f,1},{{9,7},.8f,8},{{15,7.8f},.8f,8},{{17.8f,10.2f},.65f,0},{MerchantPosition,.9f,MerchantObjectType}
 },{
  {{9,9},.6f,9},{{15,9},.6f,9},{{15.8f,12},.6f,9},{{12,11.3f},.7f,12},{{6.25f,11.3f},.65f,0},{{17.8f,10.2f},.65f,0}
 },{
  {{12,8.5f},1.f,10},{{16,11},1.f,11},{{8.5f,10},.7f,6},{{6.25f,11.3f},.65f,0},{{17.8f,10.2f},.65f,0}
 }}};
 return floor>=1&&floor<TowerFloorCount?upper[floor-1]:TowerFurnishings;
}
inline const char* towerObjectName(int type){
 static const char* names[]={"Runiczna kolumna","Stół Eldrina","Kula skupienia","Kominek","Źródło odnowy","Regał z księgami","Otwarta kronika","Kocioł alchemiczny","Ogród ziół","Kamień pieczęci","Luneta Eldrina","Astrolabium","Serce Świtu","Miron · handlarz","Samir · zaklinacz kobr"};
 return type>=0&&type<=CharmerObjectType?names[type]:"Wyposażenie wieży";
}
inline bool towerInteractive(int type){return type==CharmerObjectType||type==MerchantObjectType||type==4||type==5||type==6||type==7||type==9||type==10||type==12;}
inline bool towerGroundClear(V p,int floor,float inset=0){
 if(floor<0||floor>=TowerFloorCount||!std::isfinite(p.x)||!std::isfinite(p.y))return false;
 bool room=distance(p,TowerCenter)<=TowerRadius-inset;V q=towerBalconyLocal(p);
 if(floor==TowerBalconyFloor){if(q.x>6.1f-inset&&std::abs(q.y)>2.12f-inset)room=false;if(!room&&!towerBalconyDeck(p,inset))return false;}
 else if(!room)return false;
 if((floor<TowerFloorCount-1&&towerStairBlocked(p,1,inset))||(floor>0&&towerStairBlocked(p,-1,inset)))return false;
 return true;
}
// The painted stone plinth runs from (-77,-18) to (+61,+23) in screen
// pixels. Its middle line is oblique to both grid axes. Overlapping discs
// give the walk, roll and point queries the same rounded, solid footprint.
template<class Visit> inline bool hearthContact(V center,Visit visit){
 // Keep at least .94 units of clearance even halfway between samples.
 // At a pitch of .208 the minimum clearance is sqrt(.95^2 - .104^2).
 for(int i=0;i<=12;++i){
  const float t=i/12.f;
  if(visit(center+V{-1.36f+2.39f*t,.035f-.70f*t},.95f))return true;
 }
 return false;
}
// Tower radii already specify the minimum distance to the hero's centre.
// The point query and a moving hero must use exactly the same footprints.
template<class Visit> inline bool anyTowerContact(int floor,Visit visit,bool visiting=false){
 if(floor==0&&visit(MagePosition,.7f))return true;
 if(floor==TowerBalconyFloor)for(int end:{0,1})for(int side:{-1,1})
  if(visit(towerBalconyPost(end,side),TowerPostRadius))return true;
 for(const auto& furniture:towerFurnishings(floor,visiting)){
  if(visit(furniture.pos,furniture.radius))return true;
  if(furniture.type==3&&hearthContact(furniture.pos,visit))return true;
 }
 return false;
}
inline bool towerWalkable(V p,int floor=0,bool visiting=false){
 return towerGroundClear(p,floor)&&!anyTowerContact(floor,[&](V at,float radius){return distance(p,at)<radius;},visiting);
}
