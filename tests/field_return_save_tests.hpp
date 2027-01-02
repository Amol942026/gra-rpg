#pragma once

void patrolReturnSaveTests(const Game& hub){
 auto resume=[](const Game& g){return saves::decode(saves::encode({g})).game;};
 // Starts on a legal approach to a narrow passage. A centre ray passes
 // through, but the actor needs to line up before crossing with its body.
 struct Gap {WorldLocation field;int seed,id;V at,target;};
 const Gap gaps[]={
  {WorldLocation::Forest,45301,43,{84.1120987f,40.7981186f},{81.4108276f,37.7130127f}},
  {WorldLocation::Forest,45301,13,{60.4184341f,86.2779388f},{57.670639f,91.0038986f}},
  {WorldLocation::Forest,396243,43,{70.935257f,92.6282349f},{65.9274597f,93.3134766f}},
  {WorldLocation::Desert,831703,1099,{116.828079f,6.27083921f},{116.099045f,11.6263103f}},
  {WorldLocation::Desert,831703,3004,{93.9392471f,7.99315548f},{95.8877258f,4.83757973f}},
  {WorldLocation::Volcano,12593,2005,{78.6973877f,132.195221f},{80.8434296f,136.842804f}},
  {WorldLocation::Swamp,45301,4002,{35.2419052f,138.73587f},{31.2615891f,135.561661f}},
  {WorldLocation::Ridge,29813,5000,{103.657608f,80.3626633f},{100.279434f,84.9309235f}}
 };
 for(const auto& gap:gaps){
  Game field(gap.seed);field.activateField(gap.field);
  if(field.inRidge())field.ridgeLight={true,true,true};
  const auto* resident=field.findEnemy(gap.id);
  check(resident!=nullptr,"the narrow passage uses a resident of this field");
  if(!resident)continue;
  const float r=resident->radius();
  check(field.enemyPositionClear(gap.at,r,0)&&field.enemyPositionClear(gap.target,r,0)&&
        field.walkable(gap.target)&&field.clearEnemySegment(gap.at,gap.target,0)&&
        !field.clearEnemySegment(gap.at,gap.target,r),"the body cannot follow the centre ray");
  for(bool hunt:{false,true})for(int hz:{20,48,60}){
   auto g=field;g.enemies={*resident};
   auto& actor=g.enemies.front();actor.pos=gap.at;actor.home=hunt?gap.at:gap.target;
   actor.behavior=hunt?EnemyBehavior::Idle:EnemyBehavior::Return;
   if(hunt)g.player=gap.target;
   else for(const auto& other:field.enemies)if(distance(other.home,gap.at)>40&&g.walkable(other.home)){
    g.player=other.home;break;
   }
   const float hp=g.hp,dt=1.f/hz;
   bool legal=true,arrived=false;
   for(int n=0;n<16*hz&&!arrived;n++){
    const V before=g.enemies.front().pos;
    g.update(dt,{},false);
    const auto& e=g.enemies.front();
    legal&=g.enemyPositionClear(e.pos,r-.0002f,0);
    if(!hunt)legal&=distance(before,e.pos)<enemySpeed(e.type)*dt*1.35f+.002f;
    arrived=hunt?g.hp<hp:distance(e.pos,gap.target)<.3f;
    if(n==hz/3&&hz!=20){
     const V at=e.pos;
     const auto turns=e.detour.turns;
     g=resume(g);g.ensureEnemyFooting();
     const auto& after=g.enemies.front();
     legal&=distance(at,after.pos)<.0001f&&turns.size()==after.detour.turns.size();
     if(legal)for(size_t i=0;i<turns.size();++i)legal&=distance(turns[i],after.detour.turns[i])<.0001f;
    }
   }
   check(legal&&arrived,hunt?"a visible hero beyond the narrow passage is attacked":
                          "the returning enemy keeps its turns instead of oscillating at the entrance");
  }
 }
 // At these firing points, the hero fits where the larger pursuer cannot
 // stand at its usual windup distance. Keep the actual trunks and lava.
 struct PocketShot {WorldLocation field;int seed,id;V at;};
 const PocketShot pockets[]={
  {WorldLocation::Forest,429215,132,{123.887947f,116.657845f}},
  {WorldLocation::Forest,60244,124,{126.020813f,96.1048813f}},
  {WorldLocation::Volcano,429215,2079,{141.198456f,73.7289658f}}
 };
 for(auto test:pockets)for(int hz:{20,60,144})for(auto mode:{Difficulty::Easy,Difficulty::Normal,Difficulty::Hard}){
  Game g(test.seed,mode);g.activateField(test.field);g.player=test.at;
  const auto* resident=g.findEnemy(test.id);
  check(resident!=nullptr,"the resident of the corner exists");
  if(!resident)continue;
  const Enemy initial=*resident;g.enemies={initial};
  g.quickTransfer({Place::Bag,4});
  check(g.walkable(g.player)&&g.beginBow(initial.pos-g.player),"draw from a legal narrow firing position");
  for(int n=0;n<80;++n)g.update(.025f,{},false);
  g.aimBow(g.enemies[0].pos-g.player);
  // At full draw the forest spider survives only on Hard. Verify the kill,
  // then replay the same shot without the power bonus to test pursuit.
  const bool lethalDraw=test.id==124&&mode!=Difficulty::Hard;
  if(lethalDraw){
   auto lethal=g;
   check(lethal.releaseBow(true),"the fully drawn arrow can fire into the pocket");
   for(int n=0;n<hz&&lethal.enemies.front().alive;n++)lethal.update(1.f/hz,{},false);
   check(!lethal.enemies.front().alive&&lethal.kills==1&&lethal.hp==g.hp,
         "a lethal hit stops the spider before it can retaliate");
  }
  check(g.releaseBow(!lethalDraw),"fire at the patrol outside its sight");
  const float hp=g.hp;
  bool clear=true,attack=false;
  for(int n=0;n<15*hz&&g.hp==hp;++n){
   if(hz==60&&n==100)g=resume(g);
   g.update(1.f/hz,{},false);const auto& foe=g.enemies[0];
   clear&=g.enemyPositionClear(foe.pos,foe.radius()-.0002f,0);
   if(foe.windup>0)clear&=g.canSeePlayer(foe)&&g.clearStrikeLane(foe,foe.pos,g.player)&&
                         distance(foe.pos,g.player)<enemyInfo(foe.type).attackReach+HeroBodyRadius;
   attack|=initial.type==EmberDrakeType?foe.abilityBusy():foe.windup>0;
  }
  check(g.enemies[0].hp<initial.hp&&clear&&attack&&g.hp<hp,
        "an archer in a tight corner is still reachable by a legal strike or breath");
 }
 {
  Game g(429215);g.props.clear();g.shrines={};g.player={50,50};
  auto tree=g.makeEnemy(132,7,{51.4f,50});tree.attack=0;g.enemies={tree};
  g.update(.01f,{},false);
  check(g.enemies[0].windup==0&&g.enemies[0].pos.x<tree.pos.x,
        "a broad creature still closes to its usual windup distance on open ground");
 }
 // A shot can cross water, lava or the gaps between mountain shelves.
 // Keep the real banks, bridge ends and palm trunks in the route.
 struct BankShot {WorldLocation field;int seed,id;V at;float bridgeY;};
 const BankShot shots[]={
  {WorldLocation::Desert,87762,1010,{19.2493591f,45.5955544f},0},
  {WorldLocation::Volcano,12593,2022,{50.2645721f,8.1369343f},34},
  {WorldLocation::Volcano,12593,2027,{30.3763199f,3.36013603f},22},
  {WorldLocation::Volcano,12593,2099,{49.2370644f,10.1383839f},34},
  {WorldLocation::Swamp,12593,4011,{88.7489853f,19.2054348f},0},
  {WorldLocation::Ridge,29611,5001,{42.2237091f,99.6018066f},0},
  {WorldLocation::Ridge,748392,5001,{42.1951408f,99.591629f},0}
 };
 for(const auto& shot:shots)for(int hz:{20,48,60}){
  Game g(shot.seed);g.activateField(shot.field);g.player=shot.at;
  if(g.inRidge())g.ridgeLight={true,true,true};
  const auto* resident=g.findEnemy(shot.id);
  check(resident!=nullptr,"the selected patrol exists on the field");
  if(!resident)continue;
  const Enemy initial=*resident;g.enemies={initial};g.enemies.front().patrolWait=3.1f;
  const V ray=initial.pos-shot.at;
  const float hp=g.hp,dt=1.f/hz;
  g.quickTransfer({Place::Bag,4});
  check(g.walkable(shot.at)&&!g.canSeePlayer(initial)&&g.solidContact(shot.at,ray,.085f)>1&&
        g.beginBow(ray),"clear shot across a gap does not extend passive enemy vision");
  g.bowDrawTime=BowDrawDuration;check(g.releaseBow(true),"fire across the bank");
  bool alert=false,valid=true,crossed=false,ability=false,seen=false;
  for(int n=0;n<55*hz&&g.hp==hp;++n){
   if(hz==60&&n==2*hz){
    const auto before=g.enemies.front();
    g=resume(g);g.ensureEnemyFooting();
    const auto& after=g.enemies.front();
    check(distance(before.pos,after.pos)<.0001f&&after.behavior==EnemyBehavior::Chase&&
          distance(before.patrolGoal,after.patrolGoal)<.0001f,"restoring a pursuit keeps the last sighting and the bank");
   }
   g.update(dt,{},false);
   const auto& e=g.enemies.front();
   if(!alert&&e.hp<initial.hp)alert=e.behavior==EnemyBehavior::Chase&&distance(e.patrolGoal,shot.at)<.001f;
   valid&=g.enemyPositionClear(e.pos,e.radius()-.0002f,0);
   seen|=g.canSeePlayer(e);
   if(shot.bridgeY>0)crossed|=volcanoBridge(e.pos)&&std::abs(e.pos.y-shot.bridgeY)<=VolcanoBridgeHalfDepth;
   ability|=e.abilityBusy();
  }
  check(alert&&seen&&valid&&g.hp<hp,"the wounded patrol reaches a legal attack without walking through a bank");
  if(shot.bridgeY>0)check(crossed,"the chase takes the actual bridge before attacking");
  if(initial.type==EmberDrakeType)check(ability,"use fire breath when the drake cannot fit beside the hero");
  // Move well beyond the sight line after a confirmed attack. A return
  // must find a way out of the same pocket, also after loading mid-route.
  g.player=g.inDesert()?DesertArrival:g.inVolcano()?VolcanoArrival:g.inRidge()?ridge::Arrival:marsh::Arrival;
  bool home=false;
  for(int n=0;n<65*hz&&!home;++n){
   if(hz==60&&n==6*hz){g=resume(g);g.ensureEnemyFooting();}
   g.update(dt,{},false);
   const auto& e=g.enemies.front();
   valid&=g.enemyPositionClear(e.pos,e.radius()-.0002f,0);
   home=distance(e.pos,initial.home)<.3f;
  }
  check(home&&valid,"after breaking contact the patrol finds its way back out of the same pocket");
 }
 // A restored patrol at the outer lip cannot line up by stepping over
 // the cliff, even when there is very little room between the two rims.
 for(const V at:{V{41.8674774f,98.4528275f},V{41.8340034f,98.5046234f}}){
  Game g(29611);g.activateField(WorldLocation::Ridge);g.ridgeLight={true,true,true};
  const auto* resident=g.findEnemy(5001);
  check(resident!=nullptr,"the lower stair has a moth patrol");
  if(!resident)continue;
  auto subject=*resident;subject.pos=at;subject.behavior=EnemyBehavior::Return;
  subject.patrolGoalActive=false;subject.patrolWait=0;
  g.enemies={subject};g.player=ridge::Arrival;
  auto loaded=resume(g);loaded.ensureEnemyFooting();
  const auto& e=loaded.enemies.front();
  bool legal=distance(e.pos,at)<.0001f;
  for(int n=0;n<600&&distance(e.pos,e.home)>.3f;n++){
   const V prior=e.pos;
   loaded.update(1.f/60,{},false);
   legal&=loaded.enemyPositionClear(e.pos,e.radius(),0)&&distance(e.pos,prior)<=enemySpeed(e.type)*1.3f/60+.001f;
  }
  check(legal&&distance(e.pos,e.home)<.3f,"return from the stair post without snapping or leaving the shelf");
 }
 {
  auto g=hub;check(g.travelToRidge(),"reach the corner of the first seal");
  g.ridgeLight={};g.developerSession=true;
  const V from{40.4083405f,90.7588348f},target{41.9092979f,88.8017654f};
  g.player=target;g.enemies={g.makeEnemy(FirstSummonedEnemyId,CopperOwl,{44.6279831f,87.0873032f})};
  auto& flyer=g.enemies.front();
  flyer.pos=flyer.owlFrom=from;flyer.owlTarget=target;
  flyer.owlFlight=ridge::Flight::Dive;flyer.behavior=EnemyBehavior::Chase;
  check(!g.owlFlightLane(from,target)&&g.owlFlightLane(from,from)&&g.owlFlightLane(target,target),
        "a committed dive could cut the inside corner of the closed ice");
  auto restored=resume(g);restored.ensureEnemyFooting();
  const auto& owl=restored.enemies.front();
  bool clear=true;
  for(int n=0;n<16*24;n++){
   const V prior=owl.pos;restored.update(1.f/24,{},false);
   clear&=restored.owlFlightLane(prior,owl.pos);
   if(owl.owlFlight==ridge::Flight::Dive)clear&=restored.owlFlightLane(owl.pos,owl.owlTarget);
  }
  check(clear,"an old dive and later banking steps must not carry a summoned owl through the ice");
 }
 for(bool occupied:{false,true}){
  auto g=hub;check(g.travelToRidge(),"reach the sealed stair");
  g.ridgeLight={};g.developerSession=true;g.player={27,112};
  const V home{42.1942902f,89.8416977f},air{40.4057617f,90.6175232f};
  g.enemies={g.makeEnemy(FirstSummonedEnemyId,CopperOwl,home)};
  if(occupied){
   g.enemies.push_back(g.makeEnemy(FirstSummonedEnemyId+1,1,home));
   g.enemies.back().patrolWait=5;
  }
  auto& flyer=g.enemies.front();
  flyer.pos=flyer.owlFrom=air;flyer.owlTarget=home;
  flyer.owlFlight=ridge::Flight::Rise;flyer.behavior=EnemyBehavior::Chase;
  check(!g.owlFlightLane(air,home)&&!g.enemyPositionClear(air,flyer.radius(),0)&&g.enemyPositionClear(home,flyer.radius(),0),
        "a summon loses its target over the cliff behind an icy corner");
  bool legal=true;
  for(int n=0;n<240;++n){
   const auto& owl=g.enemies.front();
   const V prior=owl.pos;
   g.update(1.f/60,{},false);
   legal&=g.owlFlightLane(prior,owl.pos)&&distance(prior,owl.pos)<=ridge::OwlCruiseSpeed/60+.0001f;
   if(!owl.owlOverhead())break;
   if(n==3){
    const V at=owl.pos;
    g=resume(g);g.ensureEnemyFooting();
    check(g.enemies.front().owlReturning()&&distance(g.enemies.front().pos,at)==0,"reloading preserves the return around the ice");
   }
  }
  const auto& landed=g.enemies.front();
  check(legal&&!landed.owlOverhead()&&distance(landed.pos,home)<(occupied?PatrolRadius:.001f)&&
        g.enemyPositionClear(landed.pos,landed.radius(),0),"the owl flies around a closed seal and settles inside its patrol");
  if(occupied)check(distance(g.enemies.back().pos,home)<.001f&&distance(landed.pos,home)>=landed.radius()+g.enemies.back().radius(),
                    "a ground patrol under the roost is not pushed aside on landing");
 }
}

