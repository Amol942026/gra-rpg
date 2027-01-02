#pragma once

// Start the encounter from normal surveillance, including a patrol at the
// edge of sight and a wounded bird recovering just outside dive range.
void owlTakeoffTests(){
 for(int hz:{30,60,144}){
  Game arena(12593);arena.activateField(WorldLocation::Ridge);
  arena.props.clear();arena.ridgeLight={true,true,true};
  const V perch=ridge::Arena;
  arena.enemies={arena.makeEnemy(1220,CopperOwl,perch)};
  auto& caster=arena.enemies.front();
  arena.player=perch+V{2.6f,0};caster.owlGustCd=0;
  const auto hp=arena.hp;float furthest=0;
  bool steady=true;int rolls=0;
  for(int i=0;i<hz*5;i++){
   const V toward=normalized(caster.pos-arena.player);
   if(i%hz==0&&arena.startRoll(toward))++rolls;
   arena.update(1.f/hz,toward,false,true);
   const float d=distance(caster.pos,arena.player);
   furthest=std::max(furthest,d);
   steady&=(i==hz*5-1||caster.owlFlight==ridge::Flight::Gust)&&d>2.58f&&distance(caster.pos,perch)<.001f&&arena.walkable(arena.player);
  }
  check(steady&&rolls>=2&&furthest>6&&arena.hp==hp,"gust pushes a sprinting, rolling hero without damage");
  check(caster.owlFlight==ridge::Flight::Watch&&caster.owlGustCd>20,"gust releases the hero after exactly five seconds");
 }
 for(int type:{int(EclipseMoth),int(ShardHedgehog),int(SlateIbex),int(FrostLynx)}){
  Game arena(12593);arena.activateField(WorldLocation::Ridge);
  const V perch=ridge::Arena;
  arena.props.clear();arena.ridgeLight={true,true,true};
  arena.enemies={arena.makeEnemy(1220,CopperOwl,perch),arena.makeEnemy(1221,type,perch+V{2.8f,0})};
  arena.player=perch+V{5,0};arena.enemies[0].owlGustCd=0;
  auto& mob=arena.enemies[1];const auto hp=mob.hp;
  if(type==FrostLynx){mob.boarRush=.2f;mob.boarDirection={-1,0};}
  arena.update(.05f,{},false);
  check(mob.pos.x>perch.x+2.94f&&mob.hp==hp&&mob.boarRush==0,"gust moves every ridge species, including a pouncing lynx, without damage");
  std::vector<V> intent(2);
  Game::StrideStart states[2]{};
  for(V offset:{V{-3,0},V{3,3},V{10,0}}){
   mob.pos=perch+offset;
   arena.blowEnemies(arena.enemies[0],.05f,intent,states);
   check(length(intent[1])==0&&!states[1].windDriven,"gust excludes opponents behind the bird, to its side and past its reach");
  }
 }
 for(int hz:{20,60,144}){
  Game arena(12593);arena.activateField(WorldLocation::Ridge);
  arena.props.clear();arena.ridgeLight={true,true,true};
  const V at=ridge::StairHead;
  arena.enemies={arena.makeEnemy(1,CopperOwl,at),arena.makeEnemy(2,ShardHedgehog,at+V{3,0}),
                 arena.makeEnemy(3,FrostLynx,at+V{4.52f,0}),arena.makeEnemy(4,SlateIbex,at+V{6.14f,0})};
  arena.player=at+V{1.75f,0};arena.enemies.front().owlGustCd=0;
  for(auto& e:arena.enemies)e.attack=e.abilityCd=e.boarChargeCd=20;
  bool clear=true;
  for(int frame=0;frame<5*hz-1;++frame){
   if(frame%hz==0)arena.startRoll({-1,0});
   arena.update(1.f/hz,{-1,0},false,true);
   clear&=arena.walkable(arena.player);
   for(const auto& e:arena.enemies){
    clear&=arena.enemyPositionClear(e.pos,e.radius(),0)&&distance(e.pos,arena.player)>=e.radius()+HeroBodyRadius-.00001f;
    for(const auto& other:arena.enemies)if(other.id>e.id)
     clear&=distance(e.pos,other.pos)>=e.radius()+other.radius()-.00001f;
   }
  }
  check(clear&&arena.enemies[1].pos.x>at.x+5,"gust keeps a rolling hero and the entire pack separated against a cliff");
 }
 {Game arena(12593);arena.activateField(WorldLocation::Ridge);arena.player=ridge::Mirrors[0]+V{0,1};
  check(arena.useRidgeMirror(0)&&!arena.ridgeLight.steps,"the mirror starts a timed thaw");
  arena.update(.05f,{},false);
  const float remaining=arena.ridgeMelt[0];
  check(remaining>0&&remaining<ridge::MeltDuration&&arena.useRidgeMirror(0)&&arena.ridgeMelt[0]==remaining,"repeated clicks cannot restart thaw");
  for(int i=0;i<36;i++)arena.update(.05f,{},false);
  check(arena.ridgeLight.steps&&arena.ridgeMelt[0]==0,"thaw opens staircase after the animation");
 }
 {
  Enemy bird{};bird.type=CopperOwl;bird.owlWhistled=true;bird.owlCooldown=ridge::OwlCooldown;
  const float contact=bird.owlFlightHeight();
  bird.owlCooldown-=.16;
  check(contact<1&&bird.owlFlightHeight()>contact+12,"owl is already airborne 160 ms after the dive");
  bird.owlFlight=ridge::Flight::Exposed;bird.owlClock=1.84f;
  check(bird.owlFlightHeight()>10,"the staggered owl recovers before the next approach");
 }
 using ridge::Flight;
 for(int route=0;route<6;++route){
  Game arena(route>=3?12593:147931);
  check(arena.activateField(WorldLocation::Ridge),"set up the owl approach on the ridge");
  arena.ridgeLight={true,true,true};
  const bool storm=route>=3;
  const V perch=storm?V{111,28}:ridge::Roost;
  arena.enemies={arena.makeEnemy(1220,CopperOwl,perch)};
  auto& owl=arena.enemies.front();
  owl.owlCooldown=0;owl.owlStormCd=storm?.12f:10.f;
  arena.player=route==0?V{108.36586f,28.580921f}:route==1?V{104.701141f,31.938110f}:
               route==2?V{115.304215f,23.239025f}:V{96.912521f,35.888988f};
  if(route==5){
   arena.player={99.991737f,40.746414f};owl.flash=.148f;owl.owlStormCd=0;
   check(arena.quickTransfer({Place::Bag,3}),"equip boots at the edge of storm range");
  }
  check(arena.walkable(arena.player)&&arena.owlFlightLane(perch,arena.player),"legal ridge encounter");
  if(route==1)arena.hit(owl,10,DamageType::Physical,false,{},HitSource::BowArrow);
  if(route==2||route>=4)owl.behavior=EnemyBehavior::Chase;
  const double stop=storm?.45:route==2?.561:0.;
  const V run=storm?V{1,-1}:V{-1,1};
  double start=0;
  V launch{};
  for(int hz:{360,20,24,30,60,144,0}){
   auto g=arena;
   auto& bird=g.enemies.front();
   int n=0;
   double time=0;
   auto advance=[&](double until){
    constexpr int mixed[]={20,132,27,51,60,78,33};
    const int rate=hz?hz:mixed[n++%7];
    const bool running=time<stop-1e-7;
    const float dt=float(std::min(1./rate,(running?std::min(stop,until):until)-time));
    g.update(dt,running?run:V{},false,running&&route!=5);time+=dt;
   };
   while(bird.owlFlight==Flight::Watch&&time<1)advance(1.1);
   const double takeoff=time-bird.owlClock-bird.owlClockCarry;
   if(hz==360){start=takeoff;launch=bird.owlFrom;}
   check(bird.owlFlight==(storm?Flight::StormRise:Flight::Rise)&&std::abs(takeoff-start)<.00025&&
         distance(launch,bird.owlFrom)<.001f,"same takeoff time and place during patrol, pursuit, and recoil");
   if(route==0)check(std::abs(takeoff)<.00001,"an owl in range starts climbing immediately");
   if(route==1){
    const float gap=distance(arena.player,perch)-ridge::OwlStrikeRange;
    check(std::abs(takeoff-enemyHitRecovery(CopperOwl)-gap/ridge::OwlCruiseSpeed)<.00025,
          "no free approach step on the last frame of an arrow hit");
   }
   if(storm){
    check(route==4?std::abs(takeoff-.12)<.0001:takeoff>.14,
          "the storm counts time in sight or on an active pursuit, not before first sight");
    continue;
   }
   const double impact=start+ridge::Lift+ridge::High+ridge::Dive;
   while(time<impact-.012-1e-7)advance(impact-.012);
   check(bird.owlFlight==Flight::Dive&&bird.owlWhistled&&g.hp==arena.hp,"the whistle precedes contact");
   auto dodge=g;
   check(dodge.startRoll({0,-1}),"a roll just before the talons land is legal");
   dodge.update(.024f,{},false);
   while(time<impact+.012-1e-7)advance(impact+.012);
   check(bird.owlFlight==Flight::Watch&&g.hp<arena.hp&&dodge.enemies.front().owlFlight==Flight::Watch&&
         dodge.hp==arena.hp,"a fraction left on the ascent clock cannot delay the strike by one full frame");
  }
 }
}

