#pragma once
void combatObstacleTests(){
 // Isolate each fixture at its authored position, including already looted chests.
 for(auto realm:FieldRealms){
  Game g;g.activateField(realm);g.enemies.clear();g.props.clear();g.ridgeLight={true,true,true};
  auto shoot=[&](V center,float radius){
   V start=center-V{2,0};
   for(bool piercing:{false,true}){
    g.arrows.push_back({start,{12,0},8,10,piercing,piercing?3:1});g.updateArrows(.34f);
    check(g.arrows.empty(),"solid scenery stops ordinary and piercing arrows even in a long step");
   }
   for(auto spell:{Spell::Fireball,Spell::IceShard,Spell::LightningOrb}){
    g.explosions.clear();g.fireballs.push_back({start,{12,0},8,10,false,spell});g.updateFireballs(.34f);
    check(g.fireballs.empty()&&g.explosions.size()==1&&std::abs(g.explosions.front().pos.x-(center.x-radius-.18f))<.001f,
          "projectile spell explodes at the near side of the solid");
   }
   g.player=center+V{1.6f,0};
   g.venomGlobs.push_back({start,{6,0},7,10,700});g.updateVenomGlobs(.67f,g.player,false,0);
   g.cinders.push_back({start,{7.5f,0},7,10,701});g.updateVolcanoAttacks(.54f,g.player,false,0);
   check(g.hp==g.maxHp()&&g.venomGlobs.empty()&&g.cinders.empty(),"the same cover protects against venom and cinders");
  };
  for(auto& c:g.chests)if(c.location==realm){
   shoot(c.pos,ChestRadius);c.opened=true;shoot(c.pos,ChestRadius);
  }
  if(g.hasFountains())for(V f:g.fountains())shoot(f,FountainRadius);
  if(g.inRidge()){
   for(int k=0;k<3;k++){
    const auto& b=ridge::Barriers[k];
    for(bool open:{false,true}){
     g.ridgeLight={open,open,open};
     g.arrows.clear();g.arrows.push_back({b.center-b.forward*2,b.forward*10,8,7});g.updateArrows(.4f);
     check(g.arrows.empty()!=open,"ridge ice stops arrows only until melted");
    }
   }
   check(g.solidContact(ridge::refugePoint(66,737),{.5f,0},.06f)==0,"refuge wall at the outer corner blocks shots");
   check(g.solidContact(ridge::bridgePosts().front().center,{.5f,0},.06f)==0,"the bridge post is solid for projectiles");
  }
 }
 Game g;g.props.clear();g.enemies.clear();g.player={20,20};
 const V chest=g.chests[2].pos;
 check(g.solidContact(chest-V{2,0},{4,0},.06f)>1,"a chest on another map cannot stop a shot");
 g.props.push_back({{20.9f,20},1,1});
 g.enemies.push_back(g.makeEnemy(700,0,{21.92f,20}));
 auto& e=g.enemies.front();const float health=e.hp;
 check(g.walkable(g.player)&&g.enemyPositionClear(e.pos,e.radius())&&!g.canSeePlayer(e),"both fighters fit on opposite sides of the rock");
 check(g.attack({1,0})&&e.hp==health,"ordinary sword swing cannot cross rock");
 g.skillRanks={1,1,1};g.attackCd=0;
 check(g.strongCut({1,0})&&e.hp==health,"strong cut cannot cross rock");
 g.props.clear();g.attackCd=0;
 check(g.attack({1,0})&&e.hp<health,"the same swing lands without cover");

 // At the willow a sight ray misses a root by less than the width of a
 // strike. Cover must work both before the windup and on the impact frame.
 for(bool winding:{false,true})for(int hz:{20,60,120}){
  Game swamp(74209);swamp.activateField(WorldLocation::Swamp);
  swamp.player={53.6859f,25.1141f};
  const V start={52.1563f,25.1453f};
  swamp.enemies={swamp.makeEnemy(4009,MarshLight,start)};
  auto& light=swamp.enemies.front();
  light.abilityCd=30;
  if(winding)light.windup=.005f;
  const float before=light.hp;
  check(swamp.canSeePlayer(light)&&swamp.attack(start-swamp.player)&&light.hp==before,
        "root leaves the hero visible but stops the sword");
  const float hp=swamp.hp;
  // A full 20 Hz frame includes enough time to walk clear of the root.
  // Check the blocked instant and the actual origin of the next swing.
  auto blocked=swamp;
  blocked.update(.005f,{},false);
  check(blocked.hp==hp&&blocked.enemies.front().windup<=0&&
        !blocked.clearStrikeLane(blocked.enemies.front(),blocked.enemies.front().pos,blocked.player),
        "root blocks a new attack and an incoming blow");
  float windupAt=-1;
  for(int i=0;i<3*hz&&swamp.hp==hp;i++){
   swamp.update(1.f/hz,{},false);
   if(i==0)check(swamp.hp==hp,"no damage through the willow on the first frame");
   if(light.windup>0&&windupAt<0){
    windupAt=(i+1.f)/hz-(meleeWindup(light.type)-light.windup);
    check(swamp.clearStrikeLane(light,light.pos,swamp.player)&&distance(light.pos,start)>.01f&&
          windupAt+.00005f>=distance(light.pos,start)/enemySpeed(light.type),
          "the first new swing begins after the sidestep clears the root");
   }
  }
  check(std::abs(windupAt-(winding?.2375f:.0125f))<.004f,"the sidestep does not cost a full frame");
  check(swamp.hp<hp&&distance(light.pos,start)>.01f&&swamp.weaponContactBlock(light.pos-swamp.player,MeleeCoverPadding)>1,
        "enemy steps around the root and strikes from a clear position");
 }
}

