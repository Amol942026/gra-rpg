#pragma once

void marshBerthSaveTests(){
 // Before the lake boats were moored here, this bank was walkable.
 // Migrating the marsh must leave both a stack and a corpse accessible.
 saves::Snapshot base;
 auto& field=base.game;
 field.activateField(WorldLocation::Swamp);
 auto& props=field.props;
 const auto current=props;
 auto boat=[](const Prop& p){return p.type==MarshFerryBoat;};
 props.erase(std::remove_if(props.begin(),props.end(),boat),props.end());
 props.insert(props.end(),{{{43,103},MarshFerryBoat,1.10f},{{104,103},MarshFerryBoat,.95f},{{69,79},MarshFerryBoat,1.02f}});
 for(int version:{43,44,saves::CurrentVersion})for(bool body:{false,true})for(auto realm:{WorldLocation::Swamp,WorldLocation::Forest,WorldLocation::MageTower}){
  auto old=base;
  auto& g=old.game;
  if(version==44)g.props.insert(g.props.end(),{{{60.567f,56.75f},MarshFerryBoat,1.04f},{{118.75f,82.433f},MarshFerryBoat,1.10f},{{28.5f,96.5f},MarshFerryBoat,.98f}});
  const V at=body?V{60.5f,60.5f}:V{60.25f,60.25f};
  g.player=at;
  int id;
  if(body){
   auto leech=std::find_if(g.enemies.begin(),g.enemies.end(),[](const Enemy& e){return e.type==MarshLeech;});
   check(leech!=g.enemies.end()&&g.enemyPositionClear(at,leech->radius(),0),"the leech fits on the original bank");
   id=leech->id;
   g.level=10;leech->pos=at;g.hit(*leech,100000);g.settleEnemyDeaths();
  }else{
   check(g.drop({Place::Bag,0},at),"the original bank accepts a stack");
   id=g.ground.front().id;
  }
  // The earlier migration could be saved again with a boat on top of the loot.
  if(version==saves::CurrentVersion)g.props=current;
  g.player=marsh::Arrival;
  if(realm==WorldLocation::Forest){g.activateField(realm);g.player=ForestArrival;}
  if(realm==WorldLocation::MageTower)g.enterMageTower();
  auto migrated=version==saves::CurrentVersion?saves::decode(saves::encode(old)):saves::decode(envelope(old,version));
  auto& m=migrated.game;
  check(m.location==realm&&m.activateField(WorldLocation::Swamp),"active and stored wetlands resume after migration");
  m.player=at;
  check(m.walkable(at)&&size_t(std::count_if(m.props.begin(),m.props.end(),boat))==std::size(marsh::BoatLandings),
        "all six boats fit without obstructing the saved loot");
  auto restored=saves::decode(saves::encode(migrated)).game;
  if(body){
   const auto* found=restored.findCorpse(id);
   check(found&&distance(found->pos,at)==0&&restored.enemyPositionClear(at,found->radius(),0)&&restored.openCorpse(id),
         "the boat leaves the whole body clear after a second load");
  }else{
   check(restored.ground.size()==1&&distance(restored.ground.front().pos,at)==0&&
         restored.transfer({Place::Ground,id},{Place::Bag,0})&&restored.bag[0].count==5,
         "the original stack remains at its location and can be collected");
  }
 }
}