// A real arrow meets the low pass before the end of a moving stride.
// Compute both instants independently from the closing speed and range.
void owlArrowRecoveryTests(){
 using ridge::Flight;
 for(int route:{0,1,2}){
  Game arena(12593);
  check(arena.activateField(WorldLocation::Ridge),"set up a swept arrow on the ridge");
  arena.ridgeLight={true,true,true};
  arena.enemies={arena.makeEnemy(1220,CopperOwl,ridge::Roost)};
  auto& owl=arena.enemies.front();
  arena.player=route==0?V{102.84342f,31.159582f}:V{111.98689f,26.09998f};
  arena.equipment[0]=item(Kind::Bow);
  owl.owlCooldown=route==0?0:route==1?.40f:.6f;
  owl.owlStormCd=route==2?.29f:10.f;
  const V path=owl.pos-arena.player;
  check(arena.walkable(arena.player)&&arena.beginBow(path),"aim from the open roost");
  arena.bowDrawTime=BowDrawDuration;
  arena.aimBow(path,&owl);
  check(arena.releaseBow(true)&&arena.arrows.size()==1,"release the arrow before takeoff");
  const float contact=(length(path)-owl.radius()-.09f)/(length(arena.arrows.front().velocity)+ridge::OwlCruiseSpeed);
  const float recoil=enemyHitRecovery(CopperOwl);
  const float approach=std::max(0.f,length(path)-ridge::OwlStrikeRange)/ridge::OwlCruiseSpeed;
  const float start=recoil+std::max(contact,approach);
  const V stop=owl.pos-normalized(path)*(ridge::OwlCruiseSpeed*contact);
  for(int hz:{20,24,30,59,72,144,360}){
   auto g=arena;
   auto& bird=g.enemies.front();
   double time=0;
   auto advance=[&](double until){
    while(time<until-1e-7){
     const float dt=float(std::min(1./hz,until-time));
     g.update(dt,{},false);time+=dt;
    }
   };
   advance(contact+.08);
   check(bird.hp<owl.hp&&bird.owlFlight==Flight::Watch&&distance(bird.pos,stop)<.00025f&&
         std::abs(bird.flash-(recoil-.08f))<.00015f,"stop at the shot, not at a later takeoff or frame boundary");
   advance(start+.035);
   check(bird.owlFlight==(route==2?Flight::StormRise:Flight::Rise)&&std::abs(bird.owlClock-.035f)<.00015f,
         "the rest of the approach and the stagger count exactly once");
  }
 }
}