void spellCoverTests(){
 // Both victims fit within the blast. The rock only shields the far one.
 for(Spell s:{Spell::Fireball,Spell::LightningOrb}){
  Game g;g.enemies.clear();g.props={{{30,30},1,1}};g.player={26.5f,30};g.learnedSpells=AllSpells;
  const V face{30-propRadius(1)-.18f,30};
  const V farSide{30+propRadius(1)+enemyInfo(0).radius+.016f,30};
  const V exposed=face+V{0,enemyInfo(0).radius+.31f};
  for(auto p:{farSide,exposed})g.enemies.push_back(g.makeEnemy(410+int(g.enemies.size()),0,p));
  auto& covered=g.enemies.front();auto& flank=g.enemies.back();
  check(g.enemyPositionClear(farSide,covered.radius())&&g.enemyPositionClear(exposed,flank.radius())&&
        distance(face,farSide)<spellDefinition(s).radius+covered.radius(),"splash reaches both positions without cover");
  check(g.chooseSpell(s)&&g.spell({1,0}),"launch towards the rock");
  g.updateFireballs(.7f);
  check(covered.hp==covered.maxHp&&flank.hp<flank.maxHp&&g.combatImpacts.size()==1,
        "only the exposed victim receives damage and impact feedback");
  check(g.chooseSpell(Spell::FireRain)&&g.spell(farSide-g.player),"rain targets the far side directly");
  g.advanceAdvancedMagic(.5f);
  check(covered.hp<covered.maxHp,"overhead strikes still reach the ground behind the rock");
 }
 for(int hz:{144,198,234,327})for(auto spell:{Spell::Fireball,Spell::IceShard,Spell::LightningOrb}){
  Game g;g.enemies.clear();g.props.clear();g.player={30,30};g.learnedSpells=AllSpells;
  const auto& d=spellDefinition(spell);
  check(g.chooseSpell(spell)&&g.spell({1,0}),"cast into open terrain");
  const int end=int(std::ceil(double(d.range)*hz/d.speed));
  for(int n=1;n<end;n++)g.updateFireballs(1.f/hz);
  check(g.fireballs.size()==1&&g.explosions.empty(),"projectile survives until its last step");
  g.updateFireballs(1.f/hz);
  check(g.fireballs.empty()&&g.explosions.size()==1&&std::abs(distance(g.player,g.explosions[0].pos)-d.range)<.001f,
        "the blast happens at the range limit without an extra step");
 }
}

void venomRangeTests(){
 for(bool guarding:{false,true})for(bool moving:{false,true})for(bool inRange:{false,true}){
  Game g;g.props.clear();g.enemies.clear();g.equipment[2]=item(Kind::Shield);
  const V before={20,20};g.player=before-V{moving?.21f:0.f,0};
  if(guarding)check(g.holdShield({-1,0}),"guard before venom impact");
  g.venomGlobs.push_back({before-V{.6f,0},{6,0},inRange?.21f:.02f,10,700});
  g.updateVenomGlobs(.05f,before,false,0);
  check(g.venomGlobs.empty()&&(g.hp<g.maxHp())==(inRange&&!guarding),"venom only hits during its remaining flight");
  check(shieldDurability(g.equipment[2])==10-int(guarding&&inRange),"expired venom never costs a shield use");
 }
}

