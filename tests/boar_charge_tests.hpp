#pragma once
Game boarArena(){
 Game g;g.props.clear();g.enemies.clear();g.forage.clear();g.player={20,20};
 g.enemies.push_back({91,BoarType,{16,20},{16,20},88,88});g.enemies[0].boarChargeCd=0;
 return g;
}
void launchBoar(Game& g){
 for(int frame=0;frame<50&&g.enemies[0].boarCharges==0;frame++)g.update(.02f,{},false);
 check(g.enemies[0].boarRush>0&&g.enemies[0].boarCharges==1,"boar launches after its real AI preparation");
}
// Compare both sides of a grazing charge, including a shot launched after
// the hero dodged through the attacker. Keep the end of each run inclusive.
void rushEdgeTests(){
 auto field=boarArena();field.shrines={};
 field.level=15;field.learnedSpells=spellBit(Spell::Fireball);field.selectedSpell=Spell::Fireball;
 field.player={96,57};
 Game caldera(124561);check(caldera.activateField(WorldLocation::Volcano),"open the cinderhorn fountain lane");
 caldera.level=15;caldera.hp=caldera.maxHp();
 for(int hz:{20,60,144,480})for(float edge:{-.00012f,0.f,.00012f}){
  const float dt=1.f/hz;
  for(bool flank:{false,true}){
   auto g=field;auto& e=g.enemies.front();
   e.pos=e.home=g.player;e.boarDirection={1,0};e.boarRush=BoarChargeDuration;e.boarCharges=1;
   const float reach=BoarChargeSpeed*e.boarRush,body=e.radius()+HeroBodyRadius+edge;
   g.player=e.pos+(flank?V{reach*.643f,body}:V{reach+body,0});
   e.boarAim=e.pos+V{reach,0};
   for(int i=0;i<hz&&e.boarRush>0;++i)g.update(dt,{},false);
   check(e.boarRecovery>0&&e.boarHit==(edge<=0)&&(g.hp<field.hp)==e.boarHit,
         "a boar touches the hero only on the occupied side of the rush boundary");
  }
  {
   auto g=field;auto& e=g.enemies.front();
   e.boarDirection={-1,0};e.boarAim=g.player;e.boarRush=.175f;e.boarCharges=1;e.boarHit=true;
   const float lead=(BoarChargeSpeed-FireballSpeed)*e.boarRush+edge;
   e.pos=e.home=g.player+V{lead,0};
   check(g.spell(e.boarDirection),"launch a fireball ahead of a running boar");
   for(int i=0;i<hz&&e.boarRush>0;++i)g.update(dt,{},false);
   check((g.enemies[0].hp<field.enemies[0].hp)==(edge<=0)&&g.fireballs.empty()==(edge<=0),
         "a charging boar must catch up to a projectile before triggering the impact");
  }
  {
   auto g=caldera;
   // The line from here grazes the fountain at (17,41).
   const V axis{-.877012312f,-.480467886f};
   const V origin=V{17.8187408f,43.3322144f}-V{-axis.y,axis.x}*edge;
   g.player=origin+axis*6.24f;
   g.enemies={g.makeEnemy(898,CinderhornType,origin)};
   auto& e=g.enemies[0];e.boarChargeCd=0;
   check(g.prepareCharge(e,.02f,g.canSeePlayer(e,g.player),distance(g.player,origin))==(edge>0),
         "a cinderhorn plans a rush only if its body can clear the fountain");
   // The hero can still step behind cover during an existing windup.
   e.boarWindup=.076f;e.boarAim=g.player;e.boarDirection=axis;
   for(int i=0;i<hz&&!e.boarRecovery;++i)g.update(dt,{},false);
   check(e.boarRecovery>0&&e.boarHit==(edge>0)&&(g.hp<caldera.hp)==e.boarHit,
         "the rush follows the same tangent used to check cover before the warning");
  }
 }
}