// The last step along the arena rim is a slide. A straight tangent
// extrapolated beyond the bank can be dry in one frame and wet in another.
void owlRimTests(){
 for(int side:{-1,1}){
  Game arena(147931);
  check(arena.activateField(WorldLocation::Ridge),"set up the sloping bank beside the arena");
  arena.ridgeLight={true,true,true};
  arena.enemies={arena.makeEnemy(1220,CopperOwl,ridge::Roost)};
  auto& owl=arena.enemies.front();
  owl.owlCooldown=0;owl.owlStormCd=10;
  arena.player=side<0?V{109.50737f,35.442726f}:V{108.8832855f,35.999149f};
  arena.equipment[0]=item(Kind::Bow);
  check(arena.walkable(arena.player)&&arena.beginBow(owl.pos-arena.player),"release before retreating along the rim");
  arena.bowDrawTime=BowDrawDuration;
  check(arena.releaseBow(true),"an arrow leaves the bow before the chase");
  V target{};
  for(int hz:{360,20,24,30,45,59,90,120,165}){
   auto g=arena;
   auto& bird=g.enemies.front();
   for(int n=0;n<4*hz&&!(bird.owlWhistled&&bird.owlFlight==ridge::Flight::Watch);++n)
    g.update(1.f/hz,{float(side),1},false);
   if(hz==360)target=bird.owlTarget;
   check(bird.owlWhistled&&bird.owlFlight==ridge::Flight::Watch&&distance(target,bird.owlTarget)<.025f&&
         g.walkable(bird.owlTarget)&&g.hp<arena.hp,"a steady slide along the rim is intercepted on the same side of the whistle");
  }
 }
}

// A target skimming the limit of a dive can briefly turn around a
// support or follow a different bank after a trail junction.
void owlChaseTurnTests(){
 for(int route:{0,1,2,3,4}){
  Game arena(route==0?98137:route==1||route==4?12593:route==2?147931:31193);
  check(arena.activateField(WorldLocation::Ridge),"set up the turning pursuit");
  arena.ridgeLight={true,true,true};
  arena.enemies={arena.makeEnemy(1220,CopperOwl,ridge::Roost)};
  auto& owl=arena.enemies.front();
  owl.owlCooldown=0;owl.owlStormCd=10;
  const V origins[]={{116.8939667f,29.29818153f},{99.85863495f,32.83229446f},{105.4914169f,37.53495789f},
                     {100.1442413f,27.11371422f},{99.489151f,26.5549736f}};
  arena.player=origins[route];
  check(arena.walkable(arena.player),"a legal shot on the ridge");
  if(route<3){
   arena.equipment[0]=item(Kind::Bow);
   check(arena.beginBow(owl.pos-arena.player),"begin shooting on the bank");
   arena.bowDrawTime=BowDrawDuration;
   check(arena.releaseBow(true),"release before changing course");
  }else{
   arena.selectedSpell=route==3?Spell::Fireball:Spell::IceShard;
   arena.learnedSpells|=spellBit(arena.selectedSpell);
   check(arena.spell(owl.pos-arena.player),"aim a slower missile at the curving approach");
  }
  const bool sprint=route==0||route>=3;
  double reference=0;
  for(int hz:{360,20,24,30,45,59,90,165}){
   auto g=arena;
   auto& bird=g.enemies.front();
   double time=0;
   while(bird.owlFlight==ridge::Flight::Watch&&time<4){
    const float dt=1.f/hz;
    g.update(dt,sprint?V{0,1}:V{-1,1},false,sprint);time+=dt;
   }
   const double start=time-bird.owlClock-bird.owlClockCarry;
   if(hz==360)reference=start;
   check(bird.owlFlight==ridge::Flight::Rise&&g.walkable(g.player)&&std::abs(start-reference)<.002,
         "curving around a support cannot grant an early or late dive");
   if(route==1)check(distance(g.player,{90.740f,42.197f})<.003f,
                     "the slide reaches the join between a round support and the edge of land");
  }
 }
}

