#pragma once
// Included inside Game. Use the named areas as a distribution grid, leaving
// the center of each area clear for ordinary travel and developer starts.
void addRealmDecorations(WorldLocation realm){
 if((realm==WorldLocation::Desert&&!desertCreated)||(realm==WorldLocation::Volcano&&!volcanoCreated))return;
 auto& field=storedField(realm);
 const bool active=fieldLocation==realm;
 auto& scenery=active?props:field.props;
 const auto& inhabitants=active?enemies:field.enemies;
 const auto& plants=active?forage:field.forage;
 const int guardian=realm==WorldLocation::Forest?13:realm==WorldLocation::Desert?DesertBossId:VolcanoBossId;
 const auto boss=std::find_if(inhabitants.begin(),inhabitants.end(),[&](const Enemy& e){return e.id==guardian&&enemyBoss(e.type);});
 if(boss==inhabitants.end())return;
 const int first=realm==WorldLocation::Forest?ForestDecorationStart:realm==WorldLocation::Desert?DesertDecorationStart:VolcanoDecorationStart;
 const V arrival=realm==WorldLocation::Forest?ForestArrival:realm==WorldLocation::Desert?DesertArrival:VolcanoArrival;
 std::vector<V> sites;
 for(const auto& site:FieldSites)if(site.realm==realm)sites.push_back(site.position);
 const auto clear=[&](V p,int type){
  const float radius=propRadius(type);
  if(p.x<3.5f||p.y<3.5f||p.x>MapWalkMax-2||p.y>MapWalkMax-2||
     distance(p,arrival)<2.2f||distance(p,boss->home)<5.5f||nearTreasure(p,realm,3)||
     (location==realm&&distance(p,player)<radius+1.2f))return false;
  if(realm==WorldLocation::Forest&&forestPath(p))return false;
  if(realm==WorldLocation::Desert&&(desertPath(p)||desertWater(p,radius+.65f)||nearDesertFountain(p,3)))return false;
  if(realm==WorldLocation::Volcano){
   if(caldera_rifts::blocked(p,radius+.42f)||volcanoLava(p,radius+1.4f)||nearVolcanoFountain(p,3)||volcano_roads::distanceTo(p)<2.65f+radius)return false;
   for(size_t i=0;i<VolcanoBridges.size();i++){
    const float y=VolcanoBridges[i].y;
    if(distance(p,{lavaCenter(VolcanoBridgeRivers[i],y),y})<6.5f)return false;
   }
  }
  for(V site:sites)if(distance(p,site)<2.25f)return false;
  for(const auto& old:scenery)if(distance(p,old.pos)<(old.type>=ForestDecorationStart?4.f:1.75f)+radius)return false;
  for(const auto& enemy:inhabitants)if(distance(p,enemy.home)<radius+enemy.radius()+.85f||
     distance(p,enemy.pos)<radius+enemy.radius()+.85f)return false;
  for(const auto& plant:plants)if(distance(p,plant.pos)<std::max(2.2f,radius+.8f))return false;
  for(const auto& drop:ground)if(drop.location==realm&&distance(p,drop.pos)<radius+1.2f)return false;
  return true;
 };
 for(size_t i=0;i<sites.size();i++)for(int group=0;group<2;group++){
  const int type=first+int((i*2+group)%DecorationsPerRealm);
  const float start=float(hash(int(i)*2+group,first)%360)*AnimationPi/180;
  for(int attempt=0;attempt<56;attempt++){
   const float angle=start+attempt*(2*AnimationPi/14);
   const float radius=3.4f+float(attempt/14)*1.2f;
   const V p=sites[i]+V{std::cos(angle),std::sin(angle)}*radius;
   if(!clear(p,type))continue;
   scenery.push_back({p,type,.86f+float(hash(int(i),type)%17)*.015f});
   break;
  }
 }
}