void leechApproachTests(){
 Game map(12593);map.activateField(WorldLocation::Swamp);
 // Two lines at the same obstacle. One permits a shorter bite, the other
 // needs a sidestep even though the target can be seen clearly.
 for(int hz:{20,30,60,144})for(bool detour:{false,true}){
  auto g=map;
  g.player=detour?V{55.2754326f,93.8060913f}:V{54.5046692f,94.5046692f};
  const V start=detour?V{56.0255508f,94.6574707f}:V{55.3238182f,95.2614746f};
  g.enemies={g.makeEnemy(4040,MarshLeech,start)};
  auto& leech=g.enemies.front();leech.abilityCd=30;
  check(g.walkable(g.player)&&g.canSeePlayer(leech)&&g.enemyPositionClear(start,leech.radius(),0),
        "the leech sees the hero beside the obstacle");
  const float hp=g.hp;
  int bites=0;bool valid=true;
  for(int n=0;n<4*hz&&g.hp==hp;++n){
   const auto before=leech.windup;
   g.update(1.f/hz,{},false);
   if(before<=0&&leech.windup>0)++bites;
   valid&=g.enemyPositionClear(leech.pos,leech.radius()-.0002f,0);
  }
  check(valid&&g.hp<hp&&bites==1&&distance(leech.pos,g.player)<marsh_leech::BiteContact,
        "the leech finds a legal bite on its first attempt without crossing the obstacle");
 }
 // A thin wet wedge fits between regularly spaced route samples and
 // even the first nominal 120 Hz step. At 25 Hz it stopped a real chase.
 const V corner{86.6214294f,22.7037563f},across=corner-V{0,.5f};
 for(int hz:{20,25,30,60,144}){
  auto g=map;g.player={98.1798706f,19.7f};
  g.enemies={g.makeEnemy(4011,MarshLeech,corner)};
  auto& e=g.enemies.front();
  check(g.enemyPositionClear(corner,e.radius(),0)&&g.enemyPositionClear(across,e.radius(),0)&&
        !g.clearEnemySegment(corner,across,e.radius())&&!g.clearEnemySegment(across,corner,e.radius()),
        "both approaches to the narrow strip of water are blocked");
  g.rememberPursuitTarget(e,g.player);e.patrolWait=12;
  const float hp=g.hp;
  bool grounded=true;
  for(int n=0;n<15*hz&&g.hp==hp;++n){
   const V before=e.pos;
   g.update(1.f/hz,{},false);
   grounded&=g.enemyPositionClear(e.pos,e.radius(),0)&&!marsh::crossesWater(before,e.pos,e.radius());
  }
  check(grounded&&g.hp<hp,"the pursuer rounds the wet tip instead of repeatedly selecting a blocked leg");
 }
}

void heroGlancingContactTests(){
 Game base;base.enemies.clear();base.props.clear();base.shrines={};
 base.location=base.fieldLocation=WorldLocation::Desert;
 base.player={30,30};
 for(V dir:{V{1,0},normalized(V{1,1}),normalized(V{-1,-1})})for(float side:{-1.f,1.f}){
  const V normal=rotateAbilityDirection(dir,side*1.14f);
  auto& chest=base.chests[0];
  chest.location=base.location;
  chest.pos=base.player+dir*.068f+normal*(ChestRadius+HeroBodyRadius);
  for(bool roll:{false,true}){
   auto go=[&](int parts){
    auto game=base;
    if(roll)check(game.startRoll(dir),"begin a glancing dodge");
    for(int i=0;i<parts;++i)game.update(.05f/parts,dir,false);
    check(game.walkable(game.player)&&distance(game.player,base.player)>.16f,
          "a glancing approach follows the chest and stays outside its footprint");
    return game.player;
   };
   const auto reference=go(10);
   for(int n:{1,2,4})
    check(distance(go(n),reference)<.001f,"a nearby obstacle deflects a walk or roll equally across frame splits");
  }
 }
}

