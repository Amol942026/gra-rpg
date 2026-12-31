#pragma once
#include "../src/play_clock.hpp"

// Exchange sides or change the shield on the same logical beats at very
// different refresh rates. A few milliseconds used to decide who got hit.
void playClockTests(){
 // A hit removes the leading shot while its neighbors are still flying.
 // Rendering and picking must sample those neighbors at the same instant.
 {
  Game volley;
  volley.enemies.clear();volley.props.clear();volley.shrines={};volley.player={18,19};
  for(int j=0;j<2;j++){
   const V pos={40.f+j*3,45.f};
   const float left=j?6.f:.008f;
   volley.arrows.push_back({pos,{15,0},left,11});
   volley.fireballs.push_back({pos,{8,0},left,12});
   volley.cinders.push_back({pos,{CinderSpeed,0},left,14,134+j});
   volley.venomGlobs.push_back({pos,{VenomSpeed,0},left,13,134+j});
   const float u=j?0.f:.998f;
   volley.boulders.push_back({pos,pos+V{4,0},pos+V{4*u,0},u*.8f,.8f,80,80,12,134+j});
  }
  PlayClock timeline;
  timeline.beginInput();timeline.advance(volley,1./120,{});
  check(volley.arrows.size()==1&&volley.fireballs.size()==1&&volley.cinders.size()==1&&
        volley.venomGlobs.size()==1&&volley.boulders.size()==1,"one projectile per volley remains in flight");
  const auto arrow=volley.arrows.front();
  const auto spell=volley.fireballs.front();
  const auto bolt=volley.cinders.front();
  const auto glob=volley.venomGlobs.front();
  const auto stone=volley.boulders.front();
  for(auto pass:{PlayClock::Pass::Render,PlayClock::Pass::Pointer}){
   {
    PlayClock::View view(timeline,volley,pass);
    auto halfway=[](float now,float start,float end){return std::abs(now-(start+end)*.5f)<.00001f;};
    check(halfway(volley.arrows[0].pos.x,43,arrow.pos.x)&&halfway(volley.arrows[0].remaining,6,arrow.remaining)&&
          halfway(volley.arrows[0].travelled,0,arrow.travelled),"flight distance tracks arrow position across a hit");
    check(halfway(volley.fireballs[0].pos.x,43,spell.pos.x)&&halfway(volley.fireballs[0].age,0,spell.age)&&
          halfway(volley.cinders[0].pos.x,43,bolt.pos.x)&&halfway(volley.venomGlobs[0].pos.x,43,glob.pos.x),
          "magic, cinders and venom continue smoothly past a hit");
    check(halfway(volley.boulders[0].pos.x,43,stone.pos.x)&&halfway(volley.boulders[0].age,0,stone.age)&&
          halfway(volley.boulders[0].height,80,stone.height),"stone position and height follow the same clock");
   }
   check(volley.arrows[0].pos.x==arrow.pos.x&&volley.arrows[0].remaining==arrow.remaining&&
         volley.arrows[0].travelled==arrow.travelled&&volley.fireballs[0].age==spell.age&&
         volley.cinders[0].remaining==bolt.remaining&&volley.venomGlobs[0].remaining==glob.remaining&&
         volley.boulders[0].height==stone.height&&volley.boulders[0].age==stone.age,
         "the view restores exact projectile state before the next simulation tick");
  }
  // An arrow fired between ticks may now occupy the previous survivor's slot.
  const V spawn=arrow.pos+V{.07f,0};
  volley.arrows.push_back({spawn,{15,0},6,11});
  PlayClock::View view(timeline,volley);
  check(volley.arrows[1].pos.x==spawn.x&&volley.arrows[1].remaining==6,"a new arrow never borrows the old flight");
 }
 // A release between ticks must select the same strike for each frame
 // split, including the exact half-tick at the power threshold.
 {
  Game sword;
  sword.enemies.clear();sword.props.clear();sword.shrines={};
  sword.player={62,43};sword.equipment[0]=item(Kind::Sword);
  for(double lead:{0.,.0039,.0044})for(int rate:{20,49,60,143,144,165,200,240,360}){
   for(double offset:{-3.e-6,0.,3.e-6}){
    Game duel=sword;
    PlayClock timer;
    timer.beginInput();timer.advance(duel,lead,{});
    check(duel.beginMeleeHold({1,0}),"begin precision hold");
    for(double left=62.5/120.+offset;left>1.e-12;){
     const double step=std::min(1./rate,left);
     timer.beginInput();timer.advance(duel,step,{});left-=step;
    }
    check(duel.releaseMeleeHold({1,0})&&
          (duel.activePowerMelee()!=PowerStyle::Count)==(offset>=0),
          "power strike release is independent of the frame interval");
   }
  }
 }
 // A hold starts at the press sample and includes the time up to release.
 // Neither a long preceding frame nor a short last frame may change it.
 {
  Game fixture;
  fixture.enemies.clear();fixture.props.clear();fixture.shrines={};
  fixture.forage.clear();fixture.player={62,43};
  for(Kind hand:{Kind::Sword,Kind::Axe,Kind::Dagger,Kind::Spear,Kind::Bow}){
   const bool bow=hand==Kind::Bow;
   for(double first:{.005,.048})for(double offset:{-3.e-6,0.,3.e-6}){
    Game duel=fixture;
    duel.equipment[0]=item(hand);
    const int ammo=duel.ammoCount();
    PlayClock timer;
    timer.beginInput();timer.advance(duel,.0039,{});
    timer.beginInput();timer.sampleAttackHold(duel,first);
    check(bow?duel.beginBow({1,0}):duel.beginMeleeHold({1,0}),"sampled hold starts");
    timer.advance(duel,first,{});
    check(bow?duel.bowDrawTime==-BowNockDuration:duel.heldAttackTime==0,
          "interval before the press cannot charge the weapon");
    const double last=.053-first;
    for(double left=(bow?134.5:62.5)/120.+offset-last;left>1.e-12;){
     const double step=std::min(.013,left);
     timer.beginInput();timer.sampleAttackHold(duel,step);timer.advance(duel,step,{});left-=step;
    }
    timer.beginInput();timer.sampleAttackHold(duel,last);
    const bool fired=bow?duel.releaseBow(true):duel.releaseMeleeHold({1,0});
    timer.advance(duel,last,{});
    check(fired&&(bow?duel.lastBowPower:duel.activePowerMelee()!=PowerStyle::Count)==(offset>=0),
          "release includes the final interval once for every weapon");
    check(duel.ammoCount()==ammo-int(bow),"one release consumes the right amount of ammunition");
   }
  }
  Game archer=fixture;
  archer.equipment[0]=item(Kind::Bow);
  const int ammo=archer.ammoCount();
  PlayClock timer;
  timer.beginInput();timer.sampleAttackHold(archer,.04);
  check(archer.beginBow({1,0}),"start a bow tap");timer.advance(archer,.04,{});
  timer.beginInput();timer.sampleAttackHold(archer,.05);
  check(archer.releaseBow(true)&&archer.bowReleaseQueued,"queue short bow tap");
  timer.advance(archer,.05,{});
  check(archer.ammoCount()==ammo&&std::abs(archer.bowDrawTime+BowNockDuration-.05f)<.00001f,
        "queue does not advance nocking twice on the release frame");
  for(int n=0;n<100;n++){
   timer.beginInput();timer.sampleAttackHold(archer,1./120.);timer.advance(archer,1./120.,{});
  }
  check(!archer.bowDrawing&&!archer.lastBowPower&&archer.ammoCount()==ammo-1,
        "a queued bow tap completes once after the button is up");
 }
 struct Trial {int first,second;float gap,bearing;int action;};
 const Trial trials[]={
  {1,3,4.262f,132.5f,4},{1,5,4.555f,55.8f,3},{1,7,3.359f,235.3f,3},
  {3,5,4.789f,349.f,2},{4,4,4.364f,15.f,3},{4,6,4.401f,154.5f,3},
  {4,6,4.438f,337.2f,2},{4,6,4.654f,339.6f,5},{5,5,2.538f,354.9f,2},
  {5,5,3.042f,158.7f,3},{10,10,2.952f,358.2f,3},{30,31,3.560f,346.9f,2},{4,7,4.512f,279.f,1}
 };
 for(const auto t:trials){
  Game start;
  start.activateField(enemyInfo(t.first).realm);
  start.props.clear();start.forage.clear();start.enemies.clear();start.shrines={};
  start.ridgeLight={true,true,true};start.equipment[2]={};
  start.attributes[int(Attribute::Vitality)]=150;start.hp=start.maxHp();start.level=32;
  start.player=start.inRidge()?ridge::Arena:start.inDesert()?V{36,34}:V{60,40};
  const float angle=t.bearing*AnimationPi/180.f;
  const V offset=V{std::cos(angle),std::sin(angle)}*t.gap;
  start.enemies={start.makeEnemy(8000,t.first,start.player+offset),start.makeEnemy(8001,t.second,start.player-offset)};
  start.update(1.f/60,{},false);
  const V axis=normalized(start.enemies[0].pos-start.player),side{-axis.y,axis.x};
  struct Result {float health;int wear,dodges;V a,b;};
  std::vector<Result> reference;
  for(int rate:{60,20,32,144,240,0}){
   auto g=start;
   PlayClock clock;
   int dodges=0;
   std::mt19937 irregular(123);
   if(t.action==1||t.action>=4){g.equipment[2]=item(Kind::Shield);g.holdShield(axis);}
   for(int beat=0;beat<(t.action==1?72:40);++beat){
    V move{};
    if(t.action==2||t.action==4)move=beat%8<2?side:beat%8==4||beat%8==5?side*-1:V{};
    if(t.action==3&&beat%7==2)g.startRoll((beat/7)%2?side:side*-1);
    if(t.action==5)g.shieldHeld=beat%3!=0;
    for(double left=.25;left>1e-8;){
     const double dt=std::min(left,rate?1./rate:(1+irregular()%49)*.001);
     clock.beginInput();clock.advance(g,float(dt),move);left-=dt;
     for(const auto& s:g.sounds)if(s.cue==Cue::Dodge)++dodges;
     g.sounds.clear();
    }
    const Result result{g.hp,g.equipment[2].empty()?-1:g.equipment[2].shieldWear,dodges,g.enemies[0].pos,g.enemies[1].pos};
    if(rate==60)reference.push_back(result);
    else{
     const auto& expected=reference[beat];
     check(expected.health==result.health&&expected.wear==result.wear&&expected.dodges==result.dodges,
           "refresh rate cannot change damage, guard wear or dodges in a paired attack");
     check(distance(result.a,expected.a)==0&&distance(result.b,expected.b)==0,
           "crowd and rush positions match at the same input time");
    }
   }
  }
 }
 // The camera must still advance between ticks. A render must restore
 // the exact state used for gameplay, saves and collision queries.
 Game g;g.enemies.clear();g.props.clear();g.shrines={};g.player={30,2};
 PlayClock clock;
 for(int i=1;i<=360;++i){
  clock.beginInput();clock.advance(g,1.f/360,{1,0});
  const float time=g.time,phase=g.animation.phase;
  const V player=g.player;
  {
   PlayClock::View view(clock,g);
   const float clockTime=std::max(0.f,i/360.f-1.f/240);
   check(std::abs(g.player.x-(30+WalkSpeed*clockTime))<.00002f,"smooth feet between physics updates");
  }
  check(g.time==time&&g.player.x==player.x&&g.animation.phase==phase,"render is transient");
 }
 const V simulated=g.player;
 V shown{};
 {
  PlayClock::View view(clock,g);
  shown=g.player;
  PlayClock::View pick(clock,g,PlayClock::Pass::Pointer);
  check(g.player.x==shown.x&&shown.x<simulated.x,"picking during rendering cannot interpolate twice");
 }
 clock.beginInput();
 {PlayClock::View pick(clock,g,PlayClock::Pass::Pointer);
  check(g.player.x==shown.x,"input uses the position that was just drawn");}
 check(g.player.x==simulated.x,"picking leaves the simulated position intact");
 // Sliding past a round trunk must not interpolate through its base.
 {
  Game turn;
  turn.enemies.clear();turn.forage.clear();turn.shrines={};
  turn.props={{{30,2},0,1}};
  const V start{30-propRadius(0)-HeroBodyRadius-.00002f,2};
  turn.player=start;
  PlayClock corner;
  corner.beginInput();corner.advance(turn,1.f/120,{.2f,1});
  const auto next=turn.player;
  check(turn.walkable(next)&&turn.walkable(start)&&!turn.walkable((start+next)*.5f),
        "trunk slide has a blocked chord between legal feet");
  V visual{};
  {
   PlayClock::View view(corner,turn);
   visual=turn.player;
   check(turn.walkable(visual)&&visual.y>start.y&&visual.y<next.y,"smooth view follows the trunk");
  }
  {PlayClock::View pick(corner,turn,PlayClock::Pass::Pointer);
   check(distance(visual,turn.player)==0,"a click follows the same curved motion");}
  check(distance(turn.player,next)==0,"curved camera motion cannot move the real hero");
 }
 // A lynx squeezed onto the bridge can cut the land/deck join
 // between two simulation samples. Reproduce the actual endpoints.
 {
  Game turn(57273);turn.activateField(WorldLocation::Ridge);
  turn.ridgeLight={true,true,true};turn.props.clear();turn.enemies.clear();
  const V start{58.6849251f,74.7754517f},finish{58.668026f,74.76017f};
  turn.enemies.push_back({2,FrostLynx,start,start,100,100});
  auto& lynx=turn.enemies.front();
  const float r=lynx.radius();
  check(!turn.blockedGround(start,r)&&!turn.blockedGround(finish,r)&&turn.blockedGround((start+finish)*.5f,r),
        "bank and bridge support the two ends of the step but not the chord");
  PlayClock step;step.beginInput();step.advance(turn,1./120,{});
  lynx.pos=finish;
  V drawn{};
  {PlayClock::View view(step,turn);drawn=lynx.pos;
   check(!turn.blockedGround(drawn,r)&&distance(drawn,start)<distance(finish,start)&&
         distance(drawn,finish)<distance(finish,start),"lynx keeps both feet on the bank or bridge");}
  step.beginInput();
  {PlayClock::View pick(step,turn,PlayClock::Pass::Pointer);
   check(distance(lynx.pos,drawn)==0,"pointer uses the same legal bank pose");}
  check(distance(lynx.pos,finish)==0,"bank pose does not change enemy position or next turn");
 }
 // Flight height and the vortex must use the same sub-tick as the
 // visible feet. Neither rendering nor picking may steer the real storm.
 {
  Game hill(147931);hill.activateField(WorldLocation::Ridge);
  hill.ridgeLight={true,true,true};hill.player={104.701141f,31.938110f};
  hill.enemies={hill.makeEnemy(1220,CopperOwl,ridge::Roost)};
  auto& owl=hill.enemies.front();
  owl.owlFlight=ridge::Flight::Storm;owl.owlClock=1.f;owl.owlTarget=owl.pos;
  owl.owlStormVelocity=normalized(hill.player-owl.pos)*ridge::StormSpeed;
  const auto start=owl;
  PlayClock timeline;timeline.beginInput();timeline.advance(hill,1./120,{});
  const auto end=owl;
  check(end.owlClock>start.owlClock&&distance(start.owlTarget,end.owlTarget)>.001f,
        "moving vortex covers part of a tick");
  const auto target=(start.owlTarget+end.owlTarget)*.5f;
  for(auto pass:{PlayClock::Pass::Render,PlayClock::Pass::Pointer}){
   {PlayClock::View view(timeline,hill,pass);
    check(std::abs(owl.owlClock-(start.owlClock+end.owlClock)*.5f)<.00001f&&distance(owl.owlTarget,target)<.00002f,
          "vortex and owl share the displayed tick");}
   check(owl.owlClock==end.owlClock&&owl.owlCooldown==end.owlCooldown&&distance(owl.owlTarget,end.owlTarget)==0&&
         distance(owl.owlStormVelocity,end.owlStormVelocity)==0,"view restores the exact active storm");
  }
  owl.owlFlight=ridge::Flight::Settle;owl.owlClock=0;
  {PlayClock::View view(timeline,hill);
   check(owl.owlClock==0,"a new phase cannot borrow a storm clock");}
 }
 // The slope is deliberately off the flat camera track.
 g.player={30,30};g.travelRemainder={};g.time=7200;clock.cancel();
 double walked=0;
 for(int i=0;i<300;++i){
  const V from=g.player;
  clock.beginInput();clock.advance(g,1.f/120,{1,0});walked+=g.surfaceDistance(from,g.player);
 }
 check(std::abs(walked-WalkSpeed*2.5)<.0004&&g.player.x<39.499f,
       "hill movement keeps the surface speed rather than the horizontal speed");
 check(g.time==7202.5f,"the field clock does not drift after two hours");
 // Pause between ticks. A fresh session must not inherit a partial
 // step, or interpolate between poses from two different save slots.
 clock.beginInput();
 g.time=0;g.player={30,2};g.travelRemainder={};
 clock.beginInput();clock.advance(g,1.f/360,{1,0});
 {PlayClock::View view(clock,g);
  check(g.time==0&&g.player.x==30,"no catch-up or stale camera after a menu");}
 clock.beginInput();clock.advance(g,1.f/60,{1,0});
 g.time=600;g.player={30,2};
 clock.beginInput();clock.advance(g,1.f/120,{1,0});
 check(g.time==float(600.+1./120),"a changed world clock starts a new timeline");
 // The tower keeps the field clock when the hero arrives. Time spent
 // there must stay in sync with timed buffs even after a long expedition.
 g.enterMageTower();g.dawnQuest=DawnQuest::AtTower;
 for(int hz:{30,60,144,240,360}){
  g.time=18000;g.speedSeconds=2;
  for(int n=0;n<2*hz;++n){
   clock.beginInput();clock.advance(g,1./hz,{});
  }
  check(g.time==18002&&g.speedSeconds==0,"tower clock follows elapsed time at every refresh rate");
 }
 g.dawnQuest=DawnQuest::Returning;
 clock.beginInput();clock.advance(g,.02,{});
 check(g.time==18002,"tower transition keeps its own clock");
 g.dawnQuest=DawnQuest::AtTower;g.time=250;
 clock.beginInput();clock.advance(g,.1,{});
 check(g.time==250.05f,"tower clock resets on load and respects the simulation cap");
 g.location=WorldLocation::Forest;g.player={30,2};
 clock.beginInput();clock.advance(g,1./360,{});
 check(g.time==250.05f,"tower fractions do not leak into field combat");
}
