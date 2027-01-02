#pragma once
Game volcanoArena(int type=VolcanoBossType){Game g;g.activateField(WorldLocation::Volcano);g.props.clear();g.enemies.clear();g.player={16,50};float hp=enemyInfo(type).health;g.enemies.push_back({2099,type,{12,50},{12,50},hp,hp});return g;}
void calderaChasmTests(){
 Game field;field.activateField(WorldLocation::Volcano);
 // On one bank a rock used to close the route for the two largest patrols.
 // On the other the archer stands on a lip too narrow to fit the wraith.
 struct Shot{int type;V start,archer;};
 for(auto shot:{
     Shot{EmberDrakeType,{48.17717f,102.17698f},{42.63965f,98.79127f}},
     Shot{CinderhornType,{48.02335f,102.08293f},{42.63965f,98.79127f}},
     Shot{AshWraithType,{76.02882f,86.57884f},{73.01991f,88.21658f}}}){
  Game g=field;g.player=shot.archer;
  auto enemy=g.makeEnemy(2111,shot.type,shot.start);enemy.patrolWait=3;
  g.enemies={enemy};
  check(g.walkable(g.player)&&g.enemyPositionClear(enemy.pos,enemy.radius())&&!g.canSeePlayer(enemy),
        "the shot starts from a legal position across the chasm");
  check(g.quickTransfer({Place::Bag,4})&&g.beginBow(enemy.pos-g.player),"draw the bow across the ravine");
  g.bowDrawTime=BowDrawDuration;
  check(g.releaseBow(true),"fire at the resting patrol");
  bool seen=false;
  for(int step=0;step<300&&g.hp==g.maxHp();step++){
   g.update(.05f,{},false);
   const auto& pursuer=g.enemies.front();
   seen|=g.canSeePlayer(pursuer);
   check(!g.blockedGround(pursuer.pos,pursuer.radius()),"the pursuer stays on its bank or walks around the opening");
  }
  check(g.enemies.front().hp<enemy.hp&&seen&&g.hp<g.maxHp(),"a wounded patrol walks to an attack position and retaliates");
 }
 for(const auto& road:VolcanoRoads)for(size_t i=1;i<road.size();++i)
  for(int j=0;j<=32;++j)
   check(!caldera_rifts::blocked(road[i-1]+(road[i]-road[i-1])*(j/32.f),1.25f),"chasm leaves travelling room on both sides of the route");
 for(const auto& shape:caldera_rifts::outlines){
  // Find the widest solid-to-solid transect through the opening, with
  // enough room on each side for a pursuing enemy, in actual scenery.
  V start{},goal{};float longest=0;
  auto e=field.makeEnemy(2111,FireImpType,{});
  for(float y=shape.lo.y;y<=shape.hi.y;y+=.2f){
   V a{shape.lo.x-1,y},b{shape.hi.x+1,y};
   while(a.x<b.x&&!shape.blocks(a,e.radius()))a.x+=.1f;
   if(a.x>=b.x)continue;
   while(b.x>a.x&&!shape.blocks(b,e.radius()))b.x-=.1f;
   a.x-=.6f;b.x+=.6f;
   if(b.x-a.x>longest&&field.enemyPositionClear(a,e.radius())&&field.enemyPositionClear(b,e.radius())&&
      field.walkable(a)&&field.walkable(b)){start=a;goal=b;longest=b.x-a.x;}
  }
  check(longest>2&&field.heroGroundContact(start,goal-start)<=1,"a dry destination cannot tunnel across the ravine");
  e.pos=e.home=start;
  check(!field.clearEnemySegment(start,goal,e.radius()),"a pursuit cannot short-cut through a chasm");
  std::vector<V> turns;
  check(field.planLocalRoute(e,goal,.35f,turns)||field.planWideRoute(e,goal,.35f,turns),"enemy can detour around each chasm");
  V at=start;
  for(auto it=turns.rbegin();it!=turns.rend();++it){
   const auto p=*it;
   check(!field.groundStepBlocked(at,p,e.radius()),"a pursuit detour stays on basalt");
   at=p;
  }
  check(distance(at,goal)<.36f,"a detour reaches the opposite bank");
  for(int fps:{30,60,120})for(int mode=0;mode<3;++mode){
   Game g=field;g.enemies.clear();g.player=start;
   if(mode==2)check(g.startRoll({1,0}),"roll starts beside a chasm");
   for(int f=0;f<fps/2;++f){
    V old=g.player;
    g.update(1.f/fps,{1,0},false,mode==1);
    check(!g.groundStepBlocked(old,g.player,HeroBodyRadius),"walk, sprint and roll stay clear of chasms at 30/60/120 Hz");
   }
  }
 }
}
void volcanoTests(){
 calderaChasmTests();
 // At range both flanks cover the orbit, without clipping any roll
 // started at the centre or tracking the hero after the warning.
 for(int i=0;i<8;i++){
  Game field=volcanoArena();
  auto& boss=field.enemies.front();
  const V dir=rotateAbilityDirection({1,0},i*AnimationPi/4);
  constexpr float orbit=4.5f;
  field.player=boss.pos+dir*orbit;
  const V marked=field.player;
  field.startEruption(boss);
  check(field.fissures.size()==3,"all three telegraphs fit the open crater");
  const auto warnings=field.fissures;
  check(distance(marked,warnings[1].pos)<.001f&&warnings[1].delay<warnings[0].delay,
        "the first eruption marks the hero, then both flanks follow");
  for(int n:{0,2}){
   const V flank=warnings[n].pos;
   check(std::abs(distance(flank,boss.pos)-orbit)<.001f,"a flank intercepts a steady circular firing path");
   check(distance(flank,marked)>RollDuration*RollSpeed+VarkhorFissureReach,
         "an ordinary roll from the mark still clears all three explosions");
  }
  field.player=marked+dir*(RollDuration*RollSpeed);
  for(int k=0;k<26;k++)field.updateVolcanoAttacks(.05f,field.player,false,0);
  check(field.hp==field.maxHp(),"leaving a warned spot evades all three blasts");
 }
 {
  // The rocky western approach previously stacked two warnings at the hero's feet.
  Game field;field.activateField(WorldLocation::Volcano);
  field.player={58.1f,20};
  auto boss=field.makeEnemy(VolcanoBossId,VolcanoBossType,{52,20});boss.eruptionCd=0;
  check(field.walkable(field.player)&&field.canSeePlayer(boss)&&field.prepareEruption(boss,.05f,true),
        "Varkhor can mark the western approach");
  check(field.fissures.size()==3,"all three warnings fit around the obstruction");
  for(size_t i=0;i<field.fissures.size();++i){
   const V at=field.fissures[i].pos;
   check(field.walkable(at)&&field.clearEnemySegment(field.player,at,0),"warnings stay on the hero's side of cover");
   for(size_t j=0;j<i;++j)check(distance(at,field.fissures[j].pos)>2*VarkhorFissureReach,"warning circles cannot overlap");
  }
  for(int i=0;i<26;++i)field.updateVolcanoAttacks(.05f,field.player,false,0);
  check(std::abs(field.hp-(field.maxHp()-field.incomingDamage(boss.damage()*1.15f,DamageType::Magic)))<.001f,
        "standing in the center only receives the central hit");
 }
 {
  const Game arena=volcanoArena();
  double previous=10;
  for(auto mode:{Difficulty::Easy,Difficulty::Normal,Difficulty::Hard}){
   auto field=arena;
   field.difficulty=mode;
   auto& boss=field.enemies.front();
   field.startEruption(boss);
   check(field.fissures.size()==3,"eruption has a centre and two flanks in the open");
   const double recovery=boss.attack+meleeWindup(boss.type)-field.fissures.front().delay;
   check(recovery>RollCooldown&&recovery<previous,"the next punch allows a fresh roll with less grace on harder settings");
   previous=recovery;
   field.enemies.clear(); // Isolate the three impacts from subsequent melee attacks.
   for(int hz:{20,30,60,120})for(float side:{-1.f,1.f}){
    auto dodge=field;
    float travelled=0;
    for(int frame=0;frame<hz*2;++frame){
     if(frame==hz*4/5)check(dodge.startRoll({0,side}),"roll just before the central plume");
     const V before=dodge.player;
     dodge.update(1.f/hz,{},false);
     travelled+=dodge.surfaceDistance(before,dodge.player);
    }
    check(dodge.hp==dodge.maxHp()&&std::abs(travelled-RollSpeed*RollDuration)<.002f,
          "a full sideways roll out of the centre lands short of the flank");
   }
  }
 }
 for(int type:{SlagCrawlerType,FireImpType,AshWraithType,ObsidianSentinelType,EmberDrakeType}){
  Enemy patroller{2099,type,{12,50},{12,50},100,100};
  Game::advanceVolcanoAnimation(patroller,{.04f,.012f},1.f/60,true);
  const float precise=std::atan2((.04f+.012f)*.5f,.04f-.012f);
  check(std::abs(patroller.animation.facingAngle-precise)<.0001f,
        "a continuous-turn creature spawns facing its actual patrol path between the eight compass bearings");
  const float oldPhase=patroller.animation.phase;
  Game::faceEnemyTowards(patroller,{-1.f,-.6f});
  Enemy coarse=patroller;
  for(int i=0;i<42;++i){
   const float before=patroller.animation.facingAngle;
   Game::advanceVolcanoAnimation(patroller,{},1.f/60,false);
   check(std::abs(std::remainder(patroller.animation.facingAngle-before,2*AnimationPi))<=7.f/60+.00001f,
         "an abrupt reversal advances through intermediate poses at 60 Hz");
  }
  for(int i=0;i<21;++i)Game::advanceVolcanoAnimation(coarse,{},1.f/30,false);
  check(std::abs(patroller.animation.facingAngle-coarse.animation.facingAngle)<.0001f&&patroller.animation.phase==oldPhase,
        "the turn reaches the same angle at 30 and 60 Hz without moving the planted feet");
  patroller.animation.facingAngle=AnimationPi-.02f;patroller.animation.targetAngle=-AnimationPi+.02f;
  Game::advanceVolcanoAnimation(patroller,{},.05f,false);
  const float crossed=std::remainder(patroller.animation.facingAngle-(AnimationPi-.02f),2*AnimationPi);
  check(crossed>0&&crossed<.04f,"turning through west crosses the angular seam by the short arc");
  for(float side:{-1.f,1.f}){
   Enemy turning=patroller;
   turning.animation.facingAngle=0;turning.animation.targetAngle=side*2;turning.animation.turnLean=0;
   for(int i=0;i<10;++i)Game::advanceVolcanoAnimation(turning,{},1.f/60,false);
   check(turning.animation.turnLean*side>.65f,"the weight shifts into either turn");
   for(int i=0;i<90;++i)Game::advanceVolcanoAnimation(turning,{},1.f/60,false);
   check(std::abs(turning.animation.turnLean)<.001f,"bank settles to the neutral pose after turning");
  }
 }
 Game g;g.enterMageTower();g.player=MagePosition;check(!g.canTravelVolcano()&&!g.travelToVolcano(),"third realm is locked before second boss dies");
 g.desertBossDead=true;g.collectedFragments=1;check(g.canTravelVolcano()&&g.travelToVolcano()&&g.inVolcano(),"killing the second boss unlocks explicit mage travel, independent of moving its loot");
 check(distance(g.player,VolcanoArrival)==0&&g.walkable(g.player)&&distance(g.player,VolcanoBossHome)>45,"third arrival is safe and far from its boss");
 check(g.enemies.size()==121+RegionalEncountersPerRealm&&g.volcanoCreated&&g.forage.empty(),"third realm includes the original population and new regional enemies");
 std::array<int,VolcanoLandmarkCount> landmarks{};
 unsigned landmarkQuadrants=0;
 for(const auto& prop:g.props)if(volcanoLandmark(prop.type)){
  ++landmarks[prop.type-VolcanoLandmarkStart];
  landmarkQuadrants|=1u<<((prop.pos.x>=72?1:0)+(prop.pos.y>=72?2:0));
  const float radius=propRadius(prop.type);
  check(!g.walkable(prop.pos)&&!volcanoLava(prop.pos,radius+1.4f)&&
        volcano_roads::distanceTo(prop.pos)>=2.55f+radius&&!nearVolcanoFountain(prop.pos,3.4f),
        "new volcanic landmarks have collision and leave roads, lava banks and fountains clear");
 }
 check(std::all_of(landmarks.begin(),landmarks.end(),[](int count){return count==4;})&&landmarkQuadrants==15,
       "each of the four new landmarks is placed four times, spread over all map quadrants");
 {
  int portal=0,fractional=0;std::array<int,4> types{};
  for(const auto& p:g.props){if(p.type==13)portal++;if(!volcanoSceneryProp(p.type))continue;types[p.type-14]++;fractional+=std::abs(p.pos.x-std::round(p.pos.x))>.01f;
   check(!volcanoLava(p.pos,propRadius(p.type)+.8f)&&!nearVolcanoFountain(p.pos,3),"clustered scenery keeps river banks and shrines clear");
   const size_t roads=(p.pos.x>=PreviousMapSize-.5f||p.pos.y>=PreviousMapSize-.5f)?VolcanoRoads.size():9;
   for(size_t road=0;road<roads;road++)for(int i=1;i<6;i++)check(desertSegmentDistance(p.pos,VolcanoRoads[road][i-1],VolcanoRoads[road][i])>=1.7f+propRadius(p.type),"scenery preserves the clearance of roads in its region");
  }
  check(portal==1&&fractional>100&&std::count_if(g.props.begin(),g.props.end(),[](const Prop& p){return volcanoSceneryProp(p.type);})<=416,"irregular scenery covers the expanded realm and retains one return portal");
  for(int count:types)check(count>=8,"all four scenery families form visible groups");
  for(size_t i=0;i<g.props.size();i++)for(size_t j=i+1;j<g.props.size();j++)if(volcanoSceneryProp(g.props[i].type)&&volcanoSceneryProp(g.props[j].type))
   check(distance(g.props[i].pos,g.props[j].pos)>4.4f,"large scenery silhouettes are separated instead of forming crowded clumps");
 }
 for(const auto& road:VolcanoRoads)for(int section=1;section<6;section++)for(int sample=0;sample<=100;sample++)check(!volcanoLava(road[section-1]+(road[section]-road[section-1])*(sample/100.f)),"every marked road section crosses lava only at an actual safe bridge");
 std::array<int,7> species{};for(const auto& e:g.enemies){if(e.type<=VolcanoBossType)species[e.type-VolcanoFirstType]++;check(g.enemyPositionClear(e.home,e.radius())&&!volcanoLava(e.home,e.radius()),"every volcanic enemy spawns on safe ground with body clearance");}
 for(int i=0;i<6;i++)check(species[i]==20,"six volcanic species have twenty independent encounters each");check(species[6]==1,"one third boss, distinct from both earlier bosses");
 {
  auto wandering=g;for(int frame=0;frame<180;frame++){wandering.update(1.f/60,{},false);for(const auto& e:wandering.enemies)check(!volcanoLava(e.pos,e.radius()),"real volcanic patrols keep their complete bodies out of lava");}
  for(int fps:{30,60,120})for(int mode=0;mode<3;mode++){
   auto crossing=g;crossing.enemies.clear();crossing.props.clear();float edge=lavaCenter(0,40)-1.6f;crossing.player={edge-.1f,40};
   if(mode==2)check(crossing.startRoll({1,0}),"roll starts beside the lava bank");
   for(int i=0;i<fps;i++)crossing.update(1.f/fps,{1,0},false,mode==1);
   check(!volcanoLava(crossing.player)&&crossing.player.x<=edge+.001f,"walk, sprint and roll cannot cross lava at 30/60/120 Hz");
  }
  for(int i=0;i<4;i++){V p{lavaCenter(i/2,VolcanoBridges[i].y),VolcanoBridges[i].y};check(g.walkable(p)&&!volcanoLava(p,1.3f),"all four bridges have clearance for full-sized bodies");}
 }
 // Half-cell flood fill checks the actual map and obstacle layout, not just a drawn road.
 constexpr int N=MapSize*2;std::vector<unsigned char> visited(N*N);std::vector<int> queue;int start=int(g.player.y*2)*N+int(g.player.x*2);queue.push_back(start);visited[start]=1;
 for(size_t at=0;at<queue.size();at++){int cell=queue[at],x=cell%N,y=cell/N;for(V offset:{V{1,0},V{-1,0},V{0,1},V{0,-1}}){int a=x+int(offset.x),b=y+int(offset.y);if(a<0||b<0||a>=N||b>=N||visited[b*N+a])continue;V p{a*.5f,b*.5f};if(g.walkable(p)){visited[b*N+a]=1;queue.push_back(b*N+a);}}}
 auto reachable=[&](V target,float range){for(int cell:queue)if(distance({(cell%N)*.5f,(cell/N)*.5f},target)<=range)return true;return false;};
 bool flat=true;
 for(int ray=0;ray<360;++ray)for(int shell=0;shell<=35;++shell){
  const float a=AnimationPi*ray/180;
  const V at=VolcanoBossHome+V{std::cos(a),std::sin(a)}*(shell*.1f);
  flat&=terrain_height::height(WorldLocation::Volcano,at)==0&&!volcanoLava(at)&&!caldera_rifts::blocked(at,0);
 }
 check(flat,"the whole engraved circle is on level, dry ground clear of fissures");
 check(queue.size()>9000,"large connected walkable third level");check(reachable(VolcanoBossHome,1.7f),"actual bridges lead from arrival to the boss arena");
 for(const auto& e:g.enemies)check(reachable(e.home,1.6f),"all encounters are reachable from the safe arrival");
 int chestCount=0;
 for(const auto& c:g.chests)if(c.location==WorldLocation::Volcano){
  chestCount++;check(reachable(c.pos,ChestUseRange),"both new chests have reachable approaches");
  check(regionalGear(c.loot[0].kind)&&regionalRealm(c.loot[0].kind)==regionIndex(c.location),"Caldera chest has local gear");
  for(auto i:c.loot)if(!i.empty()&&!regionalGear(i.kind))
   check((specialArrow(i.kind)&&i.count==ammoType(i.kind).bundle)||(gearSlot(i.kind)>=0&&
          (itemRarity(i)==Rarity::Common||itemRarity(i)==Rarity::Rare||isGrimoire(i.kind))),"Caldera equipment and ammunition");
 }
 check(chestCount==2,"exactly two third-realm treasure chests");
 for(int id=0;id<2;id++){
  check(reachable(VolcanoFountains[id],FountainUseRange),"both third-realm shrines are reachable");g.player=VolcanoFountains[id]+V{1.6f,0};g.hp=20;g.mana=9;
  check(g.useFountain(id)&&g.fountainSpent(id)&&(id==0?g.mana==g.maxMana():g.hp==g.maxHp()),"third-realm shrines fully restore their own resource");
  check(!g.useFountain(id),"third-realm shrine has exactly one use");
 }
 check(g.fountainUsed==std::array<bool,2>{},"using volcanic shrines does not exhaust desert shrines");
 g.player=g.chests[4].pos+V{1.7f,0};check(g.openChest(4),"third chest opens with ordinary container controls");
 check(g.quickTransfer({Place::Chest,0,4}),"double-click transfer works for third-realm chest");
 int corpseId=g.enemies[0].id;g.hit(g.enemies[0],10000);g.allocationRequired=false;g.dawnQuest=DawnQuest::AtTower;g.collectedFragments=2;
 g.player=VolcanoPortal;check(g.useVolcanoPortal()&&g.inTower(),"third portal returns to the existing tower");g.player=MagePosition;
 check(g.travelToVolcano()&&g.findCorpse(corpseId)&&g.chests[4].opened&&g.chests[4].loot[0].empty()&&g.volcanoFountainUsed[0],"revisiting preserves bodies, chest loot and used shrines without respawn");
 g=volcanoArena();auto& boss=g.enemies[0];boss.eruptionCd=0;g.update(.05f,{},false);
 check(boss.eruptionWindup>0&&g.fissures.size()==3&&g.hp==g.maxHp(),"third boss warns with three delayed ground eruptions");
 for(int i=0;i<25;i++)g.update(.05f,{},false);
 check(g.hp<g.maxHp()&&boss.eruptions==1,"eruption damages the target once and respects its cooldown");
 g=volcanoArena();g.enemies[0].eruptionCd=0;g.update(.05f,{},false);g.player={20,55};for(int i=0;i<25;i++)g.update(.05f,{},false);check(g.hp==g.maxHp(),"moving out of the marked eruption avoids damage");
 for(int type:{14,15}){
  g=volcanoArena(type);for(int i=0;i<68;i++)g.update(.02f,{},false);check(g.hp<g.maxHp(),"both volcanic casters fire real damaging projectiles");
  g=volcanoArena(type);g.launchCinder(g.enemies[0]);g.props.push_back({{14,50},14,1});for(int i=0;i<30;i++)g.updateVolcanoAttacks(.02f,g.player,false,0);check(g.hp==g.maxHp()&&g.cinders.empty(),"cover intercepts caster projectiles");
 }
 for(const int caster:{FireImpType,AshWraithType}){
  g=volcanoArena(caster);const auto origin=g.enemies[0].pos;
  g.launchCinder(g.enemies[0]);g.updateVolcanoAttacks(1.6f,g.player,false,0);
  check(g.hp<g.maxHp()&&g.cinders.empty()&&g.explosions.size()==1&&g.explosions[0].wraith==(caster==AshWraithType),"each caster bursts on swept contact");
  if(!g.explosions.empty()){
   check(std::abs(distance(g.explosions.front().pos,g.player)-.42f)<.001f,"fireball burst appears at the near surface of the hero");
   const float after=g.hp;g.updateVolcanoAttacks(.1f,g.player,false,0);check(g.hp==after&&g.explosions.size()==1,"impact and visual fireburst happen exactly once");
  }
  g=volcanoArena(caster);g.props.push_back({{14,50},14,1});g.launchCinder(g.enemies[0]);g.updateVolcanoAttacks(1.f,g.player,false,0);
  check(g.hp==g.maxHp()&&g.explosions.size()==1&&g.explosions[0].wraith==(caster==AshWraithType)&&g.explosions[0].pos.x<14,"orb bursts once at cover, never damages behind it");
  g=volcanoArena(caster);g.player={13,50};g.launchCinder(g.enemies[0]);g.updateVolcanoAttacks(.2f,g.player,true,0);
  check(g.hp==g.maxHp()&&g.explosions.empty()&&g.cinders.empty(),"no false explosion on dodge");
  g=volcanoArena(caster);g.player=origin+V{10,0};g.launchCinder(g.enemies[0]);g.updateVolcanoAttacks(2,g.player,false,0);
  check(g.hp<g.maxHp()&&g.explosions.size()==1&&g.cinders.empty(),"large time step preserves a distant fireball hit");
  g=volcanoArena(caster);g.player=origin+V{24,0};g.launchCinder(g.enemies.front());
  g.enemies.push_back(g.makeEnemy(713,BoarType,origin+V{13,0}));
  g.updateVolcanoAttacks(1.25f,g.player,false,0);
  check(g.cinders.size()==1&&g.explosions.empty(),"the bolt passes seven tiles without bursting");
  g.updateVolcanoAttacks(3,g.player,false,0);
  check(g.hp==g.maxHp()&&g.cinders.empty()&&g.explosions.size()==1&&g.explosions.front().pos.x<origin.x+13,"intervening monster stops a bolt at its near edge");
  g=volcanoArena(caster);g.player=origin+V{2,0};g.launchCinder(g.enemies.front());g.player.y+=3;
  g.updateVolcanoAttacks(40,g.player,false,0);
  check(g.cinders.empty()&&g.explosions.empty(),"a miss exits the map without a phantom impact");
 }
 g=volcanoArena(FireImpType);g.props.push_back({{14,50},14,1});g.launchCinder(g.enemies[0]);g.updateVolcanoAttacks(1.f,g.player,false,0);
 check(g.hp==g.maxHp()&&g.explosions.size()==1&&g.explosions[0].pos.x<14&&g.explosions[0].pos.x>12,"imp fireball bursts on the first physical obstruction");
 g=volcanoArena(FireImpType);g.player={13,50};g.launchCinder(g.enemies[0]);g.updateVolcanoAttacks(.2f,g.player,true,0);
 check(g.hp==g.maxHp()&&g.explosions.empty()&&g.cinders.empty(),"protected dodge avoids the imp fireball and a false impact");
 g=volcanoArena();g.collectedFragments=2;g.level=30;g.dawnQuest=DawnQuest::AtTower;g.hit(g.enemies[0],10000);g.allocationRequired=false;g.player=g.enemies[0].pos;
 check(g.volcanoBossDead&&g.enemies[0].loot[QuestLootSlot].kind==Kind::DawnShard&&g.enemies[0].loot[QuestLootSlot].tier==4,"third boss leaves guaranteed third story fragment");
 check(g.openCorpse(VolcanoBossId)&&g.quickTransfer({Place::Corpse,QuestLootSlot,VolcanoBossId})&&g.dawnFragments()==3&&g.takeTowerReturn(),"taking third fragment triggers exactly the third tower return");
 g.enterMageTower();g.finishTowerReturn();g.player=MagePosition;g.desertBossDead=true;
 check(g.travelToVolcano()&&g.findCorpse(VolcanoBossId)&&g.findCorpse(VolcanoBossId)->loot[QuestLootSlot].empty()&&!g.findEnemy(VolcanoBossId),"returning to the third realm never respawns its boss or story fragment");
 TowerSequence story;story.beginTalk(true,2,true);story.enter(TowerPhase::Choice);for(int i=0;i<100;i++)story.update(.05f);check(story.phase==TowerPhase::Choice&&!story.takeDesertArrival(),"third realm requires an explicit dialogue choice");
 check(story.chooseVolcano()&&story.travelVolcano&&!story.chooseVolcano(),"mage volcanic travel can be selected only once");int arrivals=0;for(int i=0;i<100;i++){story.update(.05f);arrivals+=story.takeDesertArrival();}check(arrivals==1&&!story.active(),"third teleport emits one arrival and finishes its reveal");
 story.beginReturn(3);check(std::string(story.current().text).find("Varkhor")!=std::string::npos,"third return names its own boss and fragment");
 for(int type=VolcanoFirstType;type<EnemyTypeCount;type++)for(auto rule:enemyLootTable(type))if(rule.kind!=Kind::None)check(lootChance(type,item(rule.kind,rule.tier))>0,"all listed items can drop from their specified enemy");
}