// Start on the actual terrain and follow the same input through a
// contact. A legal end position alone does not detect catching a post,
// losing part of a roll, or stopping at a joint between support circles.
void bankMovementTests(){
 // A final fraction of a roll is shorter than one display pixel. Its
 // stored endpoint must satisfy the same check as the next saved pose.
 for(bool ridge:{false,true}){
  Game g(29311);
  g.activateField(ridge?WorldLocation::Ridge:WorldLocation::Volcano);
  g.ridgeLight={true,true,true};
  const V start=ridge?V{56.02848816f,75.08153534f}:V{2.483089924f,13.17638302f};
  const V dir=ridge?V{-.6316471696f,.7752559781f}:V{.1784730703f,.9839448333f};
  V tail{};
  const auto end=g.travelEnd(start,dir*(ridge?.00031f:.000011f),terrain_height::Travel::Surface,&tail);
  check(g.walkable(start)&&g.walkable(end)&&distance(end,start)<.00034f,
        "rounding a tangent step cannot put the hero inside a rock or the back post");
 }
 struct Route{WorldLocation field;int seed;V from,heading;double duration;bool roll;V end;bool sprint=true,boost=false,boots=true;};
 constexpr auto ridgeMap=WorldLocation::Ridge,bog=WorldLocation::Swamp;
 const Route routes[]={
  // Holding a pair of movement keys yields an exact world axis.
  // Glancing along the water must still preserve the rest of each step.
  {WorldLocation::Volcano,521051,{49.870693f,77.032181f},{0,1},.4,true,{49.906f,79.821f},false},
  {WorldLocation::Volcano,521051,{49.517597f,75.863350f},{0,1},.72,false,{49.905f,78.487f},false},
  {bog,521051,{77.655304f,76.827225f},{0,-1},.4,true,{77.59f,74.123f},false},
  {bog,521051,{102.887192f,93.339203f},{1,0},.72,false,{105.261f,93.868f},false},
  {bog,521051,{47.764339f,93.835922f},{-1,0},.4,true,{44.965f,93.839f},false},
  {ridgeMap,521051,{84.720154f,58.033058f},{0,-1},.72,false,{84.670f,55.307f},false},
  {ridgeMap,521051,{54.821205f,85.88768f},{-1,0},.4,true,{52.468f,85.795f},false},
  // Near the far bank a float step can round back onto the shore.
  // Then brush a trunk at a bend and pass the brace of the front post.
  {bog,961202,{119.2536316f,129.5820618f},{1,0},.72,false,{124.069f,129.596f},true,true,false},
  {bog,961202,{43.4457893f,132.0163422f},{-1,0},.72,false,{38.63f,132.026f},true,true,false},
  {bog,925387,{54.4251556f,129.6218567f},{-1,0},.72,false,{50.563f,130.39f},true,true,false},
  {ridgeMap,961202,{59.39379f,74.62952f},{0,1},.72,false,{59.981f,78.93f},true,true,false},
  // Run along the long diagonal side of a front timber in both directions.
  // A rounded contact must not discard one component of an entire step.
  {ridgeMap,12593,{55.3137474f,76.1261444f},{1,1},.66,false,{57.856f,78.872f}},
  {ridgeMap,12593,{59.5875969f,80.4000015f},{-1,-1},.78,false,{56.294f,77.310f}},
  {ridgeMap,147931,{55.5497208f,75.5931854f},{1,1},.69,true,{56.999f,78.016f}},
  {ridgeMap,147931,{55.8550797f,76.475769f},{1,1},.78,false,{58.757f,79.773f}},
  {ridgeMap,147931,{56.2992554f,77.5761795f},{1,-1},.72,true,{56.55f,76.25f}},
  {ridgeMap,147931,{67.238007f,62.914002f},{1,1},.913,false,{69.85f,66.525f}},
  {ridgeMap,147931,{66.925003f,63.967003f},{1,-1},.855,false,{69.143f,61.601f}},
  {ridgeMap,147931,{58.297001f,74.598f},{-1,-1},.672,true,{56.67f,73.402f}},
  {bog,31193,{36.273003f,115.634003f},{1,1},.395,false,{37.783f,116.556f}},
  {bog,31193,{16.987f,89.190002f},{1,1},.745,false,{18.302f,92.384f}},
  {bog,31193,{65.621002f,37.583f},{1,1},.867,false,{65.775f,38.307f}},
  {bog,58982,{62.544003f,65.466003f},{-1,1},.917,true,{62.591f,66.076f}},
  // A roll can finish in a gap narrower than the last rounded step.
  {bog,29311,{19.1760807f,112.5325241f},{-1,-1},1.346,true,{18.743f,111.783f}},
  {bog,29311,{17.31725311f,110.9806595f},{1,1},.622,true,{18.262f,111.812f}},
  // Carry the rest of the stride over the join, or up to the next
  // support when the outer map edge has stopped one axis of motion.
  {bog,75231,{31.98814392f,22.53123665f},{1,-1},.609,false,{35.158f,20.479f},true,true},
  {bog,147931,{22.55361938f,141.1833344f},{1,1},.855,false,{24.351f,141.322f},false},
  {bog,147931,{126.884552f,34.22462845f},{-1,-1},.823,false,{126.375f,33.715f}},
  // A direct approach must stop. A nearby off-centre approach can
  // still brush past the tree, even when each slide is sub-pixel.
  {WorldLocation::Forest,39177,{43.66285706f,90.11652374f},{1,-1},1.193,true,{43.9718f,89.8075f}},
  {WorldLocation::Forest,39177,{122.4465866f,5.557787895f},{1,-1},.94,false,{122.3626f,4.9131f}}
 };
 for(const auto& route:routes){
  Game start(route.seed);
  if(route.field!=start.location)start.activateField(route.field);
  start.enemies.clear();start.ridgeLight={true,true,true};
  start.player=route.from;
  if(route.boost)start.speedSeconds=33;
  check(start.walkable(start.player)&&(!route.sprint||!route.boots||start.quickTransfer({Place::Bag,3})),"begin the route on dry ground with the intended equipment");
  V reference{};
  for(int hz:{360,20,24,30,45,59,60,72,144,165,240,0}){
   auto game=start;
   if(route.roll)check(game.startRoll(route.heading),"roll toward a post or bank");
   bool clear=true;
   int n=0;
   for(double left=route.duration;left>1e-7;){
    constexpr int mixed[]={20,132,27,51,60,78,33};
    const double dt=std::min(left,1./(hz?hz:mixed[n++%7]));
    game.update(float(dt),route.heading,false,route.sprint);left-=dt;
    clear=clear&&game.walkable(game.player);
   }
   if(hz==360)reference=game.player;
   check(clear&&distance(game.player,route.end)<.04f&&distance(game.player,reference)<.025f,
         "keep legal footing and consistent travel at a post, curve or meeting of two supports");
  }
 }
}