void marshRootsTests(){
 saves::Snapshot scene;
 auto& g=scene.game;
 g.activateField(WorldLocation::Swamp);
 g.props.clear();g.forage.clear();g.enemies.clear();
 const V toward=normalized(V{1,.32f});
 V boss{};
 bool found=false;
 for(int y=-12;y<=12&&!found;y++)for(int x=-12;x<=12&&!found;x++){
  const V at=marsh::Guardian+V{float(x),float(y)};
  const V mark=at+toward*3.35f;
  if(g.enemyPositionClear(at,enemyInfo(BellKeeper).radius)&&g.walkable(mark)&&
     g.walkable(mark+toward*1.35f)&&g.clearEnemySegment(at,mark,.05f)){
   boss=at;g.player=mark;found=true;
  }
 }
 check(found,"the roots test has dry space to cast and evade");
 g.level=100;g.hp=g.maxHp();g.mana=g.maxMana();
 g.learnedSpells=spellBit(Spell::Fireball);g.selectedSpell=Spell::Fireball;
 g.skillRanks[int(Skill::StrongCut)]=1;
 const auto health=enemyInfo(BellKeeper).health;
 g.enemies.assign(1,Enemy{989,BellKeeper,boss,boss,health,health});
 auto& caster=g.enemies.front();
 caster.abilityCd=5.f;caster.keeperRootsCd=0.f;
 const auto mark=g.player;
 check(g.prepareEnemyAbility(caster,.016f,true,distance(boss,mark))&&caster.activeAbility()==EnemyAbility::MarshRoots&&
       distance(caster.keeperRootsTarget,mark)<.001f&&caster.abilityCd>4.9f,
       "the keeper picks and marks a ground position on a separate cooldown from the bell");
 roundtrip(scene);
 auto escape=saves::decode(saves::encode(scene));
 auto dodge=escape;
 auto archer=escape;
 auto& escaped=escape.game.enemies.front();
 escape.game.player=mark+toward*1.35f;
 for(int i=0;i<60;i++)escape.game.advanceEnemyAbility(escaped,1.f/60,boss,escape.game.player,false,0);
 check(!escape.game.rootBound()&&escaped.abilityMask==1&&distance(escaped.keeperRootsTarget,mark)<.001f,
       "leaving the warning area avoids the fixed root target");
 auto& dodged=dodge.game.enemies.front();
 dodged.abilityAge=MarshRoots.windup-.015f;
 dodge.game.advanceEnemyAbility(dodged,.02f,boss,mark,true,0.f);
 check(!dodge.game.rootBound()&&dodged.abilityMask==1,"a protected roll can evade the roots at the moment they rise");

 check(g.beginMeleeHold(toward),"hero starts a hold during the warning");
 for(int i=0;i<60;i++)g.advanceEnemyAbility(caster,1.f/60,boss,mark,false,0);
 check(g.rootBound()&&!g.holdingMelee()&&caster.abilityMask==3&&
       distance(g.marshRootsAnchor,mark)<.001f,"roots catch and cancel the player's held attack");
 const float mana=g.mana;
 check(!g.attack(toward)&&!g.beginMeleeHold(toward)&&!g.spell(toward)&&
       !g.strongCut(toward)&&!g.startRoll(toward)&&g.mana==mana,"roots block melee, power attacks, spells, offensive skills and rolling");
 auto held=saves::decode(saves::encode(scene));
 check(held.game.rootBound()&&held.game.marshRootsRemaining==g.marshRootsRemaining&&
       held.game.enemies.front().keeperRootsCasting,"the captured hero and active cast survive a save and reload");
 archer.game.enemies.front().abilityAge=MarshRoots.windup-.015f;
 archer.game.equipment[0]=item(Kind::Bow);
 archer.game.bag[0]=item(Kind::Arrow,0,9);
 check(archer.game.beginBow(toward)&&archer.game.releaseBow(true),"an archer can queue a release during the warning");
 const int arrows=archer.game.ammoCount();
 archer.game.advanceEnemyAbility(archer.game.enemies.front(),.02f,boss,mark,false,0);
 check(archer.game.rootBound()&&!archer.game.bowDrawing&&!archer.game.bowReleaseQueued&&
       !archer.game.beginBow(toward)&&!archer.game.releaseBow()&&archer.game.ammoCount()==arrows,
       "roots cancel a pending shot and block a new one without consuming arrows");
 roundtrip(scene);
 caster.attack=30.f;
 for(int i=0;i<120;i++)g.update(1.f/60,toward,true,true);
 check(g.rootBound()&&distance(g.player,mark)<.001f&&g.swing==0,"movement and attack input are suppressed throughout the hold");
 for(int i=0;i<17;i++)g.update(1.f/60,{},false);
 g.move(toward*.1f);
 check(!g.rootBound()&&g.marshRootsRemaining>0&&distance(g.player,mark)>.04f&&g.attack(toward),
       "movement and attacks resume as the remaining roots sink");
 g.enterMageTower();
 check(g.marshRootsRemaining==0&&!g.enemies.front().keeperRootsCasting,"leaving the field clears the trap and pending cast");

 auto legacy=escape;
 auto& former=legacy.game.enemies.front();
 former.endAbility();former.abilityCd=0.f;former.keeperRootsCd=MarshRootsFirstDelay;
 legacy.game.player=mark;
 check(legacy.game.prepareEnemyAbility(former,.02f,true,3.35f)&&former.activeAbility()==EnemyAbility::CopperWave,
       "the keeper uses the original bell wave while the roots are recharging");
 const auto restored=saves::decode(envelope(legacy,40));
 check(restored.game.enemies.front().activeAbility()==EnemyAbility::CopperWave&&
       restored.game.enemies.front().keeperRootsCd==MarshRootsFirstDelay&&!restored.game.rootBound(),
       "version 40 resumes an existing bell wave with safe defaults for the new ability");

 saves::Snapshot dev;
 dev.game.developerSession=true;dev.game.enemies.clear();dev.game.props.clear();
 check(summonDeveloperEnemy(dev.game,BellKeeper),"the keeper is available from the built-in developer summon menu");
 auto& summoned=dev.game.enemies.back();
 summoned.keeperRootsCd=0;
 check(dev.game.prepareEnemyAbility(summoned,.02f,true,distance(dev.game.player,summoned.pos))&&
       summoned.keeperRootsCasting,"the same special works for a developer-summoned keeper outside the marsh");
 roundtrip(dev);
}