// An impact between moving bodies has one contact time in world space.
// Reversing the enemy list must not let one runner cross the midpoint.
void simultaneousRushTests(){
 auto field=boarArena();
 field.shrines={};field.enemies.clear();field.player={60,48};
 for(int type:{BoarType,CinderhornType,SlateIbex,FrostLynx})
 for(bool reverse:{false,true})for(int hz:{20,32,60,144,240}){
  Game g=field;
  const auto& spec=chargeProfile(type);
  const float half=g.makeEnemy(70,type,{}).radius()+Game::EnemySeparation*.5f;
  constexpr float contact=.0732f;
  for(int id:{70,71}){
   const float sign=id==70?1.f:-1.f;
   auto foe=g.makeEnemy(id,type,{60-sign*(half+spec.speed*contact),40});
   foe.boarDirection={sign,0};foe.boarRush=spec.duration;
   g.enemies.push_back(foe);
  }
  if(reverse)std::reverse(g.enemies.begin(),g.enemies.end());
  std::vector<V> idle(g.enemies.size());
  for(int i=0;i<hz/5;++i)g.moveEnemies(1.f/hz,idle);
  for(auto& e:g.enemies){
   const float target=e.id==70?60-half:60+half;
   check(std::abs(e.pos.x-target)<.00004f&&std::abs(e.pos.y-40)<.00004f,
         "two rushes stop at shared contact independently of order and frame length");
   check(e.boarRush==0&&std::abs(e.boarRecovery-(spec.recovery+contact-float(hz/5)/hz))<.00004f,
         "both runners spend the same part of the frame recovering");
  }
 }
}
void boarChargeTests(){
 simultaneousRushTests();
 rushEdgeTests();
 for(int type:{SlateIbex,FrostLynx}){
  auto g=boarArena();g.location=WorldLocation::Ridge;g.player=ridge::Arena;
  g.enemies.front()=g.makeEnemy(91,type,g.player-V{4.2f,0});g.enemies.front().boarChargeCd=0;
  auto owl=g.makeEnemy(92,CopperOwl,g.player-V{2.15f,0});owl.owlFlight=ridge::Flight::Exposed;
  g.enemies.push_back(owl);
  check(g.chargeObstacleTime(g.enemies[0],{3,0})<=1,"a grounded owl blocks the charge lane");
  auto& flying=g.enemies.back();flying.owlFlight=ridge::Flight::Storm;flying.owlTarget=g.player-V{11,0};
  check(g.chargeObstacleTime(g.enemies[0],{3,0})>1,"an owl steering the storm leaves the ground lane clear");
  for(int step=0;step<60;step++)g.update(.02f,{},false);
  check(g.enemies[0].boarCharges==1&&g.enemies[0].boarHit&&g.hp<g.maxHp(),
        "the ibex and lynx can start and land a charge under a hovering owl");
  g.enemies.resize(1);g.hp=g.maxHp();
  auto& runner=g.enemies[0];runner=g.makeEnemy(91,type,g.player-V{6.4f,0});runner.boarChargeCd=0;
  const V start=runner.pos;g.update(.02f,{},false);
  check(!runner.chargeBusy()&&runner.pos.x>start.x,"short charges approach before committing beyond their reach");
  for(int step=0;step<150&&!runner.boarHit;step++)g.update(.02f,{},false);
  check(runner.boarCharges==1&&runner.boarHit&&g.hp<g.maxHp(),"the first rush reaches a stationary hero at the edge of sight");
 }
 for(int fps:{30,60,120}){
  auto g=boarArena();auto rng=g.rng,combat=g.combatRng;float startHp=g.hp;
  float expected=g.incomingDamage(float(g.enemies[0].damage()),DamageType::Physical)*2;
  V start=g.enemies[0].pos;g.update(1.f/fps,{},false);
  check(g.enemies[0].boarWindup>0&&distance(g.enemies[0].pos,start)<.0001f,"charge begins with stationary warning");
  for(int i=1;i<int(fps*1.5f);i++)g.update(1.f/fps,{},false);
  check(std::abs(startHp-g.hp-expected)<.001f,"charge inflicts exactly one double-damage hit at 30/60/120 Hz");
  check(std::abs(g.enemies[0].pos.x-start.x-BoarChargeSpeed*BoarChargeDuration)<.002f,"whole committed rush covers the same distance at every tested tick rate");
  check(g.enemies[0].boarCharges==1&&g.enemies[0].boarRush==0&&g.enemies[0].boarRecovery>0,"spent rush recovers without repeated hits");
  check(g.rng==rng&&g.combatRng==combat,"charge does not alter either loot or combat random stream");
 }
 auto g=boarArena();g.update(.05f,{},false);g.player={20,22};
 for(int i=0;i<9;i++)g.update(.05f,{},false);
 check(g.enemies[0].boarWindup>0&&distance(g.enemies[0].boarAim,g.player)<.001f,"preparation tracks the current target");
 while(!g.enemies[0].boarRush)g.update(.01f,{},false);
 V heading=g.enemies[0].boarDirection,start=g.enemies[0].pos;
 check(distance(heading,normalized(g.player-start))<.001f,"release aims at current position instead of an old target");
 g.player={20,25};g.update(.05f,{},false);
 check(distance(heading,g.enemies[0].boarDirection)<.0001f&&std::abs(distance(start,g.enemies[0].pos)-BoarChargeSpeed*.05f)<.001f,"rush keeps its direction and moves much faster than walking");
 for(int i=0;i<15;i++)g.update(.05f,{},false);
 check(g.hp==g.maxHp(),"sidestepping after release avoids the charge");
 g=boarArena();launchBoar(g);g.player=g.enemies[0].pos+g.enemies[0].boarDirection*1.12f;
 check(g.startRoll({0,1}),"dodge starts immediately before contact");g.update(.02f,{},false);
 check(g.hp==g.maxHp()&&g.enemies[0].boarHit,"protected roll consumes the single charge contact without damage");
 g=boarArena();launchBoar(g);g.player=g.enemies[0].pos+g.enemies[0].boarDirection*1.12f;
 g.startRoll({0,1});g.rollRemaining=.08f;g.update(.02f,{},false);
 check(g.hp<g.maxHp(),"late roll outside protection does not negate charge damage");
 // A moving hero crosses the boar segment between endpoints; relative sweep must hit.
 g=boarArena();auto& crossing=g.enemies[0];crossing.boarRush=.5f;crossing.boarDirection={1,0};crossing.boarAim={20,20};
 g.advanceCharge(crossing,.2f,{17,18},{17,22},false,0);
 check(g.hp<g.maxHp()&&crossing.boarHit,"relative sweep detects a hero crossing the rush between frames");
 for(int obstacle=0;obstacle<4;obstacle++){
  g=boarArena();launchBoar(g);float stop=18;
  if(obstacle==0)g.props.push_back({{stop,20},6,1});
  if(obstacle==1)g.chests[0].pos={stop,20};
  if(obstacle==2){g.enemies.push_back({92,1,{stop,20},{stop,20},100,100});g.enemies[1].attack=100;g.enemies[1].windup=100;}
  if(obstacle==3){g.enemies[0].pos={MapWalkMax-1,20};g.player={MapWalkMax,20};stop=MapWalkMax;}
  V at=g.enemies[0].pos;
  for(int i=0;i<15;i++)g.update(.05f,{},false);
  check(g.enemies[0].boarRush==0,"scenery, chest, living enemy and map boundary stop an active rush");
  check(g.enemies[0].pos.x<stop&&distance(at,g.enemies[0].pos)<3,"charge cannot tunnel through blocking objects");
  if(obstacle<3)check(g.hp==g.maxHp(),"hero behind the blocker is not trampled");
 }
 for(int obstacle=0;obstacle<3;obstacle++){
  g=boarArena();launchBoar(g);float gap=g.enemies[0].radius()+.002f+(obstacle==0?propRadius(6):obstacle==1?ChestRadius:enemyInfo(1).radius);
  V behind=g.enemies[0].pos-V{gap-.00002f,0},start=g.enemies[0].pos;
  if(obstacle==0)g.props.push_back({behind,6,1});
  if(obstacle==1)g.chests[0].pos=behind;
  if(obstacle==2){g.enemies.push_back({92,1,behind,behind,100,100});g.enemies[1].attack=100;g.enemies[1].windup=100;}
  g.update(.05f,{},false);
  check(std::abs(distance(start,g.enemies[0].pos)-BoarChargeSpeed*.05f)<.001f&&g.enemies[0].boarRush>0,"touching scenery, chest or creature behind the boar allows rushing away");
 }
 g=boarArena();launchBoar(g);g.enemies[0].boarRush=.01f;g.update(.02f,{},false);
 check(g.enemies[0].boarRecovery>0&&g.enemies[0].boarRush==0,"a spent charge enters a short recovery");
 g=boarArena();launchBoar(g);float elapsed=0;
 while(elapsed<BoarChargeCooldown-.1f){g.player=g.enemies[0].pos+V{4,0};g.update(.02f,{},false);elapsed+=.02f;}
 check(g.enemies[0].boarCharges==1,"boar cannot repeat its charge before cooldown expires");
 for(int i=0;i<40;i++){g.player=g.enemies[0].pos+V{4,0};g.update(.02f,{},false);}
 check(g.enemies[0].boarCharges==2,"charge becomes available again after the cooldown and next preparation");
 g=boarArena();g.enemies[0].boarChargeCd=BoarChargeFirstDelay;g.update(.05f,{},false);
 check(!g.enemies[0].boarBusy(),"initial encounter gives the player time to react");
 g=boarArena();g.player={16.8f,20};g.update(.05f,{},false);
 check(g.enemies[0].windup>0&&!g.enemies[0].boarBusy(),"boar keeps its ordinary melee attack at close range");
 g=boarArena();g.props.push_back({{18,20},0,1});g.update(.05f,{},false);
 check(!g.enemies[0].boarBusy(),"hidden target behind a tree does not trigger charge");
 g=boarArena();g.player={25,20};g.update(.05f,{},false);
 check(!g.enemies[0].boarBusy(),"target outside sight range does not trigger charge");
 for(int type=0;type<EnemyTypeCount;type++)if(type!=BoarType){g=boarArena();g.enemies[0].type=type;g.update(.05f,{},false);check(!g.enemies[0].boarBusy()&&g.enemies[0].boarCharges==0,"other species retain their own AI");}
 g=boarArena();g.location=WorldLocation::Desert;g.update(.05f,{},false);
 check(!g.enemies[0].boarBusy(),"forest charge does not activate in another region");
 g=boarArena();g.update(0,{},false);check(!g.enemies[0].boarBusy(),"zero-time update cannot start charge");
 g=boarArena();launchBoar(g);V at=g.enemies[0].pos;float clock=g.enemies[0].boarRush;g.allocationRequired=true;g.update(.05f,{},false);
 check(distance(g.enemies[0].pos,at)==0&&g.enemies[0].boarRush==clock,"allocation pause freezes charge without advancing clocks");
 g.allocationRequired=false;g.hit(g.enemies[0],10000);check(!g.enemies[0].boarBusy(),"killing a charging boar clears the attack");
 g=boarArena();launchBoar(g);g.hp=0;g.update(.05f,{},false);check(!g.enemies[0].boarBusy(),"player death cancels active charge");
 g=boarArena();launchBoar(g);g.enterMageTower();check(!g.enemies[0].boarBusy(),"tower travel cancels active charge");
 g=boarArena();launchBoar(g);g.activateField(WorldLocation::Desert);
 for(const auto& e:g.forestState.enemies)check(!e.boarBusy(),"stored forest does not resume a suspended charge after travel");
 g=boarArena();g.attributes[int(Attribute::Vitality)]=10;g.hp=float(g.maxHp());g.equipment[2]=item(Kind::GuardianArmor,3);
 float normal=g.incomingDamage(float(g.enemies[0].damage()),DamageType::Physical),hp=g.hp;launchBoar(g);
 for(int i=0;i<35;i++)g.update(.02f,{},false);
 check(std::abs(hp-g.hp-normal*2)<.001f&&hp-g.hp>normal,"charge remains stronger than melee even against high defense");
}