void terrainStrideTests(){
 bankMovementTests();
 // Sample the continuous hill surface between frames. The last route
 // crosses the watershed between the two volcanic rivers.
 auto route=[](WorldLocation realm,V start,V input,float span,bool boots,bool run){
  Game state(12593);state.activateField(realm);state.enemies.clear();state.props.clear();state.shrines={};
  state.player=start;state.equipment[4]=boots?item(Kind::Boots):Item{};
  state.animation.runBlend=run?1.f:0.f;
  const float expected=span*(boots?BootsSpeed:WalkSpeed)*(run?RunMultiplier:1.f);
  V reference{};
  for(int hz:{240,20,30,59,144,360}){
   auto g=state;double distanceWalked=0;
   for(double left=span;left>1e-8;){
    const double dt=std::min(left,1./hz);
    const V from=g.player;
    g.update(float(dt),input,false,run);left-=dt;
    const int steps=std::max(1,int(std::ceil(distance(from,g.player)/.012f)));
    V prev=from;
    for(int i=1;i<=steps;i++){
     V next=i==steps?g.player:from+(g.player-from)*(float(i)/steps);
     distanceWalked+=g.surfaceDistance(prev,next);prev=next;
    }
   }
   if(hz==240)reference=g.player;
   check(g.walkable(g.player)&&distance(g.player,reference)<.0006f&&std::abs(distanceWalked-expected)<.001,
         "uphill, downhill and across the ridge a stride spends its distance on the surface");
  }
 };
 route(WorldLocation::Forest,{65.54f,82.67f},{0,-1},2.85f,true,false);
 route(WorldLocation::Volcano,{27.46f,115.92f},{1,0},1.87f,true,true);
 // Sprint obliquely into the curved edge north of the owl's perch.
 // The hero should keep sliding around it even on a long frame.
 V edge{};
 for(int hz:{360,20,24,30,72,144}){
  Game g(32572);g.activateField(WorldLocation::Ridge);g.ridgeLight={true,true,true};g.enemies.clear();
  g.player={111.578453f,21.796522f};g.equipment[4]=item(Kind::Boots);
  for(double left=.598;left>1e-8;){
   const double dt=std::min(left,1./hz);
   g.update(float(dt),{-1,-1},false,true);left-=dt;
  }
  if(hz==360)edge=g.player;
  check(g.walkable(g.player)&&g.player.y<19.56f&&distance(g.player,edge)<.009f,
        "an oblique sprint follows the same bend beside the roost at every update rate");
 }
 Game game(12593);
 auto inlet=[&](WorldLocation location,V p,V dir,float span,V witness){
  game.activateField(location);
  const V delta=normalized(dir)*span;
  const V wanted=p+terrain_height::step(location,p,delta);
  check(game.walkable(p)&&game.walkable(wanted)&&!game.heroTerrainClear(witness),
        "a shallow inlet separates two legal positions");
  const V at=game.travelEnd(p,delta);
  check(game.walkable(at)&&distance(at,wanted)>.00005f,
        "an axis slide cannot skip over an inlet between two dry tips");
  for(int n=1;n<24;n++)
   check(game.heroTerrainClear(p+(at-p)*(n/24.f)),"a redirected step stays on solid terrain");
 };
 inlet(WorldLocation::Volcano,{27.498158f,19.498161f},{-1,-1},.107f,{27.458752f,19.458756f});
 inlet(WorldLocation::Swamp,{72.345627f,39.208458f},{1,1},.076f,{72.366898f,39.229729f});
 inlet(WorldLocation::Ridge,{69.878319f,58.656765f},{1,-1},.076f,{69.892868f,58.64222f});
 game.ridgeLight={true,true,true};
 game.props.clear();
 auto skirt=[&](V at,float radius,float side){
  const V start=at+V{side*radius,-.081f-radius*std::sqrt(1-side*side)};
  auto go=[&](int hz){
   V p=start;
   const float stride=3.8f/hz;
   for(float left=.45f;left>.0000001f;left-=stride)
    p=game.travelEnd(p,{0,std::min(stride,left)});
   check(game.walkable(p)&&distance(p,at)>=radius&&distance(p,start)>.18f,
         "a round shoreline or stair post redirects oblique travel");
   return p;
  };
  const V end=go(20);
  for(int hz:{30,60,144,240})check(distance(go(hz),end)<.005f,"walking along a round edge is stable across frame rates");
 };
 for(int i=0;i<4;i++)skirt(ridge::stairPost(i),ridge::StairPostRadius+HeroBodyRadius,.35f);
 game.activateField(WorldLocation::Desert);
 game.props.clear();
 skirt(DesertOasis,OasisRadius+HeroBodyRadius,.8f);
 auto bank=[&](WorldLocation realm,int type,V from,V delta,V witness){
  game.activateField(realm);game.ridgeLight={true,true,true};
  game.enemies.clear();game.enemies.push_back(game.makeEnemy(300,type,from));
  auto& e=game.enemies.front();const V to=from+delta;
  check(game.enemyPositionClear(from,e.radius(),0)&&game.enemyPositionClear(to,e.radius(),0)&&
        game.blockedGround(witness,e.radius()),"a narrow blocked wedge separates two valid monster positions");
  check(!game.clearEnemySegment(from,to,e.radius())&&!game.clearEnemySegment(to,from,e.radius()),
        "the pathfinder rejects a bank crossing in either direction");
  check(game.chargeObstacleTime(e,delta)<=1,"a rushing monster stops before a narrow bank");
  if(length(delta)<.05f){
   const V expected=from+terrain_height::step(realm,from,delta);
   game.moveEnemies(.008f,{delta*125.f});
   check(game.enemyPositionClear(e.pos,e.radius(),0)&&distance(e.pos,expected)>.0005f,
         "a physical substep cannot cross a blocked bank");
  }
 };
 bank(WorldLocation::Volcano,FireImpType,{22.63344f,45.653446f},normalized(V{1,1})*.012f,{22.637f,45.657f});
 bank(WorldLocation::Volcano,CinderhornType,{26.538872f,19.62484f},normalized(V{1,1})*.54f,{26.849115f,19.935083f});
 bank(WorldLocation::Ridge,SlateIbex,{100.848305f,40.82058f},{.041f,0},{100.86624f,40.82058f});
}