// Used after generating a realm and after loading its older layouts. Only
// adjust the original piece. Never put it on a saved actor or loose loot.
void restoreFieldPassages(WorldLocation realm){
 const bool desert=realm==WorldLocation::Desert;
 if(desert&&!desertCreated)return;
 if(!desert&&(realm!=WorldLocation::Swamp||!marshCreated))return;
 const bool active=fieldLocation==realm;
 auto& field=storedField(realm);
 auto& scenery=active?props:field.props;
 const auto& residents=active?enemies:field.enemies;
 const auto& plants=active?forage:field.forage;
 auto relocate=[&](Prop& old,std::initializer_list<V> choices){
  const float r=propRadius(old.type);
  for(V at:choices){
   if((location==realm&&distance(player,at)<HeroBodyRadius+r+.1f)||
      nearTreasure(at,realm,r+ChestRadius+.4f))continue;
   if(desert?(desertPath(at,r)||desertWater(at,r)||nearDesertFountain(at,r+1)):
              (marsh::deep(at,r)||marsh::nearFountain(at,r+1)))continue;
   bool clear=true;
   for(const auto& p:scenery)if(&p!=&old&&propBlocks(p,at,r+.5f))clear=false;
   for(const auto& e:residents)if(distance(at,e.pos)<r+e.radius()+.2f||distance(at,e.home)<r+e.radius()+.2f||
      (e.patrolGoalActive&&distance(at,e.patrolGoal)<r+e.radius()+.2f))clear=false;
   for(const auto& p:plants)if(distance(at,p.pos)<r+.5f)clear=false;
   for(const auto& drop:ground)if(drop.location==realm&&distance(at,drop.pos)<r+.5f)clear=false;
   for(const auto& kind:shrines){
    const auto& s=kind[regionIndex(realm)];
    if(s.placed()&&distance(s.pos,at)<ShrineRange+r+HeroBodyRadius)clear=false;
   }
   if(clear){old.pos=at;return;}
  }
 };
 if(!desert){
  // Leave the toad a turn on the dry side of the reeds.
  for(auto& p:scenery)if(p.type==MarshPropStart+1&&distance(p.pos,{78.4f,45.32f})<.001f&&std::abs(p.size-.89f)<.001f)
   relocate(p,{{79.1f,45.2f}});
  return;
 }
 // A scorpion needs room on both sides of its body to reach an archer
 // near the oasis, in the cactus groves and along the map boundary.
 struct Passage {int type;float size;V oldPos,newPos;};
 static constexpr Passage passages[]={
  {9,1.125f,{47,70},{47.4f,68.85f}},
  {9,.8f,{55,140},{55.6f,138.6f}},
  {9,.865f,{22,46},{23.2f,45.55f}},
  {11,1.06f,{69,51},{68.5f,50}},
  {11,1.06f,{51,73},{50.6f,74.55f}},
  {8,.73f,{25.59417f,94.25818f},{26.65f,94.25f}},
  {9,.865f,{63,3},{64.4f,2.4f}},
  {9,1.125f,{87,3},{87,4.15f}},
  {9,1.125f,{122,140},{120.6f,140.6f}},
  {9,1.125f,{52,140},{51.5f,138.75f}},
  {9,1.125f,{75,140},{74.5f,138.75f}},
  {9,.995f,{3,27},{4,26.25f}},
  {9,.8f,{61,38},{59.5f,37.25f}},
 };
 for(auto& p:scenery){
  if(p.type==12&&p.size==1.14f&&distance(p.pos,DesertOasis+V{3.56f,-2.61f})<.001f)
   relocate(p,{DesertOasis+OasisPalmOffset,DesertOasis+V{6.5f,-2.5f},DesertOasis+V{6.4f,3.8f},DesertOasis+V{-6.8f,2.f}});
  if(p.type==10&&p.size==1&&distance(p.pos,{46,17})<.001f)
   relocate(p,{SunObelisk,{48.5f,15.5f},{47.25f,14.75f},{49.5f,16.5f}});
  for(const auto& move:passages)if(p.type==move.type&&std::abs(p.size-move.size)<.001f&&distance(p.pos,move.oldPos)<.001f){
   relocate(p,{move.newPos});break;
  }
 }
}