void marshLakeBoatTests(const Game& g,const std::vector<char>& reachable){
 constexpr int n=512;constexpr float cell=float(MapSize)/n;
 std::vector<int> basin(n*n,-1),area,queue;
 for(int y=0;y<n;++y)for(int x=0;x<n;++x)
  if(marsh::deep({(x+.5f)*cell,(y+.5f)*cell}))basin[y*n+x]=-2;
 for(int i=0;i<n*n;++i)if(basin[i]==-2){
  const int id=int(area.size());queue.clear();
  const auto visit=[&](int k){if(basin[k]==-2){basin[k]=id;queue.push_back(k);}};
  visit(i);
  for(size_t cursor=0;cursor<queue.size();++cursor){
   const int k=queue[cursor],x=k%n;
   if(x)visit(k-1);if(x+1<n)visit(k+1);if(k>=n)visit(k-n);if(k+n<n*n)visit(k+n);
  }
  area.push_back(int(queue.size()));
 }
 auto sorted=area;std::sort(sorted.rbegin(),sorted.rend());
 check(std::count_if(g.props.begin(),g.props.end(),[](const Prop& p){return p.type==MarshFerryBoat;})==std::size(marsh::BoatLandings),
       "all three lake boats and all three existing settlement boats have a berth");
 for(size_t rank=0;rank<std::size(marsh::BoatLandings);++rank){
  const auto& site=marsh::BoatLandings[rank];
  const auto boat=std::find_if(g.props.begin(),g.props.end(),[&](const Prop& p){return p.type==MarshFerryBoat&&marsh::belongsToLanding(p.pos,p.size,site);});
  check(boat!=g.props.end(),"each of the three lake landings contains a boat");
  const V bow=boat->pos+marsh::BoatBow*boat->size,keel=boat->pos+marsh::BoatKeel*boat->size;
  const V side{float(site.bankSide),0},gunwale=keel+side*(marsh::BoatHalfBeam*boat->size);
  const int id=basin[int(bow.y/cell)*n+int(bow.x/cell)];
  check(id>=0,"each boat floats inside a connected lake");
  if(rank<marsh::LargestLakeBoatCount)
   check(area[id]==sorted[rank],"the boat bow enters the correct one of the three largest connected lakes");
  check(std::abs(marsh::shore(gunwale)+1.1f)<.015f&&marsh::shore(keel)<-1.18f,
        "the painted side lies on the wet bank contour with the keel in water");
  bool accessible=false;
  for(int y=int(gunwale.y)-3;y<=int(gunwale.y)+3;++y)for(int x=int(gunwale.x)-3;x<=int(gunwale.x)+3;++x)
   if(distance(gunwale,{float(x),float(y)})<2.8f&&reachable[y*MapSize+x])accessible=true;
  check(accessible,"the shore-facing side can be approached on foot from the marsh arrival");
 }
}