void fieldReturnSaveTests(){
 Game hub(182);hub.enterMageTower();hub.dawnQuest=DawnQuest::AtTower;
 hub.collectedFragments=4;hub.bossDead=hub.desertBossDead=hub.volcanoBossDead=hub.marshBossDead=true;
 hub.player=MagePosition+V{-1.4f,0};
 auto resume=[](const Game& g){return saves::decode(saves::encode({g})).game;};
 patrolReturnSaveTests(hub);
 struct Route {int type;V portal;bool (Game::*enter)();bool (Game::*leave)();};
 const Route routes[]={
  {8,DesertPortal,&Game::travelToDesert,&Game::useDesertPortal},
  {FireImpType,VolcanoPortal,&Game::travelToVolcano,&Game::useVolcanoPortal},
  {MarshLeech,marsh::Portal,&Game::travelToMarsh,&Game::useMarshPortal},
  {SlateIbex,ridge::Portal,&Game::travelToRidge,&Game::useRidgePortal}
 };
 for(auto route:routes){
  auto dodge=hub;
  check(dodge.startRoll({1,0})&&!dodge.mageReachable()&&!(dodge.*route.enter)()&&dodge.inTower()&&
        dodge.spellLessonStatus(Spell::IceShard)==LearnSpellResult::Unavailable,
        "a roll cannot start Eldrin's dialogue, a spell lesson or a trip");
  for(int n=0;n<9;++n)dodge.update(.05f,{},false);
  check(!dodge.rolling()&&dodge.mageReachable(),"Eldrin responds again after the roll");
  auto g=hub;check((g.*route.enter)(),"travel to the encounter");
  const V spawn=g.player,toward=normalized(route.portal-spawn);
  {
   auto occupied=g;
   occupied.enemies={occupied.makeEnemy(4102,route.type,spawn)};
   occupied.enemies.front().hp-=3;
   const float health=occupied.enemies.front().hp;
   occupied.enterMageTower();
   for(bool saved:{false,true}){
    auto visit=saved?resume(occupied):occupied;
    visit.player=hub.player;
    check((visit.*route.enter)(),"revisit an occupied gate");
    const auto& guard=visit.enemies.front();
    check(distance(guard.pos,spawn)<.001f&&guard.hp==health&&
          distance(visit.player,guard.pos)>=guard.radius()+HeroBodyRadius&&
          distance(visit.player,spawn)<2.5f&&visit.walkable(visit.player)&&
          visit.clearEnemySegment(spawn,visit.player,HeroBodyRadius),
          "arrive beside the waiting enemy without moving it or jumping a barrier");
   }
  }
  if(distance(spawn,route.portal)>2.7f)g.player=route.portal-toward*2.52f;
  V p=spawn+V{1.12f,0};
  if(route.type==FireImpType)p=spawn-toward*2.8f;
  if(route.type==SlateIbex)p=spawn+toward*.98f+V{toward.y,-toward.x}*.42f;
  check(g.walkable(g.player)&&g.enemyPositionClear(p,enemyInfo(route.type).radius),"valid footing beside the gate");
  g.enemies={g.makeEnemy(4101,route.type,p)};
  auto& e=g.enemies.front();e.hp-=5;
  const float health=e.hp;
  for(int n=0;n<100&&!e.windup;n++)g.update(.01f,{},false);
  check(e.windup>0,"the enemy commits to a real attack");
  while(e.windup>.01f)g.update(std::min(.01f,e.windup-.009f),{},false);
  const auto windup=e.windup;const auto cooldown=e.attack;
  check(resume(g).enemies.front().windup==windup,"a save during combat preserves the committed attack");
  check((g.*route.leave)()&&g.inTower()&&e.windup==0&&e.attack==cooldown,"leaving cancels the strike and keeps its cooldown");
  for(bool oldField:{false,true}){
   auto tower=g;
   if(oldField){
    // Simulate an earlier save with the interrupted attack in a stored field.
    tower.player=hub.player;
    if(route.type==MarshLeech)check(tower.travelToDesert()&&tower.useDesertPortal(),"desert detour");
    else check(tower.travelToMarsh()&&tower.useMarshPortal(),"marsh detour");
    tower.storedField(g.fieldLocation).enemies.front().windup=windup;
   }
   auto back=resume(tower);back.player=hub.player;
   check((back.*route.enter)(),"revisit the same field after loading in the tower");
   const float hp=back.hp;back.update(1.f/60,{},false);
   const auto& enemy=back.enemies.front();
   check(hp==back.hp&&back.cinders.empty()&&!enemy.strike&&enemy.hp==health,"arrival keeps existing wounds and cannot trigger a stale strike or projectile");
   bool warned=false,attacked=false;
   for(int f=0;f<300&&!attacked;f++){
    back.update(1.f/60,{},false);warned|=enemy.windup>0;
    attacked=back.hp<hp||!back.cinders.empty()||enemy.strike>0;
   }
   check(warned&&attacked,"a fresh attack follows a new windup");
  }
 }
 {
  auto g=hub;check(g.travelToRidge(),"travel to the refuge");
  g.ridgeLight={true,true,true};
  const V porch{24.00102806f,112.0785294f};
  g.enemies={g.makeEnemy(4102,MarshLeech,porch)};
  auto& e=g.enemies.front();const float r=e.radius();
  check(g.enemyPositionClear(porch,r,0)&&ridge::refugeDistance(porch,r)<r+.002f,
        "an enemy can stand just outside the refuge");
  const auto& post=ridge::bridgePosts().front();
  for(int i=0;i<32;i++){
   const float angle=i*AnimationPi/16;
   const V p=post.center+V{std::cos(angle),std::sin(angle)}*(r+ridge::BridgePostRadius+.0005f);
   if(g.enemyPositionClear(p,r,0)){e.home=p;break;}
  }
  check(ridge::bridgePostDistance(e.home,r)<r+.002f,"a valid patrol anchor grazes a bridge post");
  auto loaded=resume(g);
  check(distance(loaded.enemies.front().pos,porch)==0&&distance(loaded.enemies.front().home,e.home)==0,
        "loading does not push a legal position or anchor farther from a structure");
  loaded.moveEnemies(0,{V{}});
  check(distance(loaded.enemies.front().pos,porch)==0,"a legal resting pose stays put in a stationary collision pass");
  e.home=post.center;e.pos=porch-V{0,.05f};
  const auto restored=resume(g).enemies.front();
  check(!ridge::refugeFoundation(restored.pos,r)&&!ridge::bridgePostBlocked(restored.home,r),
        "a position actually inside an old footprint is still repaired");
 }
 {
  auto g=hub;check(g.travelToRidge(),"travel to the cliff");
  g.player=(ridge::BridgeA+ridge::BridgeB)*.5f;
  const V home{27.130884f,116.99829f},overCliff{29.443136f,101.897804f};
  g.props.clear();g.shrines={};
  g.enemies={g.makeEnemy(4101,CopperOwl,home)};
  auto& owl=g.enemies.front();
  owl.pos=owl.owlFrom=overCliff;owl.owlTarget=home;
  owl.owlFlight=ridge::Flight::Above;owl.behavior=EnemyBehavior::Chase;
  check(!g.enemyPositionClear(overCliff,owl.radius(),0)&&g.enemyPositionClear(home,owl.radius(),0)&&
        !g.canSeePlayer(owl),"the owl loses its target over the edge of a shelf");
  g.update(.05f,{},false);
  check(owl.owlReturning()&&owl.owlOverhead()&&distance(owl.pos,home)<distance(overCliff,home)&&
        distance(owl.pos,overCliff)<=ridge::OwlCruiseSpeed*.05f+.0001f,"return flight starts without a jump to the bank");
  auto back=resume(g);back.ensureEnemyFooting();
  const auto& returning=back.enemies.front();
  check(returning.owlOverhead()&&distance(returning.pos,owl.pos)==0,"reloading a return flight preserves the exact airborne position");
  bool smooth=true;
  for(int n=0;n<220&&returning.owlOverhead();n++){
   V p=returning.pos;
   back.update(1.f/60,{},false);
   smooth&=distance(returning.pos,p)<=ridge::OwlCruiseSpeed/60+.0001f;
  }
  check(smooth&&!returning.owlOverhead()&&distance(home,returning.pos)<.001f&&back.enemyPositionClear(returning.pos,returning.radius(),0),
        "the owl flies home before resuming the ground patrol");
 }
 {
  auto g=hub;check(g.travelToRidge(),"travel to the summoned owl's landing");
  g.developerSession=true;g.level=DeveloperLevel;g.props.clear();g.shrines={};
  const V bank{28.782312f,120.52774f},gap{32.51323f,122.6125f};
  const int id=FirstSummonedEnemyId;
  g.player=bank;g.enemies={g.makeEnemy(id,CopperOwl,bank)};
  auto& owl=g.enemies.front();
  owl.pos=gap;owl.owlFlight=ridge::Flight::Above;owl.behavior=EnemyBehavior::Chase;
  check(g.walkable(bank)&&!g.walkable(gap)&&distance(bank,gap)>2.5f,"the owl flies beyond looting distance over the chasm");
  g.hit(owl,10000,DamageType::Physical,false,{},HitSource::BowArrow,Kind::Arrow);
  const V landing=owl.owlTarget;
  check(owl.dying()&&distance(owl.pos,gap)==0&&g.walkable(landing)&&g.owlFlightLane(landing,bank)&&
        distance(landing,gap)<distance(bank,gap)&&!g.owlFreed,"a slain summon falls to the near bank without completing the quest");
  auto loaded=resume(g);loaded.ensureEnemyFooting();
  check(distance(loaded.enemies.front().pos,landing)==0&&!loaded.enemies.front().dying(),"saving the fall uses the same reachable landing");
  for(int n=0;n<100;n++)g.advanceEnemyDeaths(.016f);
  g.player=landing;
  check(distance(owl.pos,landing)==0&&g.openCorpse(id),"the landed body stays where the loot is available");
  owl.pos=owl.owlTarget=gap;
  auto old=resume(g);old.ensureEnemyFooting();
  auto& body=old.enemies.front();
  check(old.walkable(body.pos)&&distance(body.pos,body.owlTarget)==0&&old.corpseReachable(id),
        "loading an old summon in the gap recovers the corpse");
  check(distance(g.summonedOwlLanding(bank,landing),bank)==0,"a legal landing never moves");
 }
 for(int version:{61,saves::CurrentVersion}){
  auto diving=hub.makeEnemy(4101,CopperOwl,ridge::Arena);
  diving.owlFlight=ridge::Flight::Dive;diving.owlFrom=diving.pos+V{2,2};
  diving.owlTarget=ridge::Arena+V{-.5f,0};diving.owlWhistled=true;
  diving.owlClock=(version==61?.54f:ridge::Dive)*.95f;
  saves::Archive writer(false,{},version);writer(diving);
  Enemy restored{};saves::Archive reader(true,writer.bytes,version);reader(restored);
  check(std::abs(restored.owlClock-.95f*ridge::Dive)<.00001f&&restored.owlWhistled&&
        distance(restored.owlTarget,diving.owlTarget)<.00001f&&distance(restored.pos,diving.pos)<.00001f,
        "an old or current save restores the fast dive at the same progress and position");
 }
 for(auto flight:{ridge::Flight::Dive,ridge::Flight::StormRise,ridge::Flight::Storm}){
  auto g=hub;check(g.travelToRidge(),"travel to the owl");
  g.enemies={g.makeEnemy(4101,CopperOwl,g.player+V{2,0})};
  auto& owl=g.enemies.front();owl.owlFlight=flight;owl.owlClock=.14f;
  owl.owlFrom=owl.pos;owl.owlTarget=g.player;owl.behavior=EnemyBehavior::Chase;owl.owlStormCd=0;
  check(resume(g).enemies.front().owlFlight==flight,"a mid-fight save resumes the owl");
  g.player=ridge::Arrival+normalized(ridge::Portal-ridge::Arrival)*2.1f;
  check(g.useRidgePortal(),"leave during an aerial attack");
  auto back=resume(g);back.player=hub.player;
  check(back.travelToRidge()&&back.enemies.front().owlFlight==ridge::Flight::Watch,"returning cannot resume an aerial attack");
  const float hp=back.hp;
  for(int n=0;n<12;n++)back.update(.05f,{},false);
  check(hp==back.hp,"no dive or storm damage on return");
 }
 auto buffed=hub;check(buffed.travelToDesert(),"desert gifts");
 for(int k=0;k<Game::ShrineCount;k++){
  const auto* shrine=buffed.shrine(k);check(shrine!=nullptr,"shrine present");
  buffed.player=shrine->pos+V{1.6f,0};check(buffed.useShrine(k),"activate shrine");
 }
 buffed.player=DesertArrival;buffed.learnedSpells=AllSpells;
 for(auto spell:{Spell::Fury,Spell::StoneSkin}){
  buffed.mana=buffed.maxMana();check(buffed.chooseSpell(spell)&&buffed.spell(),"apply enchantment");
 }
 check(buffed.useDesertPortal(),"leave with five active bonuses");
 for(int hz:{25,60,165}){
  auto g=buffed;
  auto advance=[&](int count){for(int i=0;i<count;i++)g.update(1.f/hz,{},false);};
  advance(15*hz-1);g=resume(g);
  check(g.enchantmentTime(Spell::Fury)>0&&g.enchantmentTime(Spell::StoneSkin)>0,"both enchantments survive a save on the last frame");
  advance(1);
  check(!g.enchantmentTime(Spell::Fury)&&!g.enchantmentTime(Spell::StoneSkin)&&g.attackMultiplier()==1+Game::ShrineBonus,
        "only the shrine bonuses remain after fifteen seconds");
  advance(30*hz);
  check(!g.spellRemaining(Spell::Fury)&&!g.spellRemaining(Spell::StoneSkin),"spells become ready at forty-five seconds");
  advance(15*hz-1);check(g.speedSeconds>0&&g.attackSeconds>0&&g.defenseSeconds>0,"all gifts last through the final frame");
  advance(1);check(!g.speedSeconds&&!g.attackSeconds&&!g.defenseSeconds&&g.attackMultiplier()==1,"all three gifts expire after a minute");
  g.player=hub.player;check(g.travelToDesert(),"return after the gifts expire");
  for(int k=0;k<Game::ShrineCount;k++)check(g.shrine(k)&&g.shrine(k)->spent,"a spent shrine stays spent");
 }
}