Game cinderhornArena(){
 auto game=boarArena();
 game.location=WorldLocation::Volcano;
 game.enemies[0].type=CinderhornType;
 game.enemies[0].hp=game.enemies[0].maxHp=enemyInfo(CinderhornType).health;
 return game;
}
void cinderhornChargeTests(){
 auto cues=[](const Game& game,Cue cue){
  return std::count_if(game.sounds.begin(),game.sounds.end(),[cue](SoundEvent s){return s.cue==cue;});
 };
 for(int hz:{30,60,120}){
  auto game=cinderhornArena();
  auto& horn=game.enemies[0];
  const V start=horn.pos;
  const float hp=game.hp;
  for(int i=0;i<hz/2;i++)game.update(1.f/hz,{},false);
  check(horn.boarWindup>0&&distance(start,horn.pos)<.001f&&cues(game,Cue::CinderhornCharge)==0,
        "Cinderhorn lowers its head before it moves or plays the rush cue");
  for(int i=0;i<hz;i++)game.update(1.f/hz,{},false);
  const float expected=game.incomingDamage(float(horn.damage()),DamageType::Physical)*CinderhornCharge.multiplier;
  check(horn.boarCharges==1&&horn.boarRecovery>0&&horn.boarHit&&std::abs(hp-game.hp-expected)<.002f,
        "Cinderhorn rush hits once and stops on the hero at 30, 60 and 120 Hz");
  check(cues(game,Cue::CinderhornCharge)==1&&cues(game,Cue::CinderhornAttack)==1,
        "hoof rush and horn impact have separate audio events");
 }
 for(int hz:{30,60,120}){
  AnimationState state;
  state.faceAim(1,-1,true);
  float maxRotation=0;
  constexpr float turn=3.f*AnimationPi/4;
  state.targetAngle=turn;
  for(int i=0;i<hz;i++){
   const float before=state.facingAngle;
   cinderhorn_gait::advance(state,0,0,1.f/hz,false);
   maxRotation=std::max(maxRotation,std::abs(state.facingAngle-before));
  }
  check(maxRotation>0&&maxRotation<=cinderhorn_gait::TurnRate/hz+.0001f&&
        std::abs(state.facingAngle-turn)<.001f,
        "Cinderhorn turns towards its target at a continuous rate");
 }
 {
  auto arena=cinderhornArena();
  auto& horn=arena.enemies[0];
  horn.animation.faceAim(1,-1,true);
  horn.boarWindup=.005f;
  const float before=horn.animation.facingAngle;
  arena.update(1.f/60,{},false);
  check(horn.boarRush>0&&std::abs(std::remainder(horn.animation.facingAngle-before,2*AnimationPi))
        <=cinderhorn_gait::TurnRate/60+.0001f,"Cinderhorn does not snap to its strike axis at charge release");
 }
 auto game=cinderhornArena();
 auto& horn=game.enemies[0];
 horn.pos={22,20};horn.boarRush=.5f;horn.boarDirection={1,0};horn.boarAim={30,20};
 game.player=horn.boarAim;
 for(int i=0;i<10;i++)game.update(.05f,{},false);
 check(horn.boarRecovery>0&&!volcanoLava(horn.pos,horn.radius())&&game.hp==game.maxHp(),
       "lava banks stop a committed rush before the hero on the other side");
 game=cinderhornArena();
 game.player={17.55f,20};
 const V start=game.enemies[0].pos;
 game.update(.02f,{},false);
 for(int i=0;i<18;i++)game.update(.02f,{},false);
 check(game.enemies[0].windup>0&&distance(game.enemies[0].pos,start)>.1f&&game.hp==game.maxHp(),
       "ordinary horn attack lunges after the head-lowering phase");
 for(int i=0;i<4;i++)game.update(.02f,{},false);
 check(game.hp<game.maxHp()&&game.enemies[0].boarCharges==0,"nearby horn attack still uses the regular damage event");
}
