#pragma once
#include "enemy_ability_fixture.hpp"
void travellingWaveOrderTests(){
 // Recovery ends just after the projectile arrives. Only a survivor
 // can commit to the new ability and spend its cooldown.
 for(int type:{int(CopperScarabType),int(SandCobraType),int(BellKeeper)})for(int parts:{1,3,12})for(bool lethal:{false,true}){
  auto g=enemyAbilityArena(type,type==BellKeeper?1.6f:1.15f);g.shrines={};g.level=30;
  auto& caster=g.enemies.front();
  caster.attack=.05f;caster.keeperRootsCd=10;
  const float offset=caster.radius()+.09f+.012f*16;
  g.arrows.push_back({caster.pos+V{offset,0},{-16,0},5,lethal?9999.f:25.f});
  for(int n=0;n<parts;n++)g.update(.05f/parts,{},false);
  check(caster.alive!=lethal&&g.arrows.empty()&&caster.abilityCasts==int(!lethal)&&
        (caster.abilityCd>0)==!lethal,"a projectile can prevent the next cast before the attack cooldown expires");
 }
 for(int type:{int(CopperScarabType),int(BellKeeper),int(ShardHedgehog)}){
  auto arena=enemyAbilityArena(type,2.4f);
  arena.shrines={};arena.level=30;
  const bool shard=type==ShardHedgehog;
  const auto& spec=enemyAbilityProfile(type);
  const float first=shard?ShardOrigin:CopperWaveInner,last=shard?ShardReach:waveReach(type);
  const float margin=HeroBodyRadius+(shard?ShardThickness:.16f);
  const float range=distance(arena.enemies[0].pos,arena.player);
  const float atHero=spec.windup+(range-margin-first)*spec.active/(last-first);
  for(int steps:{1,3,12})for(bool lethal:{false,true})for(float impact:{0.f,.011f,.040f}){
   auto g=arena;
   auto& caster=g.enemies.front();
   caster.abilityAge=atHero-impact;caster.abilityDirection={1,0};caster.abilityCd=4;
   caster.hp=1;caster.attack=2;caster.behavior=EnemyBehavior::Chase;
   if(shard){
    g.launchFan(caster,caster.pos,true,(caster.abilityAge-spec.windup)*ShardSpeed);
    caster.abilityMask=1;
   }
   if(lethal)g.hp=1;
   constexpr float arrival=.029f;
   const float hp=g.hp,flown=range-caster.radius()-.09f-20*arrival;
   Arrow shot{g.player-V{flown,0},{-20,0},10.f,99999.f};
   shot.travelled=flown;g.arrows={shot};
   for(int i=0;i<steps;i++)g.update(.05f/steps,{},false);
   check((g.hp<hp)==(shard||impact<arrival)&&caster.alive==(lethal&&impact<arrival),
         "a lethal arrow stops a caster-bound wave but not an airborne shard");
  }
 }
}
// A cooldown expiring inside a frame gives only the remaining part of that
// frame to the windup. Check the last instant before release as well as the first after it.
void enemyReadinessTests(){
 auto advance=[](Game& game,double until,int hz){
  while(until>.0000001){
   float dt=float(std::min(until,1./hz));game.update(dt,{},false);until-=dt;
  }
 };
 struct Cast{int type;float range;bool roots=false;};
 for(auto sample:{Cast{SandCobraType,4.1f},Cast{CopperScarabType,2.95f},Cast{ObsidianSentinelType,4.2f},
                  Cast{EmberDrakeType,4.1f},Cast{BellKeeper,4.3f,true},Cast{BellKeeper,3.05f},
                  Cast{ShardHedgehog,4.05f},Cast{EclipseMoth,4.45f}}){
  auto arena=enemyAbilityArena(sample.type,sample.range);arena.shrines={};
  // Stand on the causeway leading to the bell tower. The east bank
  // ends before the outer edge of the binding circle.
  if(sample.type==BellKeeper)arena.player=marsh::Guardian+normalized(V{92,52}-marsh::Guardian)*sample.range;
  check(arena.walkable(arena.player)&&arena.canSeePlayer(arena.enemies.front()),"special attack target is visible on walkable ground");
  const auto& spec=sample.roots?MarshRoots:enemyAbilityProfile(sample.type);
  for(int hz:{20,40,60,144})for(bool recovering:{false,true}){
   auto g=arena;auto& caster=g.enemies.front();
   constexpr float delay=.04f;
   caster.keeperRootsCd=caster.abilityCd=4.f;
   (sample.roots?caster.keeperRootsCd:caster.abilityCd)=recovering?0.f:delay;
   caster.attack=recovering?delay:0.f;
   const float hp=g.hp;
   advance(g,double(delay)+spec.windup-.0006,hz);
   check(caster.abilityCasts==1&&caster.abilityMask==0&&std::abs(caster.abilityAge-(spec.windup-.0006f))<.00004f&&
         g.hp==hp&&!g.rootBound()&&g.venomGlobs.empty(),"enemy windup cannot use time from an earlier cooldown");
   g.update(.0012f,{},false);
   const auto attack=caster.activeAbility();
   const bool landed=sample.roots?g.rootBound():attack==EnemyAbility::VenomFan?g.venomGlobs.size()==3:
                     attack==EnemyAbility::ShardVolley||attack==EnemyAbility::CopperWave?caster.abilityAge>=spec.windup:g.hp<hp;
   check(landed&&caster.abilityCasts==1,"special attack commits immediately after its full windup");
  }
 }
 // A natural first cast or the keeper's first binding can become ready
 // at the end of a melee cycle. Ties belong to the special. A swing
 // that's already started, even narrowly, keeps its turn.
 for(auto sample:{Cast{CopperScarabType,1.14f},Cast{EmberDrakeType,1.18f},Cast{BellKeeper,1.6f,true}}){
  const int type=sample.type;
  auto arena=enemyAbilityArena(type,sample.range);arena.shrines={};
  if(sample.roots)arena.player=marsh::Guardian+normalized(V{92,52}-marsh::Guardian)*sample.range;
  arena.attributes[int(Attribute::Vitality)]=40;arena.hp=arena.maxHp();
  const double ready=sample.roots?MarshRootsFirstDelay:3.;
  for(int hz:{20,60,115,125,144,240,360,480})for(double edge:{-.0006,0.,.0006}){
   auto g=arena;auto& caster=g.enemies.front();
   caster.attack=ready-2.*enemyInfo(type).cooldown+edge;
   caster.abilityCd=sample.roots?6.:3.;
   advance(g,ready+.012,hz);
   const bool special=edge>=0;
   check(!g.dead()&&caster.abilityCasts==int(special)&&caster.abilityBusy()==special&&
         (caster.windup>0)!=special&&caster.keeperRootsCasting==(special&&sample.roots),
         "a shared melee and ability deadline keeps the same priority regardless of frame time");
  }
 }
 // A ready melee attack can start when the spell recovery ends. Counting
 // one more frame between the two changes even the next choice of attack.
 for(auto sample:{Cast{CopperScarabType,1.14f},Cast{SandCobraType,1.14f},Cast{ObsidianSentinelType,1.14f},
                  Cast{EmberDrakeType,1.18f},Cast{BellKeeper,1.6f},Cast{BellKeeper,1.6f,true},Cast{EclipseMoth,1.48f}}){
  auto arena=enemyAbilityArena(sample.type,sample.range);arena.shrines={};
  if(sample.type==BellKeeper)arena.player=marsh::Guardian+normalized(V{92,52}-marsh::Guardian)*sample.range;
  arena.attributes[int(Attribute::Vitality)]=20;arena.hp=arena.maxHp();
  const auto& spec=sample.roots?MarshRoots:enemyAbilityProfile(sample.type);
  check(arena.walkable(arena.player)&&arena.canSeePlayer(arena.enemies.front()),"a visible target in range of both attacks");
  for(int hz:{20,27,60,144,360}){
   auto g=arena;auto& caster=g.enemies.front();
   caster.abilityCd=sample.roots?5.f:0.f;
   caster.keeperRootsCd=sample.roots?0.f:5.f;
   advance(g,double(spec.duration())+meleeWindup(sample.type)-.0006,hz);
   const float hp=g.hp;
   check(caster.abilityCasts==1&&std::abs(caster.windup-.0006f)<.00015f&&hp>0,
         "full melee warning follows exactly one special recovery");
   g.update(.0012f,{},false);
   check(caster.strike>0&&g.hp<hp,"the first follow-up hit lands on schedule");
  }
 }
 {
  auto arena=enemyAbilityArena(BellKeeper,2.4f);
  arena.player=marsh::Guardian+normalized(V{92,52}-marsh::Guardian)*2.4f;
  arena.shrines={};
  auto& boss=arena.enemies.front();boss.keeperRootsCd=1.5f;
  for(int hz:{20,60,144,240}){
   auto g=arena;auto& caster=g.enemies.front();
   advance(g,double(enemyAbilityProfile(BellKeeper).duration())+.011,hz);
   check(caster.keeperRootsCasting&&caster.abilityCasts==2&&std::abs(caster.abilityAge-.011f)<.00015f,
         "the next roots cast cannot borrow time from bell recovery");
   check(distance(caster.pos,boss.pos)<.0001f,"no movement before either cast finishes");
  }
 }
 for(int type:{int(BoarType),int(CinderhornType),int(SlateIbex),int(FrostLynx),int(CopperOwl),int(StoneGuardianType),int(VolcanoBossType)}){
  auto arena=enemyAbilityArena(type,type==FrostLynx?3.8f:4.15f);arena.shrines={};
  const bool rush=chargingSpecies(type),owl=type==CopperOwl,stone=type==StoneGuardianType;
  const float duration=rush?chargeProfile(type).windup:owl?ridge::Lift:stone?BoulderWindup:VarkhorFirstFissure;
  for(int hz:{20,40,60,144})for(float wait:{.01999f,.1f}){
   auto g=arena;auto& e=g.enemies.front();const float health=g.hp;
   if(rush)e.boarChargeCd=wait;
   else if(owl){e.owlStormCd=wait;e.owlCooldown=1.f;}
   else if(stone)e.boulderCd=wait;
   else e.eruptionCd=wait;
   auto triggered=[&](){
    return rush?e.boarCharges>0:owl?e.owlFlight==ridge::Flight::Storm:stone?e.boulderThrows>0:g.hp<health;
   };
   advance(g,double(wait)+duration-.0006,hz);
   check(!triggered(),"no early rush, tornado, throw or fissure");
   g.update(.0012f,{},false);
   check(triggered(),"rush, tornado, throw or fissure is not delayed until a later frame");
  }
 }
 for(int hz:{20,60,144})for(float margin:{-.004f,.004f}){
  auto g=enemyAbilityArena(ObsidianSentinelType,4.2f);g.shrines={};
  auto& e=g.enemies.front();e.abilityCd=.02f;
  double impact=double(e.abilityCd)+e.abilityProfile().windup;
  float hp=g.hp;
  advance(g,impact-RollProtection+margin,hz);
  check(g.startRoll({-1,0}),"hero rolls directly toward the incoming cleave");
  advance(g,RollProtection-margin+.05,hz);
  check((g.hp==hp)==(margin>0),"a timed roll gives the same protection at every frame rate");
 }
}
void abilityRimTests(){
 // Finish a real sidestep on each inclusive warning line. The selected
 // lanes include a hill in the caldera and a sprint on the final pulse.
 struct Case{int type;V from;float range;V offset;int pulse=0;};
 const float flank=2.25f*std::sqrt(1.f/(.819152f*.819152f)-1);
 for(auto c:{Case{BellKeeper,{106.518f,23.448f},3,{0,-MarshRootsRadius}},
             Case{ObsidianSentinelType,{94.681f,102.647f},3,{0,-.72f}},
             Case{ObsidianSentinelType,{26.722f,47.137f},3,{2.2f,0}},
             Case{ObsidianSentinelType,{92.359f,104.933f},3,{-2.7f,0}},
             Case{ObsidianSentinelType,{62.332f,92.343f},3,{-2.7f,0}},
             Case{EmberDrakeType,{49.877f,34.404f},3,{1.8f,0}},
             Case{EmberDrakeType,{30.174f,45.569f},2.25f,{0,-flank},1},
             Case{EmberDrakeType,{94.926f,19.428f},3,{1.8f,0},2},
             Case{EclipseMoth,{109.501f,34.323f},2.05f,{0,-.82f}},
             Case{EclipseMoth,{104.081f,27.666f},4.25f,{0,-1.02f}}}){
  auto arena=enemyAbilityArena(c.type);arena.shrines={};
  auto& caster=arena.enemies.front();
  caster.pos=caster.home=c.from;arena.player=c.from+V{c.range,0};
  const bool roots=c.type==BellKeeper;
  if(roots){caster.keeperRootsCd=0;caster.abilityCd=4;}
  const double impact=(roots?MarshRoots:enemyAbilityProfile(c.type)).windup+c.pulse*.35f;
  const V move=normalized(c.offset);
  for(int hz:{20,59,144,240,360})for(float beyond:{-.0001f,0.f,.0001f}){
   auto g=arena;
   const V lane=c.offset+move*beyond;
   double span=0;
   for(int i=0;i<128;i++)span+=g.surfaceDistance(g.player+lane*(i/128.f),g.player+lane*((i+1)/128.f));
   const bool run=c.pulse==2;
   if(run){g.equipment[4]=item(Kind::Boots);g.speedSeconds=40;}
   double lo=0,hi=impact;
   for(int i=0;i<26;i++){
    const double mid=(lo+hi)*.5;
    if(g.walkDistance(float(mid),float(mid),true,run)<span)lo=mid;else hi=mid;
   }
   const double begin=impact-hi;
   double time=0;
   bool fired=false,hit=false;
   while(time<impact+.007-1e-7){
    const bool walking=time>=begin-1e-7;
    const float dt=std::min(1.f/hz,float((walking?impact+.007:begin)-time));
    const auto hp=g.hp;
    g.update(dt,walking?move:V{},false,walking&&run);time+=dt;
    if(g.enemies.front().abilityMask&(1<<c.pulse)){
     fired=true;hit=roots?g.rootBound():g.hp<hp;break;
    }
   }
   check(fired&&hit==(beyond<=0),"a marked impact includes the rim but a step just beyond it escapes");
  }
 }
}
void abilityTriggerEdgeTests(){
 // Finish a recovery just as the hero crosses either limit. The same
 // intended distance can round up or down at different map coordinates.
 for(bool roots:{false,true})for(bool close:{false,true}){
  const int type=roots?BellKeeper:CopperScarabType;
  auto arena=enemyAbilityArena(type);arena.shrines={};
  auto& caster=arena.enemies.front();
  caster.pos=caster.home=roots?V{57,107}:V{23,71};
  const auto& spec=roots?MarshRoots:enemyAbilityProfile(type);
  const V axis=normalized(V{1,-1});
  const float sign=close?-1.f:1.f,range=close?spec.minRange:spec.maxRange;
  constexpr float delay=.078062f;
  caster.abilityCd=roots?5:delay;caster.keeperRootsCd=roots?delay:9;
  caster.attack=caster.strike=delay;
  const float step=arena.walkDistance(delay,delay,true,false);
  for(float gap:{-.00015f,0.f,.00015f})for(int hz:{20,60,144,480}){
   auto g=arena;
   g.player=caster.pos+axis*(range+(gap-step)*sign);
   double time=0;
   while(time<delay-1e-8){
    const float dt=std::min(1.f/hz,float(delay-time));
    g.update(dt,axis*sign,false);time+=dt;
   }
   const auto& e=g.enemies.front();
   check(g.walkable(g.player)&&std::abs(distance(g.player,e.pos)-range-gap*sign)<.00002f&&
         e.abilityCasts==(gap<=0)&&e.keeperRootsCasting==(roots&&gap<=0),
         "special attacks include both range limits when the last recovery step ends there");
  }
 }
}
void afterCastFootingTests(){
 // Enter melee reach during the last tenth of the wave or pollen
 // recovery. A free step would turn the longer retreat into a hit.
 for(int type:{CopperScarabType,EclipseMoth}){
  auto arena=enemyAbilityArena(type);arena.shrines={};
  auto& caster=arena.enemies.front();
  caster.pos=caster.home=type==CopperScarabType?V{23,71}:V{103,21};
  const auto& spec=enemyAbilityProfile(type);
  constexpr double lead=.10;
  arena.player=caster.pos+V{float(arena.normalAttackRange(caster)-.006+WalkSpeed*lead),0};
  for(double retreat:{.086,.098})for(int hz:{20,24,60,144,480}){
   auto g=arena;
   double time=0;
   auto until=[&](double end,V dir={}){
    while(time<end-1e-8){
     const float dt=std::min(1.f/hz,float(end-time));
     g.update(dt,dir,false);time+=dt;
    }
   };
   until(spec.duration()-lead);
   const float hp=g.hp;
   until(spec.duration(),{-1,0});
   const auto& e=g.enemies.front();
   check(e.abilityCasts==1&&distance(caster.pos,e.pos)<.00001f&&std::abs(e.windup-meleeWindup(type))<.00005f,
         "finishing a special cannot grant an extra approach stride before a follow-up");
   const double impact=double(spec.duration())+meleeWindup(type);
   until(impact-retreat);
   until(impact+.001,{1,0});
   check(e.strike>0&&(g.hp<hp)==(retreat<.09),"retreat beyond the original reach avoids the follow-up blow");
  }
 }
}
void copperWaveContactTests(){
 // The archer's usual orbit lies outside the scarab's wave. The bell
 // reaches it, but a roll through the front still avoids the pulse.
 for(int type:{int(CopperScarabType),int(BellKeeper)})for(int hz:{20,30,60,144,240}){
  auto base=enemyAbilityArena(type);base.shrines={};
  auto& caster=base.enemies.front();
  const bool keeper=type==BellKeeper;
  const auto& spec=enemyAbilityProfile(type);
  caster.pos=caster.home=keeper?V{47,31}:V{52,106};
  caster.keeperRootsCd=MarshRoots.cooldown;
  const V outward=normalized(keeper?V{1,-1}:V{-1,1});
  constexpr float orbit=4.1f;
  base.player=caster.pos+outward*orbit;
  const float reach=waveReach(type);
  check(base.walkable(base.player)&&std::abs(reach-(keeper?4.8f:3.4f))<.0001f,
        "distinct outer limits for the bell and the copper scarab");
  for(bool dodge:{false,true}){
   auto g=base;
   // Start the scarab's cast directly, as though the hero just retreated.
   if(!keeper){g.enemies[0].abilityAge=0;g.enemies[0].abilityCd=spec.cooldown;}
   double clock=0;
   const double rollAt=spec.windup+.47;
   const double stop=spec.windup+spec.active+.07;
   auto until=[&](double t){
    while(clock+1e-8<t){double part=std::min(t-clock,1./hz);g.update(float(part),{},false);clock+=part;}
   };
   until(rollAt);
   check(g.hp==base.hp&&(!keeper||g.enemies[0].abilityCasts==1),
         "the warning alone cannot damage an archer at range");
   if(dodge&&keeper)check(g.startRoll(outward*-1.f),"roll into the warning band");
   until(stop);
   check((base.hp>g.hp)==(keeper&&!dodge),"only the active bell reaches a stationary archer on the outer lane");
  }
 }

 for(int type:{int(CopperScarabType),int(BellKeeper)}){
  const bool boss=type==BellKeeper;
  const auto& spec=enemyAbilityProfile(type);
  auto arena=enemyAbilityArena(type);arena.shrines={};
  auto& caster=arena.enemies.front();
  caster.pos=caster.home=boss?V{47,31}:V{52,106};
  caster.keeperRootsCd=MarshRoots.cooldown;
  if(boss)arena.equipment[4]=item(Kind::Boots);
  const V dir=normalized(boss?V{1,-1}:V{-1,1});
  const float outer=waveReach(type);
  const float growth=(outer-CopperWaveInner)/spec.active;
  const float speed=(boss?BootsSpeed:WalkSpeed)*RunMultiplier;
  // Arrange a single tangent at full speed. At 20 Hz the target is
  // outside the expanding band at BOTH ends of the contact frame.
  const V normal=rotateAbilityDirection(dir,std::acos(growth/speed));
  constexpr float phase=.112035f,lead=.4698f;
  const float radius=copperWaveRadius(phase/spec.active,outer)+HeroBodyRadius+.16f;
  const double delay=spec.windup+double(phase)-lead;
  for(float gap:{-.0001f,0.f,.0001f})for(int hz:{20,59,132,165,240}){
   auto g=arena;
   g.player=caster.pos+normal*(radius+gap)-dir*g.walkDistance(lead,lead,true,true);
   double time=0;
   while(time<spec.windup+spec.active+.01){
    const bool waiting=time<delay-1e-8;
    const float dt=waiting?std::min(1.f/hz,float(delay-time)):1.f/hz;
    g.update(dt,waiting?V{}:dir,false,!waiting);time+=dt;
   }
   check(g.enemies.front().abilityCasts==1&&(g.hp<arena.hp)==(gap<=0),
         "an expanding wave hits a moving tangent but misses the outside lane");
   auto& wave=g.enemies.front();
   wave.abilityAge=spec.windup+spec.active-.029f;
   const V end=caster.pos+dir*(outer+HeroBodyRadius+.16f+gap);
   const auto contact=g.waveContact(wave,.04f,caster.pos,caster.pos,end,end);
   check((contact.elapsed>=0)==(gap<=0),"the wave stops at its outer radius independent of rounding");
  }
 }
}
void shardContactTests(){
 const float margin=HeroBodyRadius+ShardThickness;
 // Step across the fan during the warning, or retreat to its very tip.
 // The adjacent rays must not reach the same spot.
 for(int ray:{-1,0,1,2})for(float beyond:{-.0001f,0.f,.0001f}){
  auto arena=enemyAbilityArena(ShardHedgehog,4.f);arena.shrines={};
  const float angle=ShardAngles[2+std::max(ray,0)];
  const float side=(4.f*std::sin(angle)+margin+beyond)/std::cos(angle);
  const V step=ray<0?V{ShardReach+margin+beyond-4.f,0}:V{0,side};
  const double move=arena.surfaceDistance(arena.player,arena.player+step)/WalkSpeed;
  for(int hz:{20,59,132,165,240}){
   auto g=arena;
   double time=0;
   while(time<ShardVolley.windup+ShardVolley.active+.01){
    const bool walk=time<move-1e-8;
    const float dt=walk?std::min(1.f/hz,float(move-time)):1.f/hz;
    g.update(dt,walk?normalized(step):V{},false);time+=dt;
   }
   check(g.enemies.front().abilityCasts==1&&distance(g.player,arena.player+step)<.00003f&&
         (g.hp<arena.hp)==(ray<0||beyond<=0),"a shard keeps its side clearance and flies past the old tip");
  }
 }
 // The aim check and a volley already in flight must agree at the base
 // of a real obstacle, including the case where the ray just touches it.
 Game ridgeMap(12593);ridgeMap.activateField(WorldLocation::Ridge);ridgeMap.ridgeLight={true,true,true};
 const V dir{.95727247f,.28918785f},normal{-dir.y,dir.x};
 for(float gap:{-.0001f,0.f,.0001f})for(int hz:{20,60,144,240}){
  auto g=ridgeMap;
  const V from=V{97,85}-dir*1.5f-normal*(.42f+ShardCoverPadding+gap);
  g.player=from+dir*4.55f;
  g.enemies={g.makeEnemy(1220,ShardHedgehog,from)};
  auto& e=g.enemies.front();
  const bool lane=g.canAimEnemyAbility(e,from,g.player);
  e.abilityAge=ShardVolley.windup-.0089f;e.abilityDirection=normalized(g.player-from);
  e.abilityCasts=1;e.abilityCd=7;e.behavior=EnemyBehavior::Chase;
  for(int i=0;i<.59f*hz;i++)g.update(1.f/hz,{},false);
  check(lane==(gap>0)&&(g.hp<ridgeMap.hp)==lane,"a tangent post blocks both shard targeting and flight");
 }
}
void pollenApproachTests(){
 // Aim on either side of the safe gap. The outside edge of the first
 // patch is also a useful test of lateral movement during the windup.
 struct Case{V from,axis,step;float range,walk;bool sidestep=false;};
 const V stairs{-.57282588f,.81967708f};
 for(auto c:{Case{ridge::Arena,{1,0},{},3.1f,0},
             Case{ridge::Arena,{1,0},{1,0},3.1f,.18f},
             Case{ridge::Arena,{1,0},{0,1},3.1f,.15f,true},
             Case{{40.62900162f,94.64400482f},stairs,stairs*-1,2.9423f,.09f}}){
  auto arena=enemyAbilityArena(EclipseMoth);arena.shrines={};
  auto& caster=arena.enemies.front();
  caster.pos=caster.home=c.from;arena.player=c.from+c.axis*c.range;
  double reference=-1;
  for(int hz:{480,20,30,60,144,240})for(int sign:{0,-1,1}){
   if(sign&&c.walk>0)continue;
   auto g=arena;const auto& moth=g.enemies.front();
   double now=0,start=-1;
   const double roll=reference+LunarPollen.windup-RollProtection+sign*.012;
   bool dodging=false;
   while(now<1.6&&!moth.abilityMask){
    const bool walking=now<c.walk-1.e-7;
    double dt=1./hz;
    if(walking)dt=std::min(dt,c.walk-now);
    if(sign&&!dodging){
     if(now<roll-1.e-7)dt=std::min(dt,roll-now);
     else{dodging=g.startRoll(c.axis);check(dodging,"roll toward the second pollen patch");}
    }
    g.update(float(dt),walking?c.step:V{},false);now+=float(dt);
    if(start<0&&moth.abilityBusy())start=now-moth.abilityAge;
   }
   if(reference<0)reference=start;
   check(start>0&&std::abs(start-reference)<.00025&&moth.abilityMask==1,
         "the moth commits when a patch reaches the hero, including on the stairs");
   check((g.hp<arena.hp)==(sign<=0&&!c.sidestep),"a sidestep or a timely roll escapes the same patch at every rate");
  }
 }
}
void pollenRouteTests(){
 struct Route{unsigned seed;V origin,aim;float range;};
 for(auto r:{Route{334264,{99.18200684f,85.00200653f},{-.27805924f,-.96056393f},3.1833f},
             Route{178923,{103.1750031f,32.10300064f},{.99863522f,.05222745f},3.0941f}}){
  Game arena(r.seed);arena.activateField(WorldLocation::Ridge);
  arena.player=r.origin+r.aim*r.range;
  arena.enemies={arena.makeEnemy(8032,EclipseMoth,r.origin)};
  arena.enemies.front().abilityCd=0;
  V reference{};
  for(int hz:{480,20,24,30,45,144}){
   auto g=arena;const auto& moth=g.enemies.front();
   double now=0;
   while(now<.28&&!moth.abilityBusy()){
    bool moving=now<.15-1e-7;
    const float dt=float(moving?std::min(.15-now,1./hz):1./hz);
    g.update(dt,moving?V{-r.aim.y,r.aim.x}:V{},false);now+=dt;
   }
   if(hz==480)reference=moth.pos;
   check(moth.abilityBusy()&&distance(reference,moth.pos)<.001f,
         "a moth can cast before an obstacle further along the path to melee");
  }
 }
}
void movingAbilityTargetTests(){
 // Aim while the hero steps sideways. Starting a windup at time zero
 // must not give the caster the first frame of movement for free.
 struct Case{int type;float range;bool roots=false;};
 for(auto sample:{Case{BellKeeper,2.2f,true},Case{BellKeeper,2.5f},Case{ObsidianSentinelType,3.7f},
                  Case{SandCobraType,4.4f},Case{CopperScarabType,2.1f},Case{EmberDrakeType,2.45f},
                  Case{EclipseMoth,4.45f},Case{ShardHedgehog,3.6f}}){
  auto arena=enemyAbilityArena(sample.type,sample.range);arena.shrines={};
  auto& ready=arena.enemies.front();
  if(sample.roots){ready.keeperRootsCd=0;ready.abilityCd=4;}
  for(int hz:{20,60,144})for(int sign:{-1,1}){
   auto g=arena;auto& caster=g.enemies.front();
   const V start=g.player,move{0,float(sign)};
   const float first=1.f/hz;
   g.update(first,move,false);
   check(caster.abilityCasts==1&&std::abs(caster.abilityAge-first)<.00001f&&
         distance(caster.abilityDirection,normalized(start-caster.pos))<.00001f&&
         (!sample.roots||distance(caster.keeperRootsTarget,start)==0),
         "ready casts lock the direction and root marker before the first sidestep");
   if(!sample.roots&&sample.type!=ObsidianSentinelType)continue;
   const float width=sample.roots?MarshRootsRadius:.72f;
   const float runFor=(width+.06f)/WalkSpeed;
   const float end=caster.abilityProfile().windup+.01f;
   for(float at=first;at<end;){
    const bool walk=at<runFor;
    const float step=std::min(first,(walk?runFor:end)-at);
    g.update(step,walk?move:V{},false);at+=step;
   }
   check(caster.abilityMask==1&&g.hp==arena.hp&&!g.rootBound(),
         "a sidestep past the warning clears both the cleave and the roots at every rate");
  }
 }
 auto enter=enemyAbilityArena(ObsidianSentinelType,5.25f);enter.shrines={};
 const auto& caster=enter.enemies.front();
 // Measure the crossing independently on a pursuit with casting disabled.
 // A long update may now contain both the last stride and part of the warning.
 float outside=0,inside=.05f;
 for(int k=0;k<15;k++){
  auto walk=enter;
  auto& walking=walk.enemies.front();walking.abilityCd=1;
  const float t=(outside+inside)*.5f;
  walk.update(t,{-1,0},false);
  if(distance(walk.player,walking.pos)>caster.abilityProfile().maxRange)outside=t;
  else inside=t;
 }
 auto edge=enter;
 edge.update(inside,{-1,0},false);
 const auto& atRange=edge.enemies.front();
 check(atRange.abilityCasts==1&&atRange.abilityAge==0&&atRange.abilityCd==atRange.abilityProfile().cooldown,
       "stepping into range starts a fresh warning without time from the approach");
 enter.update(.05f,{-1,0},false);
 check(caster.abilityCasts==1&&std::abs(caster.abilityAge-(.05f-inside))<.00015f&&
       std::abs(caster.abilityCd+caster.abilityAge-caster.abilityProfile().cooldown)<.00001f,
       "only the time after entering range can count toward the warning and cooldown");
 auto delay=enemyAbilityArena(BellKeeper,2.2f);delay.shrines={};
 auto& keeper=delay.enemies.front();keeper.keeperRootsCd=.05f;keeper.abilityCd=4;
 delay.update(.05f,{0,1},false);
 check(keeper.keeperRootsCasting&&distance(keeper.keeperRootsTarget,delay.player)==0&&keeper.abilityAge==0,
       "a root marker locks the new position when the cooldown ends after movement");
 auto direct=enemyAbilityArena(SandCobraType,4.4f);direct.shrines={};
 direct.enemies.front().abilityCd=.05f;
 direct.update(.05f,{},false);
 const auto& straight=direct.enemies.front();
 check(straight.abilityCasts==1&&straight.abilityAge==0&&distance(straight.abilityDirection,normalized(direct.player-straight.pos))<.00001f,
       "a stationary hero remains at the centre of the venom fan after the last stride");
 // A caster that is still chasing at the start of the frame keeps the
 // whole final stride. Its warning starts at the end of that movement.
 auto cobra=enemyAbilityArena(SandCobraType,4.4f);cobra.shrines={};
 auto& snake=cobra.enemies.front();snake.abilityCd=.05f;
 const V beforeStride=cobra.player;
 auto chase=cobra;chase.enemies.front().abilityCd=1;
 chase.update(.05f,{0,1},false);cobra.update(.05f,{0,1},false);
 // Measure this stride on the slope. Flat-ground walk speed would
 // miss the actual direction even with an unobstructed line of fire.
 const V observed=(cobra.player-beforeStride+cobra.travelRemainder)*20.f;
 check(snake.abilityCasts==1&&snake.abilityAge==0&&distance(snake.pos,chase.enemies.front().pos)<.0001f&&
       distance(snake.abilityDirection,normalized(Game::leadAlongArc(cobra.player-snake.pos,observed,.76f,.70f)))<.00001f,
       "the cobra finishes its last chase stride before aiming from the new position");
 auto drake=enemyAbilityArena(EmberDrakeType,2.45f);drake.shrines={};
 drake.enemies.front().abilityCd=.173f;
 check(drake.quickTransfer({Place::Bag,3}),"put on boots for a sidestep past the breath cone");
 auto strafe=[](Game g,int hz){
  constexpr float duration=.173f+2.039f/BootsSpeed;
  for(float t=0;t<duration;){
   const float dt=std::min(1.f/hz,duration-t);
   g.update(dt,{0,1},false);t+=dt;
  }
  for(int n=0;n<hz*3/4;n++)g.update(1.f/hz,{},false);
  return g;
 };
 const auto coarse=strafe(drake,20),fine=strafe(drake,240);
 check(coarse.enemies.front().abilityMask==1&&fine.enemies.front().abilityMask==1&&
       distance(coarse.enemies.front().pos,fine.enemies.front().pos)<.001f&&
       coarse.hp==fine.hp&&fine.hp<drake.hp,"a moving drake breathes from the same place at the edge of its cone");
}
void rangedPursuitTests(){
 // Press a diagonal against the desert boundary. Only the free axis
 // moves. A blocked key must not make the venom fan point through a wall.
 for(int hz:{20,60,144,240})for(float sign:{-1.f,1.f}){
  auto g=enemyAbilityArena(SandCobraType);g.shrines={};
  const V start{MapWalkMin,17};
  g.player=start;
  auto& snake=g.enemies.front();
  snake=g.makeEnemy(4822,SandCobraType,start+V{3.2f,-2.35f*sign});
  snake.abilityCd=1./hz;
  g.update(1.f/hz,{-1,sign},false);
  const V velocity=(g.player-start)*float(hz);
  const V expected=normalized(Game::leadAlongArc(g.player-snake.pos,velocity,.76f,.70f));
  check(snake.abilityCasts==1&&std::abs(velocity.x)<.001f&&sign*velocity.y>2.6f&&
        distance(snake.abilityDirection,expected)<.001f,
        "aim observes travel along the wall instead of the blocked component of the input");
 }
 for(int type:{int(SandCobraType),int(EmberDrakeType)})for(int sign:{-1,1}){
  auto arena=enemyAbilityArena(type,4.35f);arena.shrines={};
  auto& ready=arena.enemies.front();
  ready=arena.makeEnemy(4822,type,ready.pos);
  const auto& spec=enemyAbilityProfile(type);
  check(ready.abilityCd>=.75&&ready.abilityCd<=1.1,"first venom or fire warning leaves room to approach");
  for(int hz:{20,60,144,240}){
   auto g=arena;auto& caster=g.enemies.front();
   caster.abilityCd=.32;
   auto walk=[&](V direction,float left){
    while(left>.000001f){const float dt=std::min(left,1.f/hz);left-=dt;g.update(dt,direction,false);}
   };
   walk({0,float(sign)},.32f);
   const V line=normalized(g.player-caster.pos),aim=caster.abilityDirection;
   const float cross=(line.x*aim.y-line.y*aim.x)*sign;
   check(caster.abilityCasts==1&&cross>.28f&&cross<.65f,"venom and breath use observed sideways travel at range");
   walk({0,float(-sign)},spec.windup-.02f);
   check(distance(aim,caster.abilityDirection)<.00001f&&caster.abilityMask==0&&g.hp==arena.hp,
         "a sidestep cannot redirect the warning or shorten its duration");
   walk({0,float(-sign)},.04f);
   check(caster.abilityMask&&caster.abilityCd>spec.cooldown-spec.windup-.1f&&g.hp==arena.hp,
         "reversing clears the first impact, and subsequent casts take the full cooldown");
  }
  auto nearTarget=enemyAbilityArena(type,1.9f);nearTarget.shrines={};
  auto& actor=nearTarget.enemies.front();
  check(nearTarget.startEnemyAbility(actor,nearTarget.player,1.9f,false,nullptr,{0,float(sign)*WalkSpeed})&&
        distance(actor.abilityDirection,{1,0})<.00001f,"close melee casts aim at the actual hero");
 }
 // Replay the same steering inputs. Turning back after the warning
 // must still avoid an attack that punishes circling in one direction.
 for(int type:{int(SlateIbex),int(FrostLynx),int(EclipseMoth),int(ShardHedgehog)}){
  const bool spell=enemyAbility(type)!=EnemyAbility::None;
  auto arena=enemyAbilityArena(type,4.35f);arena.shrines={};
  arena.ridgeLight.steps=arena.ridgeLight.gate=true;arena.ridgeLight.arena=2;
  arena.equipment[4]=item(Kind::Boots);
  auto& ready=arena.enemies.front();
  ready=arena.makeEnemy(4822,type,ridge::Arena);
  if(spell){
   check(ready.abilityCd>0&&ready.abilityCd<=1,"a new summit spellcaster prepares its first warning early");
   ready.abilityCd=.32;
  }else ready.boarChargeCd=.3;
  for(int hz:{20,60,144,240})for(int sign:{-1,1})for(bool reverse:{false,true}){
   auto g=arena;auto& actor=g.enemies.front();
   V locked{};
   bool stable=true;
   for(int key=0;key<24;key++){
    const V delta=g.player-actor.pos;
    const V tangent=normalized(V{-delta.y*sign,delta.x*sign});
    const V step=reverse&&length(locked)>.5f?tangent*-1:tangent;
    for(float left=.08f;left>.000001f;){
     const float dt=std::min(left,1.f/hz);left-=dt;
     g.update(dt,step,false);
     if(spell?actor.abilityBusy():actor.boarRush>0){
      const V aim=spell?actor.abilityDirection:actor.boarDirection;
      if(length(locked)<.5f)locked=aim;
      else if(distance(locked,aim)>.00001f)stable=false;
     }
    }
   }
   check(length(locked)>.99f&&stable,"summit spell and rush keep their committed direction");
   check((g.hp<arena.hp)!=reverse,"continuing along the arc is dangerous but reversing avoids contact");
  }
 }
 for(float range:{3.55f,3.8f}){
  auto g=enemyAbilityArena(MarshLight,range);g.shrines={};
  auto& lamp=g.enemies.front();
  // East of the marsh arena the pond can also block the beam.
  g.player=lamp.pos+V{0,range};
  check(g.walkable(g.player)&&g.clearEnemySegment(lamp.pos,g.player,0),"beam test uses an open bank");
  lamp.windup=.02f;lamp.attack=1.5;
  g.update(.03f,{},false);
  check(lamp.strike>0&&(g.hp<g.maxHp())==(range<enemyInfo(MarshLight).attackReach),
        "the wisp beam ends at its listed reach, without the extra length of a melee swing");
 }
 for(int type:{int(FireImpType),int(AshWraithType)})for(int sign:{-1,1}){
  auto g=enemyAbilityArena(type,4.f);g.shrines={};
  auto& caster=g.enemies.front();caster.windup=.05f;caster.attack=1;
  g.update(.05f,{0,float(sign)},false);
  const V line=g.player-caster.pos;
  check(g.cinders.size()==1,"a moving target still receives a single projectile");
  const auto shot=g.cinders.front().velocity;
  check(std::abs(length(shot)-CinderSpeed)<.0001f&&(line.x*shot.y-line.y*shot.x)*sign>.05f,
        "the shot leads a lateral stride without gaining speed");
  g.update(.05f,{0,float(-sign)},false);
  check(g.cinders.size()==1&&distance(g.cinders.front().velocity,shot)<.00001f,
        "a change of course after launch cannot turn a cinder");
 }
}
void enemyAbilityTests(){
 abilityRimTests();
 abilityTriggerEdgeTests();
 afterCastFootingTests();
 copperWaveContactTests();
 shardContactTests();
 pollenApproachTests();
 pollenRouteTests();
 movingAbilityTargetTests();
 rangedPursuitTests();
 enemyReadinessTests();
 travellingWaveOrderTests();
 for(int type:{EmberDrakeType,EclipseMoth})for(int hz:{20,30,60,144}){
  auto g=enemyAbilityArena(type,type==EmberDrakeType?5.f:3.f);
  const auto& e=g.enemies.front();const V start=e.pos;
  g.update(1.f/hz,{},false);
  check(!e.abilityBusy()&&e.abilityCd==0&&distance(e.pos,start)>0,"approach a stationary target outside the cone or between pollen patches without wasting a cast");
  for(int i=1;i<2*hz;i++)g.update(1.f/hz,{},false);
  check(e.abilityCasts==1&&g.hp<100,"the first special connects after closing the distance");
 }
 auto pollen=enemyAbilityArena(EclipseMoth,2.4f);
 pollen.update(.02f,{},false);
 check(pollen.enemies.front().abilityBusy(),"the inner pollen patch is in range");
 pollen.player=pollen.enemies.front().pos+V{3,0};
 for(int i=0;i<60;i++)pollen.update(1.f/60,{},false);
 check(pollen.hp==100&&pollen.enemies.front().abilityMask==1,"the gap between patches is safe after the moth commits");
 for(int type:{CopperScarabType,SandCobraType,EmberDrakeType,ObsidianSentinelType,EclipseMoth,ShardHedgehog,BellKeeper}){
  auto g=enemyAbilityArena(type,2.4f);auto& e=g.enemies.front();e.keeperRootsCd=60;
  g.props.push_back({e.pos+V{1.2f,.42f},1,1});
  check(g.canSeePlayer(e)&&!g.clearEnemySegment(e.pos,g.player,.04f),"a grazing sight line is narrower than the attack");
  check(!g.prepareEnemyAbility(e,.01f,true,2.4f)&&e.abilityCasts==0&&e.abilityCd==0,"a narrow gap cannot consume an ability cooldown");
  for(int frame=0;frame<120;frame++)g.update(1.f/60,{},false);
  check(e.abilityCasts==1&&g.hp<100,"the enemy repositions around cover before the first cast");
 }
 check(enemyAbility(9)==EnemyAbility::CopperWave&&enemyAbility(10)==EnemyAbility::VenomFan&&enemyAbility(16)==EnemyAbility::ObsidianCleave&&enemyAbility(17)==EnemyAbility::EmberBreath,"two strongest ordinary enemy types in each realm have distinct abilities");
 check(enemyAbility(11)==EnemyAbility::None&&enemyAbility(18)==EnemyAbility::None&&enemyAbility(4)==EnemyAbility::None,"existing bosses and boar retain their separate mechanics");
 check(expandingWaveContact({4,0},{-5,0},1,2,.44f)<1,"expanding wave catches a fast inward crossing even when both frame endpoints miss the band");
 check(expandingWaveContact({0,5},{1,0},1,2,.44f)>1,"a hero outside the entire annulus path remains safe");
 for(int type:{9,10,16,17}){
  auto game=enemyAbilityArena(type);auto rng=game.rng,combat=game.combatRng;game.update(.05f,{},false);auto& enemy=game.enemies[0];
  check(enemy.abilityBusy()&&enemy.abilityCasts==1&&game.hp==100,"special move starts with a visible anticipation and no instant damage");
  const auto spec=enemyAbilityProfile(type);V start=enemy.pos;
  while(enemy.abilityAge>=0&&enemy.abilityAge<spec.windup-.08f)game.update(.02f,{},false);
  check(game.hp==100&&game.venomGlobs.empty()&&distance(enemy.pos,start)<.001f,"every windup locks ordinary movement and permits a reaction before its first hit");
  const auto clock=enemy.abilityAge;const auto cooldown=enemy.abilityCd;
  game.allocationRequired=true;game.update(.05f,{1,0},true);
  check(enemy.abilityAge==clock&&enemy.abilityCd==cooldown,"allocation pause freezes both ability phase and cooldown");game.allocationRequired=false;
  game.update(0,{},false);check(enemy.abilityAge==clock,"zero elapsed time cannot release an ability");
  for(int frame=0;frame<300&&enemy.abilityBusy();frame++)game.update(.01f,{},false);
  check(!enemy.abilityBusy()&&enemy.abilityCasts==1&&enemy.abilityCd>0,"a completed cast has a recovery window and a real cooldown");
  check(game.rng==rng&&game.combatRng==combat,"ability timing and damage do not consume either random stream");
  float damage=type==17?game.incomingDamage(enemy.damage()*spec.damageScale/3,spec.damageType)*3:game.incomingDamage(enemy.damage()*spec.damageScale,spec.damageType);
  check(std::abs((100-game.hp)-damage)<.01f,"stationary target receives the intended finite single-cast damage");
  for(int fps:{30,60,120}){
   auto timed=enemyAbilityArena(type);for(int frame=0;frame<fps*4;frame++){timed.update(1.f/fps,{},false);if(timed.enemies[0].abilityCasts==1&&!timed.enemies[0].abilityBusy())break;}
   check(std::abs(timed.hp-game.hp)<.01f&&timed.enemies[0].abilityCasts==1,"special hit count and damage agree at 30/60/120 Hz");
  }
  auto escaped=enemyAbilityArena(type);escaped.update(.05f,{},false);V direction=escaped.enemies[0].abilityDirection;
  for(int frame=0;frame<300&&escaped.enemies[0].abilityBusy();frame++)escaped.update(.01f,{0,1},false);
  check(escaped.hp==100,"ordinary movement out of the telegraphed area avoids all damage");
  auto covered=enemyAbilityArena(type);covered.update(.05f,{},false);covered.props.push_back({covered.enemies[0].pos+V{1.5f,0},1,1});
  for(int frame=0;frame<300&&covered.enemies[0].abilityBusy();frame++)covered.update(.01f,{},false);
  check(covered.hp==100,"real scenery added after windup blocks venom, cleave, wave and breath");
  auto turning=enemyAbilityArena(type);turning.update(.05f,{},false);turning.player=turning.enemies[0].pos+V{0,5};turning.update(.1f,{},false);
  check(distance(direction,turning.enemies[0].abilityDirection)<.00001f,"committed ability direction does not home onto a sidestepping hero");
  auto killed=enemyAbilityArena(type);killed.update(.05f,{},false);killed.hit(killed.enemies[0],10000);killed.allocationRequired=false;float health=killed.hp;
  for(int frame=0;frame<180;frame++)killed.update(1.f/60,{},false);
  check(killed.hp==health&&killed.enemies[0].abilityAge<0&&killed.venomGlobs.empty(),"killing a caster interrupts its special attack and owned projectiles");
  auto travel=enemyAbilityArena(type);travel.update(.05f,{},false);travel.enterMageTower();
  check(!travel.enemies[0].abilityBusy()&&travel.venomGlobs.empty(),"teleport cancels active enemy abilities before preserving the old field");
  auto hidden=enemyAbilityArena(type);hidden.props.push_back({hidden.enemies[0].pos+V{1.5f,0},1,1});hidden.update(.05f,{},false);
  check(!hidden.enemies[0].abilityBusy()&&hidden.enemies[0].abilityCasts==0,"a hidden hero cannot trigger the special through a sight-blocking obstacle");
 }
 for(int type:{9,10,16,17}){
  auto close=enemyAbilityArena(type,1.1f);close.enemies[0].abilityCd=3;
  for(int frame=0;frame<360&&close.enemies[0].abilityCasts==0;frame++){close.hp=100;close.update(1.f/60,{},false);}
  check(close.enemies[0].abilityCasts==1,"normal initial cooldown still allows a special after the enemy enters melee range");
 }
 auto fan=enemyAbilityArena(10,1.1f);fan.update(.01f,{},false);
 while(fan.enemies[0].abilityBusy())fan.update(.01f,{},false);
 check(std::abs(100-fan.hp-fan.incomingDamage(fan.enemies[0].damage()*enemyAbilityProfile(10).damageScale,DamageType::Magic))<.01f,"overlapping venom bolts cannot triple-hit at melee range");
 auto dodge=enemyAbilityArena(16);dodge.enemyAbilityDamage(40,DamageType::Physical,dodge.player,true,.1f,0);
 check(dodge.hp==100,"new special attacks respect the protected portion of a real dodge");dodge.enemyAbilityDamage(40,DamageType::Physical,dodge.player,true,.35f,0);
 check(dodge.hp<100,"late dodge recovery does not grant permanent special-attack immunity");
 for(int type:{9,10,16,17}){Game wrong;wrong.props.clear();wrong.enemies.clear();wrong.player={18,15};wrong.enemies.push_back({8000,type,{15,15},{15,15},100,100});wrong.enemies[0].abilityCd=0;wrong.update(.05f,{},false);check(wrong.enemies[0].abilityCasts==0,"specials activate only in their own realm");}
}