void owlContactTests(){
 owlTakeoffTests();
 owlChaseTurnTests();
 owlArrowRecoveryTests();
 owlRimTests();
 using ridge::Flight;
 // Start or ease off a sprint shortly before the whistle. A long
 // frame must not make the owl use the average pace since that frame began.
 for(bool sprint:{false,true})for(int hz:{20,27,60,144,240}){
  auto g=emptyArena();g.player={87,74};g.chests={};g.shrines={};
  g.enemies={g.makeEnemy(56,CopperOwl,g.player+V{4,0})};
  auto& bird=g.enemies.front();
  constexpr float delay=.157f;
  bird.behavior=EnemyBehavior::Chase;bird.owlFlight=Flight::Above;
  bird.owlClock=ridge::OwlWhistleTime-delay;bird.owlTarget=g.player;
  g.animation.runBlend=sprint?0.f:.5f;
  const float pace=g.animation.sprintStep(sprint,delay).end;
  const float lead=WalkSpeed*(1+(RunMultiplier-1)*pace)*(ridge::High-ridge::OwlWhistleTime+ridge::Dive);
  for(double elapsed=0;elapsed<delay-1e-7;){
   const float dt=float(std::min(1./hz,delay-elapsed));
   g.update(dt,{1,0},false,sprint);elapsed+=dt;
  }
  check(bird.owlWhistled&&distance(bird.owlTarget,g.travelEnd(g.player,{lead,0}))<.0002f,
        "owl intercepts at the exact sprint pace on the whistle");
 }
 // Immediately after a direct hit, the owl can start the next ascent
 // at the exact centre of the orbit. Its departure must be reproducible.
 {
  V reference{};
  for(int hz:{240,20,27,59,90,144}){
   auto g=emptyArena();g.player={87,74};g.chests={};g.shrines={};
   g.enemies={g.makeEnemy(56,CopperOwl,g.player)};
   auto& bird=g.enemies.front();
   bird.behavior=EnemyBehavior::Chase;bird.owlFlight=Flight::Rise;
   bird.owlFrom=bird.owlTarget=g.player;
   for(double elapsed=0;elapsed<.6-1e-7;){
    const float dt=float(std::min(1./hz,.6-elapsed));
    g.update(dt,{},false);elapsed+=dt;
   }
   if(hz==240)reference=bird.pos;
   check(bird.owlFlight==Flight::Rise&&distance(bird.pos,g.player)>2.f&&distance(reference,bird.pos)<.004f,
         "lifting from a direct hit takes the same bank at every frame rate");
  }
 }
 // The next lift can start slightly off centre while the hero is
 // passing under the owl. The hero stops shortly after takeoff.
 for(int bearing:{175,235}){
  V reference{};
  const float a=bearing*AnimationPi/180.f;
  const V move{std::cos(a),std::sin(a)};
  for(int hz:{144,20,27,32,60,240}){
   auto g=emptyArena();g.player={87,74};g.chests={};g.shrines={};
   g.enemies={g.makeEnemy(56,CopperOwl,g.player+move*.02588f)};
   auto& bird=g.enemies.front();
   bird.behavior=EnemyBehavior::Chase;bird.owlFlight=Flight::Rise;
   bird.owlFrom=bird.pos;bird.owlTarget=g.player;
   for(double elapsed=0;elapsed<.6-1e-7;){
    const bool walking=elapsed<.285-1e-7;
    const float dt=float(std::min(1./hz,(walking?.285:.6)-elapsed));
    g.update(dt,walking?move:V{},false);elapsed+=dt;
   }
   if(hz==144)reference=bird.pos;
   check(bird.owlFlight==Flight::Rise&&distance(reference,bird.pos)<.004f,
         "running under a rising owl cannot reverse its flight in a shorter frame");
  }
 }
 // Keep the hero running in one direction from take-off through impact.
 // Boots put the runner just beyond the talons at the whistle's lead cap.
 for(bool boots:{false,true}){
  V firstAim{};
  for(int hz:{20,24,27,30,43,60,90,144,240}){
   auto g=emptyArena();g.player={87,74};g.chests={};g.shrines={};
   if(boots)check(g.quickTransfer({Place::Bag,3}),"equip boots for the running dive");
   g.enemies={g.makeEnemy(56,CopperOwl,g.player+V{4.85f,0})};
   auto& bird=g.enemies.front();
   bird.owlFlight=Flight::Rise;bird.owlFrom=bird.pos;bird.owlTarget=g.player;
   bird.owlCooldown=0;bird.behavior=EnemyBehavior::Chase;
   const float hp=g.hp;
   for(int n=0;n<2*hz&&bird.owlFlight!=Flight::Watch;n++)g.update(1.f/hz,{1,0},false,true);
   if(hz==20)firstAim=bird.owlTarget;
   check(bird.owlFlight==Flight::Watch&&bird.owlWhistled&&distance(firstAim,bird.owlTarget)<.006f,
         "the owl stops following the runner at the whistle even in a long frame");
   check((g.hp==hp)==boots,"a runner who outruns the talons at the whistle evades the dive at every frame rate");
  }
 }
 auto arena=emptyArena();
 arena.enemies={arena.makeEnemy(1,CopperOwl,arena.player+V{2,0})};
 auto& owl=arena.enemies.front();
 owl.owlTarget=arena.player;owl.owlFrom=owl.pos;owl.owlFlight=Flight::Dive;
 for(int hz:{20,23,30,50,60,144,165,240}){
  const float dt=1.f/hz;
  for(float delay:{.016f,.020f,.025f,.049f}){
   auto g=arena;auto& bird=g.enemies.front();bird.owlClock=ridge::Dive-delay;
   check(g.startRoll({1,0}),"roll before a committed dive");
   g.rollRemaining=RollDuration-RollProtection+.020f;
   const float hp=g.hp;
   for(int n=0;n<14&&bird.owlFlight==Flight::Dive;n++)g.update(dt,{},false);
   check(bird.owlFlight==Flight::Watch&&(g.hp<hp)==(delay>=.020f),
         "protection expires at contact even when a dive lands mid-frame");
  }
  {
   auto chase=arena;chase.hp=1000;
   auto& bird=chase.enemies.front();bird.owlFlight=Flight::Storm;
   bird.owlTarget=chase.player+V{1.37f,0};bird.owlStormCd=0;
   int hits=0;
   for(int n=0;n<10*hz;n++){
    const float hp=chase.hp;chase.update(dt,{},false);
    if(chase.hp<hp)++hits;
   }
   // From rest the funnel reaches the contact radius at 258 ms. A
   // fourteenth pulse would have to land after the ten-second spell.
   check(hits==13,"tornado acceleration cannot grant extra damage at lower frame rates");
  }
  auto g=arena;g.hp=1000;
  auto& storm=g.enemies.front();storm.owlFlight=Flight::Storm;storm.owlStormCd=0;
  int hits=0;
  for(int n=0;n<10*hz;n++){
   const float hp=g.hp;g.update(dt,{},false);
   if(g.hp<hp){
    // Measure the time actually simulated, starting with contact at t=0.
    const float lag=(n+1)*dt-hits*ridge::StormHitInterval;
    check(lag>=-.0001f&&lag<=dt+.0001f,"storm pulses stay within one frame of the initial cadence");
    check(std::abs(storm.owlStormHit+lag-ridge::StormHitInterval)<.0001f,
          "the next pulse counts from the hit, including the first partial frame");
    ++hits;
   }
  }
  check(hits==14&&storm.owlFlight==Flight::Settle,"ten seconds in the funnel give fourteen hits");
 }
 for(bool early:{false,true})for(int parts:{1,2,3,12}){
  auto duel=arena;duel.hp=1;duel.equipment[0]=item(Kind::Bow);
  auto& bird=duel.enemies.front();
  bird.owlFlight=Flight::Storm;bird.owlClock=2;bird.owlStormHit=early?.013f:.043f;
  const int stock=duel.ammoCount();
  check(duel.beginBow({0,1})&&duel.releaseBow(),"queue a shot while caught in the vortex");
  duel.bowDrawTime=BowMinDrawTime-.032f;
  for(int n=0;n<parts&&!duel.dead();n++)duel.update(.05f/parts,{},false);
  const auto shots=std::count_if(duel.sounds.begin(),duel.sounds.end(),[](auto event){return event.cue==Cue::BowShot;});
  check(duel.dead()&&!duel.bowReleaseQueued&&!duel.bowDrawing&&shots==int(!early)&&duel.ammoCount()==stock-shots,
        "a fatal gust cancels only a shot that has not left the bow");
 }
 for(float lead:{-2.f,0.f})for(int parts:{1,3,12}){
  auto duel=arena;
  auto& bird=duel.enemies.front();
  bird.pos=bird.owlFrom=duel.player+V{3.2f,0};bird.owlTarget=duel.player+V{lead,0};
  const float before=bird.hp;
  Arrow shot{duel.player,{16,0},9.f,25.f};
  shot.risePerTile=(30.f+bird.owlFlightHeight())/3.2f;
  duel.arrows={shot};
  for(int n=0;n<6*parts;n++)duel.update(.05f/parts,{},false);
  check((bird.hp<before)==(lead==0),
        "an arrow reaches a diving owl only if its path still overlaps at the right height");
 }
 for(auto phase:{Flight::Rise,Flight::Above})for(int side:{0,1}){
  auto duel=arena;
  auto& bird=duel.enemies.front();
  bird.id=88+side;bird.owlFlight=phase;bird.owlClock=phase==Flight::Rise?.47f:.021f;
  bird.pos=bird.owlFrom=duel.player+V{3.2f,-1.19f};
  const float before=bird.hp;
  Arrow shot{duel.player+V{2.73f,0},{14,0},6.f,20.f};
  shot.travelled=2.73f;shot.risePerTile=(30.f+bird.owlFlightHeight())/3.2f;
  duel.arrows={shot};duel.update(.05f,{},false);
  check((bird.hp<before)==(side==1),"a banking owl can cross into or turn away from an elevated arrow");
 }
 for(int hz:{100,125,200}){
  auto g=arena;auto& bird=g.enemies.front();bird.owlClock=ridge::Dive-RollProtection;
  bird.owlTarget.y+=RollSpeed*RollProtection;
  check(g.startRoll({0,1}),"start a roll before a precisely timed dive");
  const float hp=g.hp;
  for(int n=0;n<std::lround(hz*RollProtection);n++)g.update(1.f/hz,{},false);
  check(bird.owlFlight==Flight::Watch&&g.hp<hp,"a dive landing exactly at the roll deadline resolves on that frame");
 }
 for(float direction:{-1.f,1.f}){
  auto g=arena;g.enemies.front().owlClock=ridge::Dive-.006f;
  g.player.x+=.48f-direction*.055f;
  const float hp=g.hp;g.update(.05f,{direction,0},false);
  check((g.hp<hp)==(direction>0),"talons check where the hero was at impact when crossing the strike boundary");
 }
 auto g=arena;g.enemies.front().owlFlight=Flight::Storm;
 check(g.startRoll({1,0}),"roll inside the storm");
 g.rollRemaining=RollDuration-RollProtection+.020f;
 const float hp=g.hp;g.update(.05f,{},false);
 check(g.hp<hp,"a lingering storm reaches the hero as roll protection expires");
 for(float pulse:{.004f,.030f}){
  auto crossing=arena;
  auto& caster=crossing.enemies[0];
  caster.owlFlight=Flight::Storm;caster.owlStormCd=0;
  caster.owlStormHit=pulse;caster.owlClock=4.5f-pulse;
  caster.owlTarget=crossing.player+V{-ridge::StormRadius+.010f*WalkSpeed,0};
  crossing.update(.05f,{1,0},false);
  check((crossing.hp<hp)==(pulse<.010f),"a pulse hits only if the hero was still inside the moving funnel when it fired");
 }

 auto summit=emptyArena();summit.activateField(WorldLocation::Ridge);
 summit.ridgeLight.gate=summit.ridgeLight.steps=summit.ridgeLight.vault=true;
 summit.props.clear();summit.shrines={};summit.level=30;
 summit.player=ridge::Roost-V{5.3f,0};
 summit.enemies={summit.makeEnemy(88,CopperOwl,ridge::Roost)};
 // A low cruising owl and a lynx beside a storm both cross the edge of
 // a spell normally. Compare each impact to the unopposed approach.
 for(bool flock:{false,true}){
  auto track=summit;
  track.player=ridge::Arena;
  const V start=track.player+V{5.25f,0};
  track.enemies={track.makeEnemy(88,flock?FrostLynx:CopperOwl,start)};
  auto& approaching=track.enemies.front();
  approaching.owlCooldown=1;approaching.owlStormCd=10;approaching.boarChargeCd=20;
  if(flock){
   auto side=track.makeEnemy(89,CopperOwl,track.player+V{2.6f,2.1f});
   side.owlFlight=Flight::Storm;side.owlTarget=side.owlFrom=side.pos;
   track.enemies.push_back(side);
  }
  constexpr float flight=.037f;
  auto reference=track;reference.update(flight,{},false);
  const auto& walker=reference.enemies.front();
  check(walker.pos.x<start.x-.06f,"the airborne and ground targets both advance into range");
  for(bool inside:{false,true})for(bool rain:{false,true})for(int parts:{1,3,12}){
   auto duel=track;
   const float radius=rain?spellDefinition(Spell::FireRain).radius:.09f;
   const V end=walker.pos-V{radius+walker.radius()+(inside?-.01f:.01f),0};
   if(rain){
    duel.advancedCooldowns[0]=spellDefinition(Spell::FireRain).cooldown-rainHitTime(0)+flight;
    duel.rain={end,100,false};
   }else duel.arrows.push_back({end-V{14*flight,0},{14,0},14*flight,100});
   for(int n=0;n<parts;n++)duel.update(.05f/parts,{},false);
   check((duel.enemies.front().hp<walker.hp)==inside,"flight and nearby storm preserve moving targets on both sides of the contact radius");
  }
 }
 for(auto phase:{Flight::StormRise,Flight::Settle}){
  auto probe=summit.enemies[0];probe.owlFlight=phase;
  const bool rising=phase==Flight::StormRise;
  float lo=0,hi=ridge::duration(phase);
  for(int n=0;n<20;n++){
   probe.owlClock=(lo+hi)*.5f;
   if(probe.highOwl()==rising)hi=probe.owlClock;else lo=probe.owlClock;
  }
  for(float arrival:{.008f,.035f})for(int parts:{1,3,12}){
   auto duel=summit;
   auto& bird=duel.enemies[0];
   bird.owlFlight=phase;bird.owlClock=hi-.020f;bird.owlFrom=bird.pos;bird.owlTarget=duel.player;
   const float hp=bird.hp;
   duel.advancedCooldowns[0]=spellDefinition(Spell::FireRain).cooldown-rainHitTime(0)+arrival;
   duel.rain={bird.pos,100,false};
   for(int n=0;n<parts;n++)duel.update(.05f/parts,{},false);
   check(bird.highOwl()==rising&&(bird.hp<hp)==(rising==(arrival<.020f)),
         "a rain pulse tests flight height at impact during ascent and descent");
  }
 }
 for(bool lethal:{false,true})for(float pulse:{0.f,.010f,.042f})for(int parts:{1,3,12}){
  auto duel=summit;
  auto& caster=duel.enemies[0];
  caster.hp=1;caster.behavior=EnemyBehavior::Chase;
  caster.owlFlight=Flight::Storm;caster.owlFrom=caster.pos;caster.owlTarget=duel.player;
  caster.owlStormCd=0;caster.owlStormHit=pulse;caster.owlClock=4.5f-pulse;
  if(lethal)duel.hp=1;
  constexpr float arrival=.031f;
  const float before=duel.hp,range=distance(caster.pos,duel.player);
  const float flown=range-caster.radius()-.09f-20*arrival;
  Arrow arrow{duel.player+V{flown,0},{20,0},10.f,9999.f};
  arrow.travelled=flown;arrow.risePerTile=(30.f+caster.owlFlightHeight())/range;
  duel.arrows={arrow};
  for(int n=0;n<parts;n++)duel.update(.05f/parts,{},false);
  check((duel.hp<before)==(pulse<arrival)&&caster.alive==(lethal&&pulse<arrival),
        "killing the owl cancels future pulses only, and a lethal pulse preempts a later arrow");
 }
}