void ridgeCoverTests(){
 Game g(12593);g.activateField(WorldLocation::Ridge);g.enemies.clear();
 const V approach{46.070614f,92.28577f},escape{45.567886f,96.90751f};
 check(!g.owlFlightLane(approach,escape)&&!g.owlFlightLane(escape,approach),
       "an owl cannot cut the corner of closed solar ice");
 g.ridgeLight={true,true,true};
 check(g.owlFlightLane(approach,escape),"the same flight lane opens after melting the ice");
 check(!g.clearEnemySegment({37.93496f,94.785835f},{37.820038f,98.88722f},0),
       "sight cannot slip through the curved edge of a stair post");
 const V bank{55.545746f,72.96229f},deck{56.556725f,77.20757f};
 const float first=g.solidContact(bank,deck-bank,0);
 check(first>.32f&&first<.36f,"a ray grazing two bridge supports stops at the first one");
 // Both archer and target stand on legal tiles. Move the entire shot
 // a little sideways for the unprotected control.
 for(float shift:{0.f,.1f}){
  const V start{38.14275f+shift,94.7071f},target{37.636528f+shift,99.078896f};
  const V line=target-start;
  check(g.walkable(start)&&g.enemyPositionClear(target,enemyInfo(SlateIbex).radius,0),
        "both ends of a shot past the stairs are playable");
  check((g.arrowObstruction(start,line)<=1)==(shift==0),"a grazing arrow tests the exact post radius");
  for(int hz:{20,31,60,90,144,240}){
   g.player=start;
   g.enemies={g.makeEnemy(4102,SlateIbex,target)};
   const float hp=g.enemies.front().hp;
   g.arrows={Arrow{start,normalized(line)*20.f,length(line)+.4f,23}};
   for(int frame=0;frame<hz&&!g.arrows.empty();frame++)g.updateArrows(1.f/hz);
   check(g.arrows.empty()&&(g.enemies.front().hp<hp)==(shift!=0),
         "the same grazing shot is blocked or clear at every frame rate");
  }
 }
}