void marshCampaignTests(){
 marshBerthSaveTests();
 saves::Snapshot session;
 auto& g=session.game;
 g.developerSession=true;g.level=DeveloperLevel;g.dawnQuest=DawnQuest::AtTower;g.collectedFragments=2;g.desertBossDead=true;
 g.enterMageTower();g.player=MagePosition;
 check(!g.canTravelMarsh()&&g.travelToVolcano(),"the fourth realm is locked before Varkhor's shard");
 auto* v=g.findEnemy(VolcanoBossId);check(v!=nullptr,"Varkhor exists");
 g.player=v->pos;g.hit(*v,10000);g.enterMageTower();g.player=MagePosition;
 check(!g.canTravelMarsh()&&g.travelToVolcano(),"defeating Varkhor alone does not open the marsh gate");
 g.player=g.findCorpse(VolcanoBossId)->pos;
 check(g.openCorpse(VolcanoBossId)&&g.quickTransfer({Place::Corpse,QuestLootSlot,VolcanoBossId})&&g.takeTowerReturn(),"collecting the third shard calls Eldrin");
 g.enterMageTower();g.finishTowerReturn();g.player=MagePosition;
 check(g.canTravelMarsh(),"Eldrin offers the marsh after the pickup");
 session.tower.beginTalk(true,3,true,false,false,g.canTravelMarsh());
 while(session.tower.phase==TowerPhase::Dialogue)session.tower.nextLine();
 check(session.tower.chooseMarsh(),"the marsh choice starts a teleport");
 for(int i=0;i<12;i++)session.tower.update(.1f);
 check(session.tower.takeDesertArrival()&&g.travelToMarsh(),"the destination is reached at the fade");
 session.tower={};
 check(distance(g.player,marsh::Arrival)<.01f&&g.walkable(g.player),"dry and traversable arrival");
 std::vector<char> seen(MapSize*MapSize);std::vector<int> queue;
 auto push=[&](int x,int y){if(x<0||y<0||x>=MapSize||y>=MapSize)return;
  int k=x+y*MapSize;if(!seen[k]&&g.walkable({float(x),float(y)})){seen[k]=1;queue.push_back(k);}};
 push(int(g.player.x),int(g.player.y));
 for(size_t i=0;i<queue.size();i++){int x=queue[i]%MapSize,y=queue[i]/MapSize;push(x+1,y);push(x-1,y);push(x,y+1);push(x,y-1);}
 marshLakeBoatTests(g,seen);
 for(const auto& site:FieldSites)if(site.realm==WorldLocation::Swamp)
  check(seen[int(site.position.x)+MapSize*int(site.position.y)],"all eight marsh sites are reachable on foot");
 for(int type:{MarshCausewayLantern,MarshSluice}){
  const auto matching=[&](const Prop& p){return p.type==type;};
  const auto prop=std::find_if(g.props.begin(),g.props.end(),matching);
  check(prop!=g.props.end()&&std::count_if(g.props.begin(),g.props.end(),matching)==1,
        "each marsh landmark is placed once");
  if(prop==g.props.end())continue;
  const V anchor=type==MarshCausewayLantern?marsh::CausewayLantern:marsh::MillSluice;
  bool accessible=false;
  for(int y=-3;y<=3;y++)for(int x=-3;x<=3;x++){
   const int tx=int(prop->pos.x+x),ty=int(prop->pos.y+y);
   if(tx>=0&&tx<MapSize&&ty>=0&&ty<MapSize)accessible|=seen[tx+MapSize*ty];
  }
  check(distance(prop->pos,anchor)<.01f&&marsh::road(prop->pos)>2.35f+propRadius(type)&&
        accessible&&!g.walkable(prop->pos),"marsh landmarks have reachable approaches outside the causeway");
  check(type==MarshCausewayLantern?marsh::shore(prop->pos)>=1.f:
        !marsh::deep(prop->pos+V{-.55f,.95f})&&!marsh::deep(prop->pos+V{.55f,-.95f}),
        "the lantern stands on dry ground and the sluice piers meet the shallow bank");
 }
 for(auto& chest:g.chests)if(chest.location==WorldLocation::Swamp){
  g.player=chest.pos+V{1.6f,0};
  check(seen[int(g.player.x)+MapSize*int(g.player.y)]&&g.walkable(g.player)&&g.openChest(chest.id),
        "every marsh chest has a dry approach connected to the arrival route");
 }
 {
  auto visit=session;auto& field=visit.game;
  check(field.hasFountains(),"the fourth realm exposes its two restoration fountains");
  for(int id=0;id<FountainCount;id++){
   const V center=field.fountains()[id],approach=center+V{1.6f,0};
   const V tile{std::round(approach.x),std::round(approach.y)};
   check(seen[int(tile.x)+MapSize*int(tile.y)]&&field.walkable(approach)&&field.clearEnemySegment(tile,approach,HeroBodyRadius),
         "each marsh fountain is reachable on foot from the arrival causeway");
   check(!field.walkable(center)&&!field.enemyPositionClear(center,.4f)&&
         !field.clearEnemySegment(center-V{1.6f,0},approach,.2f),"fountain stone blocks movement and enemy pathing");
   check(std::none_of(field.props.begin(),field.props.end(),[&](const Prop& p){
    return distance(p.pos,center)<propRadius(p.type)+FountainRadius+1.f;
   }),"marsh scenery leaves clear approaches to both fountains");
   field.player=approach;field.hp=field.maxHp();field.mana=field.maxMana();
   check(!field.useFountain(id)&&!field.fountainSpent(id),"a full resource leaves the marsh fountain available");
   field.hp=17;field.mana=6;
   check(field.useNearestFountain()&&field.fountainSpent(id)&&field.fountainDraining(id)==FountainDrainDuration,
         "the nearest-source action consumes the available marsh fountain and starts the drain");
   check(id==0?(field.mana==field.maxMana()&&field.hp==17):(field.hp==field.maxHp()&&field.mana==6),
         "each marsh fountain fills exactly its own resource");
   check(!field.useFountain(id),"a marsh fountain cannot be used twice");
  }
  field.update(.05f,{},false);
  check(std::abs(field.fountainDraining(0)-.95f)<.00001f&&std::abs(field.fountainDraining(1)-.95f)<.00001f,
        "time on the marsh advances both water drain clocks");
  auto restored=saves::decode(saves::encode(visit));
  check(restored.game.marshFountainUsed==field.marshFountainUsed&&restored.game.marshFountainDrain==field.marshFountainDrain,
        "saving between use and empty preserves both exact drain phases");
  field.activateField(WorldLocation::Desert);
  check(!field.fountainSpent(0)&&!field.fountainSpent(1),"using marsh fountains does not consume any desert source");
  field.activateField(WorldLocation::Swamp);
  check(field.fountainSpent(0)&&field.fountainSpent(1),"returning to the marsh preserves each spent fountain");
 }
 check(!g.walkable(marsh::Pools[0].center),"deep water blocks foot travel");
 auto oldHutSave=session;
 const auto hut=std::find_if(g.props.begin(),g.props.end(),[](const Prop& p){return p.type==MarshFishingHut;});
 check(std::count_if(g.props.begin(),g.props.end(),[](const Prop& p){return p.type==MarshFishingHut;})==std::size(marsh::FishingHuts),
       "the marsh has seven cottages on separate shores");
 for(const auto& prop:g.props)if(prop.type==MarshFishingHut){
  const V porch=prop.pos+marsh::HutPorch;
  bool reachable=false;
  for(int y=int(porch.y);y<=int(porch.y)+1;y++)for(int x=int(porch.x);x<=int(porch.x)+1;x++)
   reachable|=seen[x+MapSize*y];
  check(reachable&&g.walkable(porch)&&marsh::shore(prop.pos)<2.3f,
        "every waterfront cottage has a dry approach connected to the arrival route");
  check(std::none_of(g.props.begin(),g.props.end(),[&](const Prop& other){
   return &prop!=&other&&other.type==MarshFishingHut&&distance(prop.pos,other.pos)<25.f;
  }),"the cottages stay separated across the map");
 }
 oldHutSave.game.player=hut->pos+V{1.4f,0};
 const auto restored=saves::decode(saves::encode(oldHutSave));
 check(restored.game.walkable(restored.game.player)&&distance(restored.game.player,oldHutSave.game.player)<4,
       "a hero saved at the old hut wall loads on nearby accessible ground");
 for(int type=MarshPropStart;type<RidgePropStart;type++)check(std::any_of(g.props.begin(),g.props.end(),[&](const Prop& p){return p.type==type;}),"every authored marsh scenery type is present");
 int counts[4]{};int boss=-1;
 for(const auto& e:g.enemies){check(marshEnemy(e.type)&&g.enemyPositionClear(e.pos,e.radius()),"marsh encounters start clear of water and props");counts[e.type-PeatToad]++;if(e.type==BellKeeper)boss=e.id;}
 check(counts[0]>=3&&counts[1]>=3&&counts[2]>=3&&counts[3]==1,"three roaming species and one guardian");
 auto loaded=saves::decode(saves::encode(session));
 check(loaded.game.inMarsh()&&loaded.game.enemies.size()==g.enemies.size()&&loaded.game.chests[6].opened,"marsh save preserves encounters and loot");
 g.player=marsh::Arrival;check(g.useMarshPortal(),"return through the arrival gate");g.player=MagePosition;
 check(g.travelToMarsh()&&g.chests[7].opened,"return trip preserves the field");
 auto* keeper=g.findEnemy(boss);check(keeper!=nullptr,"guardian survives the field swap");
 g.player=keeper->pos+V{2,0};keeper->abilityCd=0;
 check(g.prepareEnemyAbility(*keeper,.01f,true,2)&&keeper->abilityBusy(),"the bell keeper telegraphs an expanding wave");
 g.developerSession=false;
 const float hpBefore=g.hp;
 for(int i=0;i<121;i++)g.advanceEnemyAbility(*keeper,1.f/60,keeper->pos,g.player,false,0);
 check(g.hp<hpBefore,"the resonant wave hits at its expanding edge");
 g.developerSession=true;g.player=keeper->pos;
 const float finalHeading=.37f;
 keeper->animation.facingInitialized=true;
 keeper->animation.facingAngle=keeper->animation.targetAngle=finalHeading;
 keeper->animation.direction=directionAtScreenAngle(finalHeading);
 g.hit(*keeper,10000);
 check(g.marshBossDead&&g.dawnFragments()==3&&g.openCorpse(boss)&&g.quickTransfer({Place::Corpse,QuestLootSlot,boss}),"only looting the keeper awards the fourth shard");
 check(g.dawnFragments()==4&&g.takeTowerReturn(),"fourth tower return");
 const auto afterFall=saves::decode(saves::encode(session));
 const auto* body=afterFall.game.findCorpse(boss);
 check(body&&body->animation.facingInitialized&&std::abs(body->animation.facingAngle-finalHeading)<.001f,
       "a fallen marsh keeper retains an intermediate facing after loading");
 g.enterMageTower();g.finishTowerReturn();g.player=MagePosition;
 check(g.travelToMarsh()&&g.findCorpse(boss)&&g.findCorpse(boss)->loot[QuestLootSlot].empty(),"the keeper and its shard never respawn");
}