void owlBeamTests(){
 using ridge::Flight;
 auto arena=emptyArena();arena.activateField(WorldLocation::Ridge);
 // Sliding along real scenery can change the instantaneous direction
 // without a change of input. Averaging a whole frame predicts a bad lead.
 for(int bearing:{9,17}){
  V aim{};bool caught=false,hurt=false;
  for(int hz:{180,20,21,30,51,60,144,240}){
   auto g=arena;g.ridgeLight={true,true,true,1,1};g.player=ridge::Roost;
   g.shrines={};g.speedSeconds=60;
   g.enemies={g.makeEnemy(5008,CopperOwl,g.player+V{4.85f,0})};
   auto& bird=g.enemies.front();
   bird.owlFlight=Flight::Rise;bird.owlFrom=bird.pos;bird.owlTarget=g.player;
   bird.owlCooldown=0;bird.behavior=EnemyBehavior::Chase;
   const float angle=bearing*2*AnimationPi/24;
   for(int n=0;n<2*hz&&bird.owlFlight!=Flight::Watch&&bird.owlFlight!=Flight::Exposed;n++)
    g.update(1.f/hz,{std::cos(angle),std::sin(angle)},false,bearing==9);
   if(hz==180){aim=bird.owlTarget;caught=bird.owlFlight==Flight::Exposed;hurt=g.hp<g.maxHp();}
   check(bird.owlWhistled&&distance(aim,bird.owlTarget)<.055f&&(bird.owlFlight==Flight::Exposed)==caught&&
         (g.hp<g.maxHp())==hurt,"the dive tracks the final tangent at the mirror and dome");
  }
 }
 arena.ridgeLight={true,true,true};arena.props.clear();arena.shrines={};
 // The moving centre of the bank affects which side of the light the
 // dive starts on, even if the final strike targets the very same spot.
 V runningLaunch{};
 for(int hz:{20,24,27,30,43,60,90,144,240}){
  auto g=arena;g.ridgeLight.arena=1;g.player=ridge::Roost;g.chests={};
  check(g.quickTransfer({Place::Bag,3}),"equip boots for the running beam crossing");
  g.enemies={g.makeEnemy(5008,CopperOwl,g.player-V{0,4.85f})};
  auto& bird=g.enemies.front();
  bird.owlFlight=Flight::Rise;bird.owlFrom=bird.pos;bird.owlTarget=g.player;
  bird.owlCooldown=0;bird.behavior=EnemyBehavior::Chase;
  const float angle=4*AnimationPi/3;
  for(int n=0;n<2*hz&&bird.owlFlight!=Flight::Watch&&bird.owlFlight!=Flight::Exposed;n++)
   g.update(1.f/hz,{std::cos(angle),std::sin(angle)},false,true);
  if(hz==20)runningLaunch=bird.owlFrom;
  check(distance(runningLaunch,bird.owlFrom)<.01f&&bird.owlFlight==Flight::Exposed&&g.hp==g.maxHp(),
        "running under a banking owl triggers the same beam interception at every frame rate");
 }
 const V end=arena.ridgeLight.beamEnd();
 bool reference=false;V launch{};
 for(int hz:{20,30,36,60,120,240}){
  // The grazing pass spends less than 6 ms in the tip of the light.
  for(float x:{.849f,.87f}){
   auto g=arena;
   const V start=end+V{x,1.8f};
   g.player=start-V{0,3.6f};
   g.enemies={g.makeEnemy(56,CopperOwl,start)};
   auto& bird=g.enemies.front();
   bird.owlFlight=Flight::Dive;bird.owlFrom=start;bird.owlTarget=g.player;
   const float hp=g.hp;
   int n=0;
   while(n<hz&&bird.owlFlight==Flight::Dive){g.update(1.f/hz,{},false);++n;}
   const bool caught=x<.85f;
   check((bird.owlFlight==Flight::Exposed)==caught&&(g.hp==hp)==caught,
         "a glancing beam contact stops the dive but a near miss lets the talons land");
   if(caught){
    const float d=start.x-end.x;
    const V at=end+V{d,std::sqrt(.85f*.85f-d*d)};
    const float time=ridge::Dive*ridge::diveFraction(at,start,g.player);
    check(distance(at,bird.pos)<.001f&&std::abs(float(n)/hz-time-bird.owlClock)<.0004f,
          "exposure begins at the first contact with the light");
   }
  }
  auto g=arena;g.player=ridge::Arena;
  const float angle=7*AnimationPi/24;
  g.enemies={g.makeEnemy(56,CopperOwl,g.player-V{std::cos(angle),std::sin(angle)}*2.96f)};
  auto& bird=g.enemies.front();const float hp=g.hp;
  for(int n=0;n<4*hz&&bird.owlFlight!=Flight::Exposed&&hp==g.hp;++n)g.update(1.f/hz,{},false);
  check(bird.owlFlight==Flight::Exposed||hp>g.hp,"a full bank and dive resolve on the arena");
  if(hz==20){reference=bird.owlFlight==Flight::Exposed;launch=bird.owlFrom;}
  check((bird.owlFlight==Flight::Exposed)==reference&&distance(launch,bird.owlFrom)<.002f,
        "the same banking approach launches and intersects the mirror consistently");
 }
}

