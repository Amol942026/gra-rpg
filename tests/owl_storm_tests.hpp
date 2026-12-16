#pragma once

void owlContactTests(){
 using ridge::Flight;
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
  auto g=arena;g.hp=1000;
  auto& storm=g.enemies.front();storm.owlFlight=Flight::Storm;storm.owlStormCd=0;
  int hits=0;
  for(int n=0;n<10*hz;n++){
   const float hp=g.hp;g.update(dt,{},false);
   if(g.hp<hp){
    const float lag=n*dt-hits*ridge::StormHitInterval;
    check(lag>=-.0001f&&lag<=dt+.0001f,"storm pulses stay within one frame of the initial cadence");
    ++hits;
   }
  }
  check(hits==14&&storm.owlFlight==Flight::Settle,"ten seconds in the funnel give fourteen hits");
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
}

void owlStormTests(){
 owlContactTests();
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
