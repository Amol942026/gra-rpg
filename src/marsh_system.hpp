#pragma once
void refreshMarshHuts(std::vector<Prop>& scenery,const std::vector<Enemy>& residents,V visitor)const{
 const float radius=propRadius(MarshFishingHut);
 const auto isHut=[](const Prop& p){return p.type==MarshFishingHut;};
 std::vector<Prop> huts;
 huts.reserve(std::size(marsh::FishingHuts));
 for(const auto& plot:marsh::FishingHuts){
  const auto place=[&](V pos){
   const V porch=pos+marsh::HutPorch;
   const float bank=marsh::shore(pos);
   if(bank<-.55f||bank>2.3f||marsh::shore(porch)<.15f||marsh::road(pos)<3.8f||
      pos.x<MapWalkMin+radius||pos.y<MapWalkMin+radius||porch.x>MapWalkMax||porch.y>MapWalkMax||
      nearTreasure(pos,WorldLocation::Swamp,radius+ChestRadius+.4f)||
      nearTreasure(porch,WorldLocation::Swamp,ChestRadius+.3f)||distance(pos,visitor)<radius+.4f)return false;
   if(marsh::nearFountain(pos,radius+1)||marsh::nearFountain(porch,.3f))return false;
   for(const auto& p:scenery)if(!isHut(p)){
    const float gap=propRadius(p.type);
    if(distance(pos,p.pos)<radius+gap+.3f||distance(porch,p.pos)<gap+.3f)return false;
   }
   for(const auto& e:residents){
    const float gap=radius+e.radius()+.3f;
    if(distance(pos,e.pos)<gap||(e.alive&&distance(pos,e.home)<gap))return false;
   }
   huts.push_back({pos,MarshFishingHut,plot.size});
   return true;
  };
  if(place(plot.pos))continue;
  // Keep the cottage on the same shore if a saved character occupies its plot.
  bool placed=false;
  for(int ring=1;ring<=8&&!placed;ring++)for(int i=0;i<12;i++){
   const float angle=i*.52359878f;
   if(place(plot.pos+V{std::cos(angle),std::sin(angle)}*(ring*.5f))){placed=true;break;}
  }
  if(!placed)return;
 }
 // Keep the previous layout unless every shore has a free plot.
 scenery.erase(std::remove_if(scenery.begin(),scenery.end(),isHut),scenery.end());
 scenery.insert(scenery.end(),huts.begin(),huts.end());
}
void addMarshWorksites(std::vector<Prop>& scenery,const std::vector<Enemy>& residents,V visitor)const{
 static constexpr Prop plots[]={
  {{41,105.5f},MarshFishTrap,.94f},{{78.5f,82.5f},MarshFishTrap,1.02f},{{34.5f,52},MarshFishTrap,.89f},
  {{66.5f,38.5f},MarshFishTrap,1.06f},{{114,89},MarshFishTrap,.95f},{{18,122},MarshFishTrap,.91f},
  {{70.5f,123},MarshPeatCart,1.04f},{{106,105.5f},MarshPeatCart,.96f},{{67,74},MarshPeatCart,1},
  {{73.5f,27.5f},MarshPeatCart,.93f},{{35.5f,98.5f},MarshPeatCart,.98f}
 };
 for(auto plot:plots){
  const float radius=propRadius(plot.type);
  const auto clear=[&](V pos){
   const float shore=marsh::shore(pos);
   if(plot.type==MarshFishTrap?(shore<-.8f||shore>1.5f):shore<2.6f)return false;
   if(marsh::road(pos)<2.7f||nearFieldSite(WorldLocation::Swamp,pos,2.8f)||
      nearTreasure(pos,WorldLocation::Swamp,1.7f)||marsh::nearFountain(pos,radius+1)||distance(pos,visitor)<radius+.6f)return false;
   for(const auto& p:scenery)if(distance(pos,p.pos)<radius+propRadius(p.type)+.45f)return false;
   for(const auto& e:residents)if(distance(pos,e.pos)<radius+e.radius()+.35f)return false;
   return true;
  };
  // A returning traveller or patrolling enemy may occupy the original plot in an older save.
  const V anchor=plot.pos;
  for(int ring=0;ring<=5;ring++){
   bool placed=false;
   for(int i=0;i<(ring?12:1);i++){
    const float angle=i*.52359878f;
    plot.pos=anchor+V{std::cos(angle),std::sin(angle)}*(ring*.8f);
    if(clear(plot.pos)){scenery.push_back(plot);placed=true;break;}
   }
   if(placed)break;
  }
 }
}
void addMarshLandmarks(std::vector<Prop>& scenery,const std::vector<Enemy>& residents,V visitor)const{
 constexpr Prop plots[]={{marsh::CausewayLantern,MarshCausewayLantern,.98f},{marsh::MillSluice,MarshSluice,1.f}};
 for(const auto& plot:plots){
  if(std::any_of(scenery.begin(),scenery.end(),[&](const Prop& p){return p.type==plot.type;}))continue;
  const float radius=propRadius(plot.type);
  const auto fits=[&](V at){
   if(at.x<MapWalkMin+radius||at.y<MapWalkMin+radius||at.x>MapWalkMax-radius||at.y>MapWalkMax-radius)return false;
   const float road=marsh::road(at),shore=marsh::shore(at);
   if(road<2.35f+radius||nearFieldSite(WorldLocation::Swamp,at,3.f)||marsh::nearFountain(at,radius+1.f)||
      nearTreasure(at,WorldLocation::Swamp,radius+ChestRadius+.4f)||distance(at,visitor)<radius+.65f)return false;
   if(plot.type==MarshCausewayLantern){
    if(shore<1.f||road>4.5f)return false;
   }else{
    // Both piers sit on the shallow edge of the millpond.
    if(shore<-.25f||shore>1.75f||marsh::deep(at+V{-.55f,.95f})||marsh::deep(at+V{.55f,-.95f}))return false;
   }
   for(const auto& prop:scenery)if(distance(at,prop.pos)<radius+propRadius(prop.type)+.45f)return false;
   for(const auto& e:residents){
    const float gap=radius+e.radius()+.45f;
    if(distance(at,e.pos)<gap||(e.alive&&distance(at,e.home)<gap))return false;
   }
   return true;
  };
  bool placed=false;
  // Keep the landmark in its own area if a saved character occupies the preferred spot.
  for(int ring=0;ring<=10&&!placed;ring++)for(int i=0;i<(ring?12:1);i++){
   const float angle=i*.52359878f;
   const V at=plot.pos+V{std::cos(angle),std::sin(angle)}*(ring*.55f);
   if(!fits(at))continue;
   scenery.push_back({at,plot.type,plot.size});
   placed=true;
   break;
  }
 }
}
void addMarshLakeBoats(std::vector<Prop>& scenery,const std::vector<Enemy>& residents,V visitor,bool repairOnly=false)const{
 const float hullRadius=propRadius(MarshFerryBoat);
 // Saves migrated from before v45 may already have the new hull over
 // a body or a dropped stack. Use the actual footprint, including the bow.
 const auto coversLoot=[&](const Prop& boat){
  for(const auto& item:ground)if(item.location==WorldLocation::Swamp&&!item.value.empty()&&
     propBlocks(boat,item.pos,HeroBodyRadius))return true;
  for(const auto& e:residents)if(!e.alive&&propBlocks(boat,e.pos,e.radius()))return true;
  return false;
 };
 for(const auto& landing:marsh::BoatLandings){
  auto it=std::find_if(scenery.begin(),scenery.end(),[&](const Prop& p){
   return p.type==MarshFerryBoat&&marsh::belongsToLanding(p.pos,p.size,landing);
  });
  Prop* boat=it==scenery.end()?nullptr:&*it;
  if((!boat&&repairOnly)||(boat&&!coversLoot(*boat)))continue;
  const auto fits=[&](V at){
   const V bow=at+marsh::BoatBow*landing.size,stern=at+marsh::BoatStern*landing.size;
   if(marsh::road(at)<3.2f||nearFieldSite(WorldLocation::Swamp,at,2.6f)||
      nearTreasure(at,WorldLocation::Swamp,2.4f)||marsh::nearFountain(at,2.4f))return false;
   const auto hullDistance=[&](V pos){return std::min(distance(pos,at),desertSegmentDistance(pos,stern,bow));};
   if(hullDistance(visitor)<hullRadius+.65f||coversLoot({at,MarshFerryBoat,landing.size}))return false;
   for(const auto& kind:shrines){
    const auto& shrine=kind[regionIndex(WorldLocation::Swamp)];
    if(shrine.placed()&&hullDistance(shrine.pos)<hullRadius+ShrineRange)return false;
   }
   for(const auto& prop:scenery){
    if(&prop==boat)continue;
    if(hullDistance(prop.pos)<propRadius(prop.type)+hullRadius+.42f)return false;
    if(prop.type!=MarshFishingHut&&prop.type!=MarshPropStart)continue;
    // A roof or a willow on the near bank can mask a hull several tiles away.
    const V d=prop.pos-at;const float depth=(d.x+d.y)*20.f;
    const bool hut=prop.type==MarshFishingHut;
    const float size=hut?marsh::hutArtSize(prop.size):prop.size;
    if(depth>0&&depth<(hut?153.f:179.f)*size-25*landing.size&&
       std::abs((d.x-d.y)*40.f)<72*size+36*landing.size)return false;
   }
   for(const auto& e:residents)if(e.alive&&std::min(hullDistance(e.pos),hullDistance(e.home))<e.radius()+hullRadius+.3f)return false;
   return true;
  };
  // Slide along the same bank if a saved character or another prop occupies the berth.
  for(int i=0;i<=26;++i){
   const float along=((i+1)/2)*.5f*(i%2?1.f:-1.f);
   V at;
   if(marsh::mooringAt(landing,along,at)&&fits(at)){
    if(boat)boat->pos=at;
    else scenery.push_back({at,MarshFerryBoat,landing.size});
    break;
   }
  }
 }
}
void buildMarsh(){
 props.clear();enemies.clear();forage.clear();
 const auto encounter=[&](V p,int type){
  const auto& species=enemyInfo(type);
  const auto clear=[&](V point){
   if(point.x<MapWalkMin+species.radius||point.y<MapWalkMin+species.radius||point.x>MapWalkMax-species.radius||point.y>MapWalkMax-species.radius||marsh::deep(point,species.radius))return false;
   if(nearTreasure(point,WorldLocation::Swamp,species.radius+ChestRadius+.1f)||marsh::nearFountain(point,species.radius+.1f))return false;
   for(const auto& prop:props)if(propBlocks(prop,point,species.radius+.1f))return false;
   for(const auto& e:enemies)if(distance(point,e.pos)<species.radius+e.radius()+.2f)return false;
   return true;
  };
  if(!clear(p)){
   const V origin=p;bool found=false;
   for(int ring=1;ring<=4&&!found;ring++)for(int i=0;i<8;i++){
    float angle=i*.78539816f;V candidate=origin+V{std::cos(angle),std::sin(angle)}*float(ring);
    if(clear(candidate)){p=candidate;found=true;break;}
   }
   if(!found)return;
  }
  enemies.push_back(makeEnemy(4000+int(enemies.size()),type,p));
  enemies.back().patrolWait=.65f+float(enemies.size()%7)*.18f;
 };
 props.push_back({marsh::Portal,13,1});
 const auto place=[&](V p,int design,float size){
  const float bank=marsh::shore(p);
  const bool waterside=design==6;
  if(bank<(waterside?-3.f:-.55f)||nearTreasure(p,WorldLocation::Swamp)||distance(p,marsh::Arrival)<4||distance(p,marsh::Guardian)<3)return;
  if(marsh::nearFountain(p,propRadius(MarshPropStart+design)+1))return;
  for(const auto& prop:props)if(distance(p,prop.pos)<2.7f)return;
  props.push_back({p,MarshPropStart+design,size});
 };
 place(marsh::Guardian+V{.5f,-4},3,1.30f);
 place(marsh::Isle+V{3,1},7,1.17f);
 place(marsh::Ferry+V{3,1},5,1);
 place(marsh::Mill+V{2,-2},6,1.34f);
 place(marsh::Village+V{2,5},5,1.08f);
 place(marsh::Peat+V{2,-3},7,.96f);place(marsh::Reedbed+V{3,-3},5,.94f);
 place(marsh::Arrival+V{5,1},7,.85f);
 place(marsh::Arrival+V{1,-5},0,1.28f);place(marsh::Arrival+V{-2,-4},1,1.02f);
 for(int y=4;y<MapSize-3;y+=4)for(int x=4;x<MapSize-3;x+=4){
  unsigned seed=hash(x+347,y+491);V p{x+.02f*(seed%139),y+.02f*((seed/139)%137)};
  float bank=marsh::naturalShore(p),road=marsh::road(p);
  if(bank<-.55f||road<2.1f||nearFieldSite(WorldLocation::Swamp,p,2.8f))continue;
  if(bank<2.5f||seed%7==0)place(p,1,.61f+.07f*(seed%6));
  else if(seed%5==0)place(p,0,1.04f+.08f*(seed%5));
 }
 refreshMarshHuts(props,enemies,marsh::Arrival);
 for(int y=9;y<MapSize-5;y+=13)for(int x=8;x<MapSize-5;x+=13){
  unsigned seed=hash(x,y+835);V p{x+float(seed%5),y+float((seed/7)%5)};
  // Keep the new crossings free and preserve the original spawn sequence.
  if(distance(p,marsh::Arrival)<9||distance(p,marsh::Guardian)<7||marsh::naturalShore(p)<.45f)continue;
  if(nearTreasure(p,WorldLocation::Swamp,2)||std::any_of(props.begin(),props.end(),[&](const Prop& prop){return distance(prop.pos,p)<2.1f;}))continue;
  encounter(p,PeatToad+int(seed%3));
 }
 encounter(marsh::Ferry+V{3,-2},PeatToad);encounter(marsh::Village+V{2,-1},MarshLeech);
 encounter(marsh::Isle+V{-2,1},MarshLight);encounter(marsh::Guardian,BellKeeper);
 addMarshWorksites(props,enemies,marsh::Arrival);
 addMarshLandmarks(props,enemies,marsh::Arrival);
 addMarshLakeBoats(props,enemies,marsh::Arrival);
 marshCreated=true;
 restoreFieldPassages(WorldLocation::Swamp);
}
bool canTravelMarsh()const{return mageReachable()&&recoveredDawnPart(2);}
bool travelToMarsh(){
 if(!canTravelMarsh()||!activateField(WorldLocation::Swamp))return false;
 resetFieldArrival(marsh::Arrival);sound(Cue::TeleportArrival,player);
 say("Mokradła Cichych Dzwonów. Grobla prowadzi przez zatopioną osadę do dzwonnicy.");return true;
}
bool useMarshPortal(){
 if(!inMarsh()||!portalReachable(marsh::Portal))return false;
 enterMageTower();sound(Cue::TeleportArrival,player);dawnQuest=DawnQuest::AtTower;return true;
}