void owlHeadingTests(){
 using ridge::Flight;
 Game arena(12593);
 check(arena.activateField(WorldLocation::Ridge),"set up the owl heading test on the ridge");
 arena.ridgeLight={true,true,true};
 arena.enemies={arena.makeEnemy(1220,CopperOwl,ridge::Roost)};
 for(int hz:{20,30,60,144})for(int i=0;i<8;i++){
  Game g=arena;
  const float a=i*AnimationPi/4;
  const V ray{std::cos(a),std::sin(a)};
  auto& owl=g.enemies.front();
  owl.owlCooldown=0;owl.owlStormCd=10;
  g.player=owl.pos+ray*3.4f;
  owl.animation.faceAim(-ray.x,-ray.y,true);
  int samples=0;bool aligned=true,landed=false;
  for(int n=0;n<3*hz;++n){
   g.update(1.f/hz,{},false);
   if(owl.owlFlight==Flight::Dive||Game::owlStriking(owl)){
    const V d=normalized(owl.owlTarget-owl.owlFrom);
    const auto f=actorFacing(owl.animation.facingAngle);
    aligned&=(f.x*(d.x-d.y)+f.y*(d.x+d.y))*.70710678f>.9999f;
    if(owl.owlFlight==Flight::Watch){landed=true;break;}
    if(++samples==2)g.player=owl.owlFrom-d*.5f;
   }
  }
  check(aligned&&samples>2&&landed,"the owl faces the locked dive from takeoff to impact even when the hero slips behind it");
 }
}
// Follow the moving bird until the signal. Continuing the same sidestep
// must not be a free dodge. After the signal the marked spot is final.
void owlStrafeTests(){
 using ridge::Flight;
 enum class Response { Continue, Reverse, Roll };
 for(int hz:{20,24,27,30,43,60,90,120,144,240})
  for(auto response:{Response::Continue,Response::Reverse,Response::Roll}){
   auto g=emptyArena();g.player={87,74};g.chests={};g.shrines={};
   check(g.quickTransfer({Place::Bag,3}),"equip boots for the banking approach");
   g.enemies={g.makeEnemy(56,CopperOwl,g.player+V{4.85f,0})};
   auto& bird=g.enemies.front();
   bird.behavior=EnemyBehavior::Chase;bird.owlFlight=Flight::Rise;
   bird.owlFrom=bird.pos;bird.owlTarget=g.player;bird.owlCooldown=0;
   const float hp=g.hp;
   V mark{};bool locked=false,rolled=false;
   for(int n=0;n<2*hz&&bird.owlFlight!=Flight::Watch;++n){
    const V toward=normalized(bird.pos-g.player);
    V move{toward.y,-toward.x};
    if(locked&&response==Response::Reverse)move=move*-1;
    if(!bird.highOwl())move=distance(g.player,bird.pos)>1.55f?toward:V{};
    if(response==Response::Roll&&!rolled&&bird.owlFlight==Flight::Dive&&ridge::Dive-bird.owlClock<=.17f)
     rolled=g.startRoll({0,1});
    g.update(1.f/hz,move,false);
    if(bird.owlWhistled&&!locked){mark=bird.owlTarget;locked=true;}
    if(locked)check(distance(mark,bird.owlTarget)<.00001f,"the whistle fixes the talon mark during sidesteps and rolls");
   }
   check(locked&&bird.owlFlight==Flight::Watch&&(response!=Response::Roll||rolled),"complete a marked strike and the requested response");
   check((g.hp<hp)==(response==Response::Continue),"strafe prediction rewards reacting to the whistle");
  }
}