void enemyEdgeContactTests(){
 // A support close to the cliff can push an enemy out of the playable
 // rectangle by less than the contact solver's stopping tolerance.
 Game g(13894);g.activateField(WorldLocation::Volcano);
 g.enemies.clear();g.props={{{3.5652323f,12.97898f},14,1}};
 g.player={2.1733351f,13.271003f};
 const float edge=MapWalkMin+enemyInfo(LavaSalamanderType).radius;
 g.enemies.push_back(g.makeEnemy(817,LavaSalamanderType,{edge,13.9f}));
 for(int frame=0;frame<32;++frame){
  g.moveEnemies(.05f,{{-.75f,-2.5f}});
  const auto& enemy=g.enemies.front();
  check(g.enemyPositionClear(enemy.pos,enemy.radius(),0),"salamander keeps both clearances when pressing between the field edge and a rock");
 }
 const V saved=g.enemies.front().pos;
 g.ensureEnemyFooting();
 check(distance(saved,g.enemies.front().pos)==0&&saved.x==edge&&saved.y<13.8f,
       "load preserves a saved pose at the contact between the cliff and the rock");
}
void fieldArrivalTests(){
 constexpr V gates[]{ForestArrival,DesertArrival,VolcanoArrival,marsh::Arrival,ridge::Arrival};
 for(auto mode:{Difficulty::Easy,Difficulty::Normal,Difficulty::Hard}){
  Game expedition(12593,mode);
  for(int i=0;i<5;i++){
   check(expedition.activateField(FieldRealms[i]),"enter the next field for the first time");
   auto g=expedition;
   if(i)g.resetFieldArrival(gates[i]);
   const float hp=g.hp;
   bool safe=distance(g.player,gates[i])<.001f&&g.walkable(g.player);
   for(const auto& actor:g.enemies)
    safe&=distance(actor.home,g.player)>EnemySightRange+PatrolRadius;
   for(int frame=0;frame<100;frame++)g.update(.04f,{},false);
   for(const auto& actor:g.enemies)safe&=actor.behavior!=EnemyBehavior::Chase;
   check(safe&&g.hp==hp,"reading the arrival notice cannot start a fight");
   if(g.inRidge()){
    const auto* lynx=g.findEnemy(5100);
    check(lynx&&lynx->type==FrostLynx&&g.enemyPositionClear(lynx->home,lynx->radius()),
          "the lynx still lives on the approach to the first mirror");
    g.player=ridge::Arrival+(ridge::StairFoot-ridge::Arrival)*.46f;
    check(lynx&&g.walkable(g.player)&&g.canSeePlayer(*lynx),"the lynx can spot a traveler on the trail above the refuge");
   }
  }
 }
}
void fieldCollisionTests(){
 fieldArrivalTests();
 enemyEdgeContactTests();
 ridgeCoverTests();
 terrainStrideTests();
 heroGlancingContactTests();
 leechApproachTests();
 combatObstacleTests();
 spellCoverTests();
 venomRangeTests();
 for(auto realm:{WorldLocation::Forest,WorldLocation::Desert,WorldLocation::Volcano,WorldLocation::Swamp,WorldLocation::Ridge}){
  Game field;field.activateField(realm);
  for(const auto& e:field.enemies)for(const auto& chest:field.chests)if(chest.location==realm){
   check(distance(e.home,chest.pos)>=e.radius()+ChestRadius,"patrol anchors keep the whole body clear of treasure");
  }
  field.ridgeLight={true,true,true};
  for(auto& chest:field.chests)if(chest.location==realm){
   for(bool opened:{false,true}){
    chest.opened=opened;
    const V c=chest.pos;
    check(!field.enemyPositionClear(c,.4f)&&!field.clearEnemySegment(c-V{1.5f,0},c+V{1.5f,0},.4f),
          "closed and open chests block both AI placement and paths");
    for(V dir:{V{1,0},normalized(V{1,1}),normalized(V{-1,1})}){
     const V contact=c+dir*(ChestRadius+HeroBodyRadius),start=contact+dir*.088f;
     if(!field.walkable(start)||!field.walkable(contact+dir*.0001f))continue;
     for(int hz:{20,60,144}){
      V p=start;
      for(int tick=0;tick<6;++tick)p=field.travelEnd(p,dir*(-WalkSpeed/hz));
      check(field.walkable(p)&&distance(p,contact)<.001f,
            "a head-on approach takes the last clear part of the stride without sliding sideways");
     }
    }
    int approaches=0;
    for(V dir:{V{1,0},V{-1,0},V{0,1},V{0,-1}}){
     Enemy e=field.makeEnemy(300,0,c+dir*1.6f);
     if(!field.enemyPositionClear(e.pos,e.radius())||!field.walkable(e.pos))continue;
     ++approaches;
     field.player=e.pos;
     field.move(dir*-3.2f);
     check(field.walkable(field.player)&&distance(field.player,c)>=ChestRadius+HeroBodyRadius&&
           distance(field.player,e.pos)<1.f,"a long movement cannot skip a chest or put the hero's feet inside");
     field.enemies={e};
     for(int frame=0;frame<8;++frame){
      field.moveEnemies(.05f,{dir*-3.f});
      check(distance(field.enemies[0].pos,c)>=ChestRadius+e.radius(),"ordinary enemy movement stops at the chest");
     }
    }
    check(approaches>0,"test reaches each actual chest");
   }
  }
  if(field.inDesert()){
   auto charger=field.makeEnemy(301,BoarType,DesertOasis-V{4,0});
   field.enemies.clear();
   check(field.chargeObstacleTime(charger,{8,0})<.15f,"charge stops at the near bank of the oasis");
   charger.pos=DesertFountains[0]-V{3,0};
   check(field.chargeObstacleTime(charger,{6,0})<.25f,"charge stops before the desert fountain");
  }
  if(field.inMarsh()){
   for(const auto& p:field.props)if(p.type==MarshFishingHut||p.type==MarshPropStart+5){
    const auto& supports=marsh_footprints::profiles[p.type-MarshPropStart];
    for(int i=0;i<supports.count;i++){
     const auto f=supports.feet[i];
     const float scale=p.type==MarshFishingHut?marsh::hutArtSize(p.size):p.size;
     const float u=(f.x-90)*scale/40,v=(f.y-208)*scale/20;
     const V foot=p.pos+V{u+v,v-u}*.5f;
     check(!field.walkable(foot)&&!field.enemyPositionClear(foot,.4f),"painted piles and net posts are solid at ground level");
     check(field.solidContact(foot,{.1f,0},.06f)==0,"offset marsh support also blocks projectiles");
    }
   }
   const V dir=normalized({1,-1});
   auto large=field.makeEnemy(302,7,marsh::MillSluice);
   large.pos=marsh::MillSluice+dir*(propRadius(MarshSluice)+large.radius()+.055f);
   check(field.enemyPositionClear(large.pos,large.radius()),"large creature can stand on the dry side of the sluice");
   field.enemies={large};
   for(int step=0;step<24;step++){
    field.moveEnemies(1.f/120,{dir*-3.2f});
    const V at=field.enemies.front().pos;
    check(!marsh::deep(at,large.radius())&&distance(at,marsh::MillSluice+V{.5f,-1.3f})>=large.radius()+.1f,
          "the sluice cannot displace an enemy into the pond or trap it inside a pier");
   }
  }
  if(field.inMarsh()||field.inRidge()){
   // A resting monster is pressed against a real bank / cliff by its neighbour.
   const V edge=field.inMarsh()?V{18,5.92786f}:V{105.6f,19};
   const V push=field.inMarsh()?V{0,1}:V{-1,0};
   auto a=field.makeEnemy(303,0,edge);
   auto b=field.makeEnemy(304,0,edge-push*(2*a.radius()+.003f));
   check(field.enemyPositionClear(a.pos,a.radius())&&field.enemyPositionClear(b.pos,b.radius()),"crowd starts on solid ground");
   field.enemies={a,b};
   for(int frame=0;frame<10;frame++){
    field.moveEnemies(.05f,{{},push*3});
    for(auto& e:field.enemies)check(field.enemyPositionClear(e.pos,e.radius(),0),"crowd cannot push a monster over an edge");
    check(distance(field.enemies[0].pos,field.enemies[1].pos)>=a.radius()+b.radius()-.001f,"neighbour yields at the edge");
   }
  }
 }
}