void owlStormTests(){
 owlStrafeTests();
 owlHeadingTests();
 owlContactTests();
 owlBeamTests();
 using ridge::Flight;
 for(int hz:{20,60,144}){
  Game g=emptyArena();g.hp=1000;
  g.enemies.push_back({1,CopperOwl,{20,15},{20,15},1280,1280});
  auto& owl=g.enemies.front();owl.behavior=EnemyBehavior::Chase;
  owl.owlFlight=Flight::Storm;owl.owlTarget=owl.pos;owl.owlStormCd=0;
  const V anchor=owl.pos;
  int hits=0,steps=0;
  for(;steps<11*hz&&owl.owlFlight==Flight::Storm;++steps){
   const float hp=g.hp;
   g.update(1.f/hz,{},false);
   if(hp>g.hp)++hits;
   check(distance(anchor,owl.pos)==0&&owl.highOwl(),"storm caster holds her position above melee reach");
  }
  check(std::count_if(g.sounds.begin(),g.sounds.end(),[](auto e){return e.cue==Cue::OwlVortex;})==9,
        "nine gusts follow storm onset, independent of frame rate");
  check(steps==10*hz&&owl.owlFlight==Flight::Settle,"funnel ends at ten seconds");
  check(hits==12&&owl.owlStormCd>0,"contact damage has a fixed interval independent of frame rate");
  const float hp=g.hp;
  for(int n=0;n<hz;n++)g.update(1.f/hz,{},false);
  check(owl.owlFlight==Flight::Watch&&owl.owlStormCd>16&&hp==g.hp,"after the storm the owl returns to normal flight without residual damage");
  if(hz==60){
   int wait=0;bool dived=false;
   for(;wait<24*hz&&owl.owlFlight!=Flight::StormRise;++wait){
    g.update(1.f/hz,{},false);dived|=owl.owlFlight==Flight::Dive;
   }
   check(dived&&owl.owlFlight==Flight::StormRise&&wait>=17*hz,"the next storm waits for the cooldown and ordinary dives");
  }
 }
 {
  Game g=emptyArena();
  g.enemies.push_back({1,CopperOwl,{18,15},{18,15},1280,1280});
  auto& owl=g.enemies.front();owl.owlFlight=Flight::Storm;
  const float hp=g.hp;
  owl.owlTarget=g.player+V{ridge::StormRadius+.05f,0};g.updateRidgeOwl(owl,.01f,false);
  check(g.hp==hp,"the outer spray is harmless outside the contact ring");
  owl.owlTarget=g.player+V{ridge::StormRadius-.05f,0};g.updateRidgeOwl(owl,.01f,false);
  check(g.hp==hp-g.incomingDamage(ridge::StormDamage,DamageType::Magic),"the storm hits at the inner edge of the ground ring");
 }
 Game g=emptyArena();g.hp=1000;
 g.enemies.push_back({1,CopperOwl,{18,15},{18,15},1280,1280});
 auto& owl=g.enemies.front();
 bool sawDive=false;
 for(int i=0;i<720&&owl.owlFlight!=Flight::StormRise;++i){
  g.update(1.f/60,{},false);
  sawDive|=owl.owlFlight==Flight::Dive;
 }
 check(sawDive&&owl.owlFlight==Flight::StormRise,"ordinary dives precede the first storm");
 const float before=g.hp;
 const V perch=owl.pos;
 g.player=perch+V{4,0};
 for(int n=0;n<65;++n)g.update(1.f/60,{},false);
 check(std::count_if(g.sounds.begin(),g.sounds.end(),[](auto e){return e.cue==Cue::OwlStorm;})==1,
       "the owl calls once when the tornado forms");
 check(g.hp==before&&owl.owlFlight==Flight::Storm&&distance(owl.pos,perch)==0&&
       distance(owl.owlTarget,g.player)<3,"a stationary owl launches a pursuing storm without remote damage");
 g.player=perch+V{0,3};
 g.update(1.f/60,{},false);
 const auto aim=owl.owlTarget-owl.pos;
 check(std::abs(owl.animation.targetAngle-std::atan2((aim.x+aim.y)*.5f,aim.x-aim.y))<.0001f,
       "after a sudden change in course the owl looks at the funnel, not the player");
 for(int n=0;n<100;n++)g.updateRidgeOwl(owl,1.f/60,true);
 check(g.hp==before&&distance(owl.owlTarget,g.player)<.1f,"roll invulnerability blocks contact while the funnel follows the new course");
 g.updateRidgeOwl(owl,1.f/60,false);
 check(g.hp<before,"contact damages the hero after the dodge");
 g.hit(owl,5000,DamageType::Physical);g.hit(owl,5000,DamageType::Magic);
 check(owl.alive&&owl.flash==0,"neither an ordinary attack nor magic interrupts a high hover");
 const float stormHeight=65.f+owl.owlFlightHeight();
 g.hit(owl,5000,DamageType::Physical,false,{},HitSource::BowArrow,Kind::MoonArrow);
 check(!g.combatImpacts.empty()&&g.combatImpacts.back().owlId==owl.id&&
       g.combatImpacts.back().ammunition==Kind::MoonArrow&&g.combatImpacts.back().height==stormHeight,
       "the lethal lunar hit follows the owl's breast above ground");
 check(!owl.alive,"a bow shot can end a storm early");
 const float after=g.hp;
 for(int n=0;n<100;n++)g.update(1.f/60,{},false);
 check(g.hp==after,"a defeated owl leaves no damaging funnel");
}
