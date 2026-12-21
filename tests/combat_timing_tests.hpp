#pragma once

// The same 50 ms of combat at multiple update rates. Use contacts on both
// sides of a single expiry, including two sources in one update.
void combatTimingTests(){
 Game base;
 base.enemies.clear();base.props.clear();base.forage.clear();base.ground.clear();base.shrines={};
 base.player={30,30};base.facing={1,0};base.equipment[2]=item(Kind::Shield);
 constexpr float early=.013f,expires=.032f,late=.042f;
 auto add=[](Game& g,int type,float x,float impact)->Enemy&{
  const V at=g.player+V{x,0};
  g.enemies.push_back({510+int(g.enemies.size()),type,at,at,300,300});
  auto& e=g.enemies.back();e.windup=impact;e.attack=1;e.abilityCd=2;return e;
 };
 auto near=[](float a,float b){return std::abs(a-b)<.001f;};
 // A sprint changes pace, and a chest can stop the last part of the
 // stride. An unrelated arrow elsewhere must not alter any of these hits.
 for(bool arrow:{false,true})for(bool wall:{false,true})for(bool inside:{false,true}){
  constexpr float due=.0235f;
  auto s=base;
  s.animation.runBlend=.5f;
  const V move{1,0};
  const float distanceAtHit=s.walkDistance(due,due,true,true);
  if(wall){
   s.chests[0].pos=s.player+move*(distanceAtHit+.009f+HeroBodyRadius+ChestRadius);
   s.chests[0].location=s.location;
  }
  if(arrow)s.arrows.push_back({s.player+V{0,3},{0,12},7,9});
  const float dx=s.travelEnd(s.player,move*distanceAtHit).x-s.player.x+(inside?.0009f:-.0009f);
  {
   auto g=s;
   add(g,1,dx-(enemyInfo(1).attackReach+.35f),due);
   g.update(.05f,move,false,true);
   check((g.hp<s.hp)==inside,"a running hero is struck at the wolf's impact time");
   if(inside){
    check(g.hitReactionProgress()==0,"extra combat steps preserve the first hit pose");
    g.update(.01f,{},false);
    check(g.hitReactionProgress()>0,"the hero reacts on the following frame");
   }
  }
  for(Kind weapon:{Kind::Axe,Kind::Dagger}){
   auto g=s;
   g.equipment[0]=item(weapon);
   g.attack({-1,0});
   const bool dagger=weapon==Kind::Dagger;
   g.swing=g.meleeDuration-(dagger?DaggerImpactFrame:AxeImpactFrame)/60.f+due;
   auto& wolf=add(g,1,dx-MeleeRange-(dagger?enemyInfo(1).radius+SpearTipRadius:0.f),0);
   wolf.strike=.16f;
   g.update(.05f,move,false,true);
   check((wolf.hp<wolf.maxHp)==inside,"the blade tests the actual sprint position before braking against a chest");
  }
 }
 for(int hz:{20,24,30,40,50,60,90,120,144}){
  auto g=base;
  g.location=WorldLocation::Volcano;g.player={18,64};
  auto& drake=add(g,EmberDrakeType,-3.8847f,0);
  drake.abilityDirection={1,0};drake.abilityCasts=1;
  drake.abilityAge=drake.abilityProfile().windup-.281f;
  for(int step=0;step*1.f/hz<.281f;step++)g.update(1.f/hz,{1,1},false,true);
  check(g.hp<base.hp&&drake.abilityMask==1,"the first breath pulse catches the sprint just inside the cone at every update rate");
 }
 // The arrow runs out partway through the slowest frame. Compare with
 // the wolf's position at expiry, including a miss just beyond the tip.
 {
  auto track=base;
  auto& wolf=add(track,1,3.8f,0);wolf.behavior=EnemyBehavior::Chase;
  auto reference=track;
  constexpr float flight=.036f,speed=14;
  reference.update(flight,{},false);
  const float limit=reference.enemies.front().pos.x-wolf.radius()-.09f;
  for(bool inside:{false,true})for(int hz:{20,24,30,60,90,120,240})for(bool rain:{false,true}){
   auto g=track;
   if(rain)g.castAdvanced(Spell::FireRain,{-4,0});
   const float x=limit+(inside?.012f:-.012f)-flight*speed;
   g.arrows.push_back({{x,g.player.y},{speed,0},flight*speed,50});
   for(int f=0;f<hz&&!g.arrows.empty();f++)g.update(1.f/hz,{},false);
   check(g.arrows.empty()&&(g.enemies.front().hp<wolf.hp)==inside,
         "the last part of the arrow's path ends at the moving wolf's actual position at expiry");
  }
 }
 // A blast reaches a walking enemy at the instant of impact. The other
 // end of the same patch can contain an enemy about to strike the hero.
 {
  auto track=base;
  auto& wolf=add(track,1,5.3f,0);wolf.behavior=EnemyBehavior::Chase;
  auto reference=track;
  constexpr float due=.037f;
  reference.update(due,{},false);
  const V at=reference.enemies.front().pos;
  for(Spell spell:{Spell::Fireball,Spell::IceShard,Spell::LightningOrb,Spell::FireRain}){
   const auto& spec=spellDefinition(spell);
   for(float margin:{-.012f,-.00015f,0.f,.00015f,.012f})for(int hz:{20,24,30,60,90,120,240})for(int mode=0;mode<(spell==Spell::FireRain?3:1);mode++){
    auto g=track;
    const V centre=at-V{spec.radius+wolf.radius()+margin,0};
    if(spell==Spell::FireRain){
     g.rain={centre,45,false};
     g.advancedCooldowns[0]=spec.cooldown-rainHitTime(0)+due;
     if(mode)add(g,1,1.15f,mode==1?.021f:.046f).hp=1;
    }else{
     const float range=spec.speed*due;
     g.fireballs.push_back({centre-V{range,0},{spec.speed,0},range,45,false,spell});
    }
    const float hp=g.hp;
    for(int f=0;f<hz&&f<.052f*hz;f++)g.update(1.f/hz,{},false);
    check((g.enemies.front().hp<wolf.hp)==(margin<=0),"a blast includes the moving body's rim at impact without reaching past it");
    if(mode)check((g.hp<hp)==(mode==1)&&!g.enemies.back().alive,
                  "a second enemy can strike before the pulse but cannot hit after dying in it");
   }
  }
 }
 // A second opponent may start, finish or land a blow at the exact
 // instant the hero's shot expires. It must not freeze the moving target.
 enum class Nearby { Recovery, Windup, Rush, Aiming, Throwing, Release, Melee, Rock, Charge, Dive };
 for(Nearby mode:{Nearby::Recovery,Nearby::Windup,Nearby::Rush,Nearby::Aiming,Nearby::Throwing,Nearby::Release,
                  Nearby::Melee,Nearby::Rock,Nearby::Charge,Nearby::Dive}){
  auto track=base;
  constexpr float due=.011f;
  const bool melee=mode==Nearby::Melee,charging=mode==Nearby::Charge,diving=mode==Nearby::Dive;
  if(diving){
   track.location=track.fieldLocation=WorldLocation::Ridge;
   track.player=ridge::Arena;track.ridgeLight.arena=2;
  }
  auto& walker=add(track,diving?FrostLynx:1,melee||charging?2.52f:5.25f,0);
  walker.behavior=EnemyBehavior::Chase;walker.boarChargeCd=20;
  const bool boar=charging||mode==Nearby::Rush||mode==Nearby::Recovery||mode==Nearby::Windup;
  const int type=melee?7:diving?CopperOwl:boar?BoarType:StoneGuardianType;
  auto& side=add(track,type,melee?-1.24f:4.89f,melee?due:0);
  if(!melee)side.pos.y+=1.76f;
  side.attack=.45f;side.boulderCd=20;side.boarChargeCd=20;
  switch(mode){
  case Nearby::Recovery:side.boarRecovery=.35f;break;
  case Nearby::Windup:side.boarWindup=.24f;break;
  case Nearby::Rush:side.boarRush=.4f;side.boarDirection=normalized(track.player-side.pos);break;
  case Nearby::Aiming:side.boulderWindup=.25f;break;
  case Nearby::Throwing:side.boulderWindup=.023f;break;
  case Nearby::Release:side.boulderWindup=due;break;
  case Nearby::Melee:break;
  case Nearby::Rock:{
   const V line=side.pos-track.player;
   const float duration=std::max(BoulderMinFlight,length(line)/BoulderSpeed);
   track.boulders.push_back({side.pos,track.player,track.player+line*(due/duration),duration-due,duration,20,110,BoulderDamage,side.id});
   break;
  }
  case Nearby::Charge:
   side.pos=track.player-V{0,side.radius()+HeroBodyRadius+BoarChargeSpeed*due};
   side.boarRush=.36f;side.boarDirection={0,1};break;
  case Nearby::Dive:side.owlFlight=ridge::Flight::Dive;side.owlFrom=side.pos;side.owlTarget=track.player;break;
  }
  side.home=side.pos;
  auto reference=track;reference.update(due,{},false);
  const auto& wolf=reference.enemies.front();
  check(distance(side.pos,wolf.pos)>side.radius()+wolf.radius(),"neighbour starts clear of the shot and the moving target");
  for(int hz:{20,30,60,120,240})for(bool inside:{false,true})for(int kind=0;kind<3;kind++){
   auto g=track;
   const auto& spec=spellDefinition(kind==1?Spell::Fireball:Spell::FireRain);
   const V end=wolf.pos-V{wolf.radius()+(kind?spec.radius:.09f)+(inside?-.009f:.009f),0};
   if(kind==2){
    g.rain={end,45,false};
    g.advancedCooldowns[0]=spec.cooldown-rainHitTime(0)+due;
   }else if(kind==1){
    const float range=spec.speed*due;
    g.fireballs.push_back({end-V{range,0},{spec.speed,0},range,45});
   }else g.arrows.push_back({end-V{14*due,0},{14,0},14*due,45});
   for(int f=0;f<1+int(due*hz);f++)g.update(1.f/hz,{},false);
   check((g.enemies.front().hp<wolf.hp)==inside,"other attack phases preserve the moving target at the edge of a shot or rain");
   if(mode==Nearby::Release)check(g.boulders.size()==1,"a surviving guardian still releases its boulder once");
   if(melee||charging||mode==Nearby::Rock)check(g.hp<track.hp,"a surviving attacker still lands its simultaneous strike");
  }
 }
 // A lethal wave cancels a simultaneous release, but cannot undo a
 // strike from earlier in the frame. Check for phantom launch sounds too.
 for(int type:{1,StoneGuardianType,FireImpType})for(int hz:{20,60,165})for(float after:{-.004f,0.f,.004f}){
  auto g=base;g.level=60;g.sounds.clear();
  if(type==FireImpType){g.location=WorldLocation::Volcano;g.player={19,15};}
  constexpr float release=.032f;
  auto& caster=add(g,type,type==1?-1.18f:type==FireImpType?-2.f:-4.f,release);
  if(type==StoneGuardianType){caster.windup=0;caster.boulderWindup=release;}
  g.rain={caster.pos,2000,false};
  g.advancedCooldowns[0]=spellDefinition(Spell::FireRain).cooldown-rainHitTime(0)+release+after;
  const float hp=g.hp;
  for(int n=0;n<1+int(.05f*hz);n++)g.update(1.f/hz,{},false);
  const Cue event=type==StoneGuardianType?Cue::GuardianThrow:enemyAttackCue(type);
  const auto fired=std::count_if(g.sounds.begin(),g.sounds.end(),[&](const auto& s){return s.cue==event;});
  check(!caster.alive&&fired==(after>0?1:0)&&g.boulders.empty()&&g.cinders.empty()&&
        ((g.hp<hp)==(type==1&&after>0)),"death only interrupts a release that has not happened yet");
 }
 // A wolf crossing the tip or arc during a windup must see the same hit
 // as a stationary wolf placed at the contact point. Include real skill
 // releases and the angle and length of the equipped spear.
 for(Kind weapon:{Kind::Sword,Kind::Axe,Kind::Dagger,Kind::Spear})for(int mode=0;mode<3;mode++){
  const bool charged=mode==1,skill=mode==2;
  if(weapon==Kind::Sword&&!charged)continue; // The two cuts without a windup are immediate.
  auto ready=base;
  ready.equipment[0]=item(weapon);ready.skillRanks.fill(1);
  ready.animation.facingInitialized=true;
  ready.animation.facingAngle=ready.animation.targetAngle=std::atan2(.5f,1.f);
  const V aim{1,0};
  if(charged){
   check(ready.beginMeleeHold(aim),"prime charged strike on approach");
   ready.heldAttackTime=PowerHoldTime;
   check(ready.releaseMeleeHold(aim),"release charged strike on approach");
  }else check(skill?ready.useMeleeSkill(ready.skillForSlot(0),aim):ready.attack(aim),"start timed strike on approach");
  const auto style=ready.activePowerMelee();
  const float due=ready.strikeTimes(style).first/powerAttackRate(style);
  auto play=[](Game& g,float left,int hz){
   while(left>.000001f){const float dt=std::min(left,1.f/hz);g.update(dt,{},false);left-=dt;}
  };
  for(int hz:{20,30,60,120,240}){
   auto sample=ready;play(sample,due,hz);
   const V ray=weapon==Kind::Spear?sample.spearContact(charged).ray:aim;
   const float radius=enemyInfo(1).radius;
   float limit=MeleeRange;
   if(weapon==Kind::Spear)limit=length(ray)+radius;
   if(weapon==Kind::Sword)limit=powerAttack(style).reach+radius*.25f;
   if(weapon==Kind::Axe)limit=charged?2.6f+radius*.35f:skill?SkillAxeReach:MeleeRange;
   if(weapon==Kind::Dagger)limit=(charged?powerAttack(style).reach:skill?SkillDaggerReach:MeleeRange)+radius+SpearTipRadius;
   for(bool inside:{true,false}){
    auto g=ready;
    auto& approaching=add(g,1,3,0);
    approaching.behavior=EnemyBehavior::Chase;
    const V direction=normalized(ray);
    approaching.pos=approaching.home=g.player+direction*(limit+enemySpeed(1)*due+(inside?-.022f:.022f));
    auto free=g;free.swing=0;play(free,due,hz);
    const V contact=free.enemies.front().pos;
    auto held=g;held.enemies.front().pos=contact;held.enemies.front().windup=.9f;
    play(held,due+.003f,hz);play(g,due+.003f,hz);
    check((approaching.hp<300)==(held.enemies.front().hp<300),"a moving target is tested at the same blade position as a stationary one");
   }
  }
 }
 // Hold the shield input during recovery and measure the first 50 ms
 // after the weapon is free. Replaying a different number of frames must
 // not grant a faster final stride or raise the shield during the swing.
 for(bool spear:{false,true})for(bool shield:{false,true})for(bool sprint:{false,true}){
  auto start=base;start.player={20,20};
  if(spear)start.equipment[0]=item(Kind::Spear);
  check(start.attack({1,0})&&(!shield||start.holdShield({1,0})),"start a real swing with optional guard input");
  auto recover=[&](int hz){
   auto g=start;
   for(float remaining=start.swing+.05f;remaining>.0000001f;){
    const float dt=std::min(remaining,1.f/hz);
    g.update(dt,{1,0},false,sprint);remaining-=dt;
   }
   return g;
  };
  const auto reference=recover(200);
  for(int hz:{20,24,30,45,60,90,120,165}){
   auto g=recover(hz);
   check(distance(g.player,reference.player)<.002f,"recovery pace is independent of the last frame duration");
   if(spear&&!sprint)check(near(distance(start.player,g.player),WalkSpeed*(SpearDuration*.62f+.05f)),
                           "spear slowdown covers the full thrust and only the thrust");
   check(g.guarding()==shield&&near(g.animation.shieldRaise,shield?.05f/.17f:0.f),
         "only time after the last swing frame raises the shield");
  }
 }
 // Keep the cadence, including the frame pattern, between commands.
 struct CombatTimeline{
  Game& g;
  int hz,frames=0;
  double time=0;
  void advance(double stop,V move={},bool run=false){
   constexpr int rates[]={20,132,27,51,60,78,33};
   while(stop-time>1e-7){
    const int rate=hz?hz:rates[frames%7];
    const float dt=float(std::min(1./rate,stop-time));
    g.update(dt,move,false,run);time+=dt;++frames;
   }
  }
 };
 // A sidestep reveals the target before the projectile clears the last
 // edge of a trunk. The shield goes up 12 ms before or after impact.
 auto besideCover=[](unsigned seed,int type,V from,V to,V strafe,bool run,float contact,float cd=0,bool hidden=false,bool boots=false){
  Game field(seed);
  if(enemyInfo(type).realm!=WorldLocation::Forest)
   check(field.activateField(enemyInfo(type).realm),"set up the flank attack");
  if(field.inRidge())field.ridgeLight={true,true,true};
  field.player=to;field.equipment[2]=item(Kind::Shield);
  Enemy caster=field.makeEnemy(1220,type,from);
  caster.patrolWait=3;caster.attack=cd;
  const bool special=field.enemyAbilityAvailable(caster);
  if(special){caster.abilityCd=cd;caster.attack=0;}
  if(boots)field.equipment[4]=item(Kind::Boots);
  field.enemies={caster};
  check(field.canSeePlayer(caster)!=hidden&&!(special?field.canAimEnemyAbility(caster,from,to):
        field.clearStrikeLane(caster,from,to)),"initial visibility and attack clearance beside cover");
  const double step=hidden?.091:type==SandCobraType?.096:field.usesCinders(caster)?.138:.064;
  for(int hz:{20,21,30,59,60,144,240,480,0})for(bool earlyBlock:{false,true}){
   auto g=field;
   CombatTimeline clock{g,hz};
   clock.advance(step,strafe,run);
   if(contact<2)check(special?g.enemies[0].abilityBusy():g.enemies[0].windup>0,
                     "attack at the first open angle");
   clock.advance(contact+(earlyBlock?-.012:.012));
   check((g.hp==field.hp)==earlyBlock,"impact stays on the correct side of the block command");
   check(g.holdShield(g.enemies[0].pos-g.player),"raise a shield against the attack");
   clock.advance(contact+.15);
   const bool blocks=earlyBlock&&!enemyBoss(type);
   check((g.hp<field.hp)!=blocks&&(g.equipment[2].shieldWear>0)==blocks,
         "the same last sidestep permits the same attack and block");
  }
 };
 besideCover(183981,FireImpType,{21.77614594f,120.1132507f},{25.32956696f,121.213974f},
             {.2958940268f,-.9552207589f},false,1.14842f);
 besideCover(183981,AshWraithType,{21.79776764f,120.0840378f},{25.32252502f,121.2733612f},
             {.3197105229f,-.9475152493f},false,.913f);
 besideCover(26122,SandCobraType,{121.5532684f,134.3469086f},{126.5968323f,132.7845917f},
             {-.2958942056f,-.9552206993f},false,1.5085f);
 besideCover(257294,SandCobraType,{116.5803452f,88.02259827f},{118.0770493f,92.55170441f},
             {-.9494975209f,.3137745857f},true,1.42517f);
 // Two longer detours briefly go out of sight before the shot.
 besideCover(257294,SandCobraType,{84.39638519f,9.922812462f},{89.26074219f,9.061609268f},
             {-.1743325889f,-.9846868515f},true,3.91683f);
 besideCover(353742,FireImpType,{140.6121063f,72.19488525f},{140.0685425f,76.30711365f},
             {.9913766384f,.1310432702f},false,2.33175f,.024f);
 // Area attacks have their own width. The bell bypasses the shield
 // but should still cross the hero at the same instant.
 besideCover(12593,CopperScarabType,{57.67622757f,93.54730225f},{58.46052933f,96.39113617f},
             {.9640104175f,-.2658644319f},false,1.339f);
 besideCover(12593,ObsidianSentinelType,{36.54203415f,51.16868973f},{36.99664688f,55.99733734f},
             {.9955972433f,-.09373445809f},false,1.07233f);
 besideCover(12593,EmberDrakeType,{36.59851456f,51.33145905f},{36.90460968f,55.7709198f},
             {.9976314902f,-.06878526509f},false,.96817f);
 besideCover(12593,BellKeeper,{86.85306549f,21.91321373f},{84.871521f,19.59459496f},
             {-.7602028847f,.6496857405f},false,1.79317f);
 besideCover(12593,EclipseMoth,{36.6202507f,113.2173996f},{32.51941681f,115.8069305f},
             {.5339232683f,.8455329537f},false,.84108f);
 besideCover(12593,ShardHedgehog,{33.92938232f,108.4188004f},{32.55588913f,112.756546f},
             {.9533503056f,.3018662333f},false,1.239f);
 // The scarab finishes recharging as it turns a tight corner. Skipping
 // the end of the leg used to send it all the way around the obstacle.
 besideCover(16653,CopperScarabType,{103.3653641f,19.48792076f},{101.3836136f,17.39128494f},
             {.726737082f,-.6869156957f},true,2.70775f,.119f);
 besideCover(1739561,CopperScarabType,{72.05028534f,83.09018707f},{71.64126587f,85.68312836f},
             {-.9877860546f,-.1558163911f},false,2.68692f,.213f,false,true);
 // Both actors round the same rock. The hero's new position is visible
 // from the drake's old feet only. That ray must not advance its cooldown.
 {
  Game bank(1933147);check(bank.activateField(WorldLocation::Volcano),"enter the caldera bend");
  bank.player={4.52204895f,16.4148941f};
  auto drake=bank.makeEnemy(1220,EmberDrakeType,{2.509237051f,20.38365936f});
  drake.abilityCd=drake.attack=.26f;drake.patrolWait=3;
  bank.enemies={drake};
  for(int hz:{20,21,30,59,60,90,144,240,480,0}){
   auto g=bank;
   CombatTimeline clock{g,hz};
   clock.advance(.16,{-.8918571472f,-.4523171782f});
   const auto& enemy=g.enemies.front();
   check(!g.canSeePlayer(enemy)&&std::abs(enemy.abilityCd-.1909)<.001,
         "an occluded drake remembers only its actual sight time");
   clock.advance(1.);
   check(enemy.abilityBusy()&&std::abs(enemy.abilityAge-.1369f)<.002f,
         "the drake takes the same time to aim after the bend");
  }
 }
 // During this turn an apparent melee shortcut is blocked for less
 // than one simulation step. The last leg already leads into reach.
 {
  Game bank(737391);check(bank.activateField(WorldLocation::Desert),"enter the palm bend");
  bank.player={126.0684738f,134.9755249f};
  auto foe=bank.makeEnemy(1220,CopperScarabType,{128.6477814f,134.211792f});
  foe.abilityCd=.928;foe.patrolWait=3;bank.enemies={foe};
  for(int hz:{20,30,45,59,60,144,240,480,0}){
   auto g=bank;
   CombatTimeline clock{g,hz};
   clock.advance(.064,{.2839151621f,.9588494301f},true);
   clock.advance(1.);
   auto& actor=g.enemies.front();
   check(actor.abilityBusy()&&std::abs(actor.abilityAge-.072f)<.002f&&actor.attack<=0,
         "a brief tangent cannot swap the wave for an early melee attack");
  }
 }
 // A normal melee attacker can also be in range before the blow fits.
 besideCover(12593,SporekinType,{9.87152195f,62.1204567f},{11.20840359f,61.59346771f},
             {-.3667275608f,-.9303283691f},false,.43483f);
 besideCover(12593,GlassReaperType,{58.04806519f,93.80950165f},{57.8906517f,95.74009705f},
             {.9966924191f,.0812663734f},false,.69733f);
 besideCover(12593,PeatToad,{21.68616104f,132.1466217f},{23.15039062f,131.8873901f},
             {-.1743325889f,-.9846868515f},false,.43275f);
 // Leaving complete cover starts the sight clock before the attack
 // lane opens. In the marsh, another bend hides the hero until the
 // second leg of a patrol gives the attacker an angle across the bank.
 besideCover(51896,SporekinType,{113.634552f,100.925209f},{112.6952972f,99.88031006f},
             {-.7437030077f,.668510139f},false,.43475f,0,true);
 besideCover(73925,MarshLight,{33.77374268f,108.3607635f},{33.2198143f,111.872345f},
             {.9877860546f,.1558163911f},false,6.13058f,0,true);
 // Keep the remaining part of a stride on both sides of a patrol pause.
 {
  Game forest(15837);
  forest.enemies.resize(1);
  auto route=[&](int hz){
   auto g=forest;CombatTimeline sim{g,hz};
   std::vector<V> steps;
   for(int second=1;second<=24;++second){
    sim.advance(second);
    steps.push_back(g.enemies[0].pos);
   }
   check(g.enemies[0].patrolSequence>5,"the patrol passed several waypoints");
   return steps;
  };
  auto ref=route(480);
  for(int hz:{20,30,60,144,0}){
   auto actual=route(hz);
   for(size_t i=0;i<ref.size();++i)
    check(distance(ref[i],actual[i])<.01f,"a patrol does not lose time at each pause");
  }
 }
 // A frame ending almost exactly at the sight radius cannot discard
 // the whole visible portion of a hasted retreat.
 {
  Game chase=enemyAbilityArena(BellKeeper);
  chase.shrines={};
  auto& keeper=chase.enemies[0];
  keeper.abilityCd=keeper.keeperRootsCd=1.5f;
  const float angle=7*.513932f;
  const V away{std::cos(angle),std::sin(angle)};
  chase.player=keeper.pos+away*(EnemySightRange-(.1627f+std::fmod(.1773f*7+.00129f*BellKeeper,.261f)));
  chase.rememberPursuitTarget(keeper,chase.player);
  float last=0;
  for(int rate:{240,20,59,144}){
   auto g=chase;
   for(double left=.61;left>1e-8;){
    const double dt=std::min(left,1./rate);
    g.update(float(dt),away,false,true);left-=dt;
   }
   const float seen=1.5f-g.enemies[0].keeperRootsCd;
   if(rate==240)last=seen;
   check(!g.canSeePlayer(g.enemies[0])&&seen>.15f&&seen<.154f&&std::abs(last-seen)<.001f,
         "the keeper counts the last visible part of a sprint at every update rate");
  }
 }
 // Escape the Dune just as its independent prison clock expires.
 // Compare both sets of feet, including recovery from a previous strike.
 {
  Game desert(5337289);
  desert.activateField(WorldLocation::Desert);
  desert.enemies={desert.makeEnemy(DesertBossId,DesertBossType,DesertBossHome)};
  desert.player=DesertBossHome+V{6.32311f,0};
  check(desert.walkable(desert.player)&&desert.canSeePlayer(desert.enemies[0]),"prison escape starts inside the Dune's sight");
  for(int state:{0,1,2}){
   auto initial=desert;
   auto& dune=initial.enemies[0];
   initial.rememberPursuitTarget(dune,initial.player);
   dune.attack=state?.42f:0;
   dune.strike=state==2?.20f:0;
   dune.sandPrisonCd=1;
   auto control=initial;
   CombatTimeline{control,240}.advance(.19,{1,0});
   const double seen=1-control.enemies[0].sandPrisonCd;
   check(seen>.04&&seen<.09&&!control.canSeePlayer(control.enemies[0]),"the Dune briefly sees the retreat before losing sight");
   for(int hz:{20,29,60,144,240,0}){
    auto g=initial;
    CombatTimeline{g,hz}.advance(.19,{1,0});
    check(std::abs(1-g.enemies[0].sandPrisonCd-seen)<.001,"a retreat cannot freeze the prison clock in sight");
    for(double margin:{-.012,.012}){
     auto test=initial;
     test.enemies[0].sandPrisonCd=seen+margin;
     CombatTimeline{test,hz}.advance(.19,{1,0});
     check(test.sandTrapped()==(margin<0)&&test.enemies[0].sandPrisonCasts==(margin<0),
           "prison only holds a hero who was still in sight at expiry");
    }
   }
  }
 }
 // Walk behind the amphorae and back into view. The Dune's feet
 // move round the same cover while its independent timer advances.
 for(bool emerging:{false,true})for(bool recovering:{false,true}){
  Game initial(5337289);
  initial.activateField(WorldLocation::Desert);
  const V from{52.766106f,53.411465f},axis{.9961716f,.08741937f};
  initial.enemies={initial.makeEnemy(DesertBossId,DesertBossType,from)};
  auto& dune=initial.enemies[0];
  dune.patrolWait=1.3f;dune.patrolGoalActive=false;dune.behavior=EnemyBehavior::Idle;
  dune.attack=recovering?.6f:0;dune.strike=recovering?.22f:0;dune.sandPrisonCd=1;
  initial.player=emerging?V{53.345814f,49.67785f}:V{54.292706f,49.76094f};
  check(initial.walkable(initial.player)&&initial.enemyPositionClear(from,dune.radius())&&
        initial.canSeePlayer(dune)!=emerging,"amphora cover begins on the expected side");
  if(!emerging)initial.rememberPursuitTarget(dune,initial.player);
  const V direction=emerging?axis:axis*-1.f;
  const double end=recovering?.197:.289;
  auto control=initial;
  CombatTimeline{control,600}.advance(end,direction);
  const double seen=1-control.enemies[0].sandPrisonCd;
  check(seen>.04&&seen<end-.04&&control.canSeePlayer(control.enemies[0])==emerging,
        "an unobstructed walk past cover changes sight once");
  for(int hz:{20,24,29,60,144,240,0}){
   auto g=initial;
   CombatTimeline{g,hz}.advance(end,direction);
   check(std::abs(1-g.enemies[0].sandPrisonCd-seen)<.002,"count only the visible side of the cover crossing");
   for(double margin:{-.012,.012}){
    auto test=initial;
    test.enemies[0].sandPrisonCd=seen+margin;
    CombatTimeline{test,hz}.advance(end,direction);
    check(test.sandTrapped()==(margin<0)&&test.enemies[0].sandPrisonCasts==(margin<0),
          "cover cannot give the Dune a free hold or prevent a timely cast");
   }
  }
 }
 // A turn round the far side of a prop can coincide with losing sight.
 // On the marsh a sprint also exposes the hero briefly between two props.
 for(int type:{CopperScarabType,FrostLynx,BellKeeper}){
  Game initial(5337289);
  initial.activateField(enemyInfo(type).realm);
  const bool keeper=type==BellKeeper,lynx=type==FrostLynx;
  const V at=keeper?V{68.52813f,75.610344f}:lynx?V{75.51714f,64.390144f}:V{56.98943f,65.21998f};
  const V dir=keeper?V{-.72538048f,.68834817f}:lynx?V{.041372463f,.9991438f}:V{-.9999887f,-.00476158f};
  initial.player=keeper?V{67.517624f,71.372f}:lynx?V{71.68356f,62.932713f}:V{58.751503f,61.45832f};
  initial.enemies={initial.makeEnemy(1220,type,at)};
  Enemy& e=initial.enemies.front();
  if(keeper){e.abilityCd=MarshRoots.cooldown;e.keeperRootsCd=1.5f;}
  else if(lynx)e.boarChargeCd=1.5f;
  else e.abilityCd=1.5f;
  e.patrolWait=1.3f;
  initial.rememberPursuitTarget(e,initial.player);
  check(initial.walkable(initial.player)&&initial.enemyPositionClear(at,e.radius())&&initial.canSeePlayer(e),
        "the pursuit starts on the open side of the gap");
  auto measure=[&](int hz){
   Game g=initial;
   CombatTimeline{g,hz}.advance(.289,dir,keeper);
   const Enemy& after=g.enemies.front();
   check(!g.canSeePlayer(after),"the hero reaches the far side of cover");
   return 1.5f-(keeper?after.keeperRootsCd:lynx?after.boarChargeCd:after.abilityCd);
  };
  const float elapsed=measure(600);
  check(elapsed>.09f&&elapsed<.22f,"cooldown only advances while exposed");
  for(int hz:{20,24,25,30,45,60,144,0})
   check(std::abs(measure(hz)-elapsed)<.003f,"replanning and gaps in cover preserve the visible part of a stride");
 }
 // Start a real windup, then hold the same movement keys for the
 // last part of it. The body must stop at the edge, including a
 // strike close to the tangent of an obstacle in the Caldera.
 struct AtRim{int type;V from,hero,dir;float retreat;bool hit;};
 const AtRim contacts[]={
  {CinderhornType,{80.034859f,66.947533f},{81.572495f,66.79686f},{1,-1},.12f,true},
  {CinderhornType,{83.614258f,34.58543f},{84.649345f,35.732437f},{1,0},.12f,false},
  {MarshLeech,{136.6774f,11.5669575f},{137.05481f,12.573529f},{1,-1},.048f,true},
  {SlagCrawlerType,{2.6925454f,35.13215f},{3.8960726f,35.450813f},{1,-1},.12f,false},
  // In the open, switching to a sprint a millisecond earlier
  // just clears the bite. Follow the hero throughout the lunge.
  {MarshLeech,{12,63},{11.6653f,64.2451f},{1,1},.2391f,true},
  {MarshLeech,{12,63},{11.6653f,64.2451f},{1,1},.2401f,false},
  {DuneJackalType,{54,57},{53.1587f,55.6635f},{-1,0},.3204f,true},
  {DuneJackalType,{54,57},{53.1587f,55.6635f},{-1,0},.3214f,false}
 };
 for(const auto& row:contacts){
  Game initial(147931);
  initial.activateField(enemyInfo(row.type).realm);
  initial.player=row.hero;
  initial.enemies={initial.makeEnemy(1220,row.type,row.from)};
  Enemy& e=initial.enemies.front();
  e.attack=e.strike=0;
  e.abilityCd=e.boarChargeCd=50;
  check(initial.walkable(row.hero)&&initial.enemyPositionClear(row.from,e.radius())&&
        initial.clearStrikeLane(e,e.pos,row.hero),"start the swing with a clear line of attack");
  initial.update(.0002f,{},false);
  check(e.windup>row.retreat,"the enemy commits before the hero moves");
  V reference{};
  for(int hz:{240,20,30,45,60,90,144,0}){
   Game g=initial;
   Enemy& attacker=g.enemies.front();
   CombatTimeline clock{g,hz};
   clock.advance(e.windup-row.retreat);
   clock.advance(e.windup,row.dir,true);
   check(attacker.strike>0&&g.walkable(g.player)&&g.enemyPositionClear(attacker.pos,attacker.radius(),0),
         "finish the swing on clear ground");
   check((g.hp<initial.hp)==row.hit,"the same retreat has the same result at contact");
   if(hz==240)reference=attacker.pos;
   else check(distance(attacker.pos,reference)<.003f,"short strides cannot accumulate extra distance along cover");
  }
 }
 // A real imp bolt crosses a northbound sprint in the Caldera.
 // At the two departure times its closest approach is .420060 and
 // .419960 respectively. A long step once joined both by a miss.
 {
  Game g(147931);
  g.activateField(WorldLocation::Volcano);
  g.player={10.65903091f,49.77720642f};
  g.enemies={g.makeEnemy(1220,FireImpType,{13.27451134f,52.48097992f})};
  Enemy& imp=g.enemies.front();
  imp.attack=imp.strike=imp.windup=imp.abilityCd=0;
  for(int tick=0;tick<70&&g.cinders.empty();tick++)g.update(1.f/60,{},false);
  check(g.cinders.size()==1,"a visible imp fires across the slope");
  for(bool hit:{false,true}){
   Game start=g;
   CombatTimeline{start,60}.advance(hit?.3819063301:.3818813301);
   check(start.hp==g.hp&&start.cinders.size()==1,"the bolt is still in flight before the sprint");
   for(int rate:{20,21,24,27,30,45,60,90,144,240,360,0}){
    Game run=start;
    CombatTimeline{run,rate}.advance(.21,{0,-1},true);
    check((run.hp<g.hp)==hit,"a grazing cinder uses the curved travel during acceleration");
   }
  }
 }
 // A wave can still be touching the hero when they step back
 // out from behind cover. Both creatures start a real attack.
 struct WaveEscape{int type;V from,hero,exit;double sprint;bool sameStep;};
 for(auto row:{
  WaveEscape{9,{39.0723915f,13.8497696f},{40.8979683f,13.1808472f},{0,1},1.179451,true},
  WaveEscape{BellKeeper,{8.8075619f,11.0120182f},{8.2665663f,13.4387398f},{-1,-1},1.807582,true},
  WaveEscape{BellKeeper,{103.7901993f,22.8694572f},{101.6556931f,21.3108311f},{1,-1},1.796017,false}
 }){
  Game initial(147931);
  initial.activateField(enemyInfo(row.type).realm);
  initial.player=row.hero;
  initial.enemies={initial.makeEnemy(1220,row.type,row.from)};
  Enemy& caster=initial.enemies.front();
  caster.attack=caster.strike=caster.abilityCd=0;
  if(row.type==BellKeeper)caster.keeperRootsCd=MarshRoots.cooldown;
  CombatTimeline prepare{initial,60};
  prepare.advance(.0002);
  check(initial.travellingWave(caster),"the unprotected target starts a wave");
  const auto& spec=caster.abilityProfile();
  prepare.advance(spec.windup-.415);
  prepare.advance(spec.windup-.28,row.exit*-1,true);
  check(!initial.clearEnemySegment(caster.pos,initial.player,AreaCoverPadding),
        "the hero reaches solid cover during the warning");
  for(int hz:{20,30,45,60,90,144,360,0})for(double wait:{-.04,0.,.10}){
   Game g=initial;
   CombatTimeline clock{g,hz};
   clock.advance(row.sprint+wait-prepare.time);
   check(g.hp==initial.hp,"the wave cannot damage a hidden hero");
   clock.advance(clock.time+.25,row.exit,true);
   const bool hit=wait<0||(wait==0&&row.sameStep);
   check((g.hp<initial.hp)==hit,"leaving cover inside the band counts even near its trailing rim");
   check((g.enemies[0].abilityMask!=0)==hit,"a blocked wave does not expend a hit");
  }
 }
 // Sand imprisonment stops the caster, too. Both the approach before
 // the cast and the remaining time after the pulse belong to movement.
 for(int hz:{20,29,60,144,240,0})for(double pending:{0.,.03617,.12345}){
  Game g(5337289);
  g.activateField(WorldLocation::Desert);
  g.enemies={g.makeEnemy(DesertBossId,DesertBossType,DesertBossHome)};
  g.player=DesertBossHome+V{4,0};
  auto& boss=g.enemies.front();
  boss.sandPrisonCd=pending;
  const float pace=enemySpeed(DesertBossType);
  CombatTimeline clock{g,hz};
  clock.advance(pending+.11);
  const V planted=boss.pos;
  check(boss.sandPrisonCasts==1&&std::abs(g.sandPrisonRemaining-(SandPrisonDuration-.11))<.0001&&
        std::abs(distance(planted,DesertBossHome)-pace*pending)<.0002,
        "prison holds the hero and preserves movement up to the cast");
  clock.advance(pending+SandCastDuration);
  check(distance(boss.pos,planted)<.0002f,"the Dune stays planted through the sand pulse");
  clock.advance(pending+SandCastDuration+.178);
  check(std::abs(distance(DesertBossHome,boss.pos)-pace*(pending+.178))<.0002,
        "the pursuit resumes at the end of the sand pulse");
 }
 // After a real bite, a retreating target must not grant the wolf a
 // pursuit stride during the last part of the recovery animation.
 for(int hz:{20,25,30,60,144,240,0}){
  auto g=base;
  const V at{32,30};
  g.enemies={g.makeEnemy(56,1,at)};
  g.player=at+V{enemyInfo(1).attackReach-.02f,0};
  g.update(0,{},false);
  CombatTimeline clock{g,hz};
  clock.advance(meleeWindup(1));
  const auto& wolf=g.enemies.front();
  const V after=wolf.pos;
  check(g.hp<base.hp&&near(wolf.strike,meleeRecovery(1)),"retreat starts when the bite lands");
  const double ready=clock.time+meleeRecovery(1);
  clock.advance(ready,{1,0});
  check(distance(wolf.pos,after)<.0001f,"the wolf stays planted until recovery ends");
  clock.advance(ready+.03,{1,0});
  check(near(distance(wolf.pos,after),.03f*enemySpeed(1)),"only time after the recovery moves a pursuing wolf");
 }
 // A wolf may notice the hero partway through a frame. Only the time
 // after that instant belongs to the chase, even on a moving patrol.
 for(int hz:{20,27,60,144,240,0})for(int course:{-1,0,1}){
  constexpr float crossing=.017f;
  auto g=base;
  const V origin{38.7f,30};
  const float pace=enemySpeed(1),patrol=course*pace*PatrolSpeedFactor;
  g.player=origin-V{EnemySightRange+(WalkSpeed-patrol)*crossing,0};
  g.enemies={g.makeEnemy(56,1,origin)};
  auto& wolf=g.enemies.front();
  if(course){
   wolf.behavior=EnemyBehavior::Patrol;wolf.patrolGoalActive=true;
   wolf.patrolGoal=origin+V{course*1.5f,0};
  }else wolf.patrolWait=1;
  CombatTimeline timeline{g,hz};
  timeline.advance(.05,{1,0});
  check(wolf.behavior==EnemyBehavior::Chase&&near(wolf.pos.x,origin.x+patrol*crossing-pace*(.05f-crossing)),
        "patrol and pursuit use only their own parts of the sight crossing");
 }
 // A new patrol can walk into sight on its first step, also when a
 // pause runs out mid-frame. Only the remaining time is chase time.
 for(int hz:{20,24,60,144,480,0})for(float wait:{0.f,.009f}){
  auto g=base;
  const V origin{38.7f,30};
  g.enemies={g.makeEnemy(56,1,origin)};
  auto& wolf=g.enemies.front();
  wolf.patrolWait=wait;
  auto patrol=wolf;
  check(g.choosePatrolGoal(patrol),"predict the first patrol destination");
  const V axis=normalized(patrol.patrolGoal-origin);
  const float pace=enemySpeed(1),walk=pace*PatrolSpeedFactor*.011f;
  g.player=origin+axis*(EnemySightRange+walk);
  CombatTimeline{g,hz}.advance(.05);
  check(wolf.behavior==EnemyBehavior::Chase&&near(distance(wolf.pos,origin),walk+pace*(.039f-wait)),
        "only the visible part of a first patrol step uses pursuit speed");
 }
 // The spider comes to a stop just before it sees the running hero.
 // Counting its pause as movement used to turn a late roll into a dodge.
 for(int hz:{20,24,25,60,144,480,0})for(bool earlyDodge:{true,false}){
  auto g=enemyAbilityArena(5);g.shrines={};
  auto& spider=g.enemies.front();
  spider.behavior=EnemyBehavior::Patrol;spider.patrolGoalActive=true;
  spider.patrolGoal={59.925258f,40.169174f};
  g.player={62.927032f,34.05651f};
  const float hp=g.hp;
  CombatTimeline sim{g,hz};
  sim.advance(.33,normalized(V{.105431f,1.166612f}),true);
  sim.advance(2.067186+(earlyDodge?-.012:.012));
  check(g.startRoll(normalized(V{-.442f,.897f})),"start the roll beside a stopped patrol");
  sim.advance(2.20);
  check((g.hp==hp)==earlyDodge,"a late roll cannot escape the spider after the patrol stop");
 }
 // Real turns into a bridge entrance, round scenery and past a chest.
 // The last part of the pursuit decides whether the attack is in range.
 struct TurnTest{unsigned seed;int type;V enemy,hero,move;double ready;bool sprint;};
 constexpr TurnTest turns[]={
  {179181u,ShardHedgehog,{75,63},{70.44258f,63},{-1,0},.174704,false},
  {31324u,CopperScarabType,{112.33486f,93.97312f},{110.19854f,97.24316f},{.78542f,.22858f},.218952,false},
  {51123u,SandCobraType,{73.339554f,5.271788f},{78.1743f,9.464327f},{.714531f,-.650754f},.218182,true},
  {33421u,EmberDrakeType,{59.159744f,38.36883f},{55.8379f,34.84993f},{.28447f,-.74381f},.175062,true},
  {3151u,SandCobraType,{106.80531f,119.02871f},{102.621796f,123.98967f},{.59901f,.56544f},.218182,false},
  {2637831u,EmberDrakeType,{2.8373816f,50.968555f},{6.1134634f,54.712536f},{-.49702f,.75289f},.198932,true},
  {51123u,EmberDrakeType,{37.236492f,75.675827f},{36.595116f,70.760376f},{-.874302f,-.150314f},.192772,true}
 };
 for(const auto& site:turns){
  const auto [seed,type,at,hero,move,ready,run]=site;
  Game field(seed);field.activateField(enemyInfo(type).realm);
  if(field.inRidge())field.ridgeLight={true,true,true};
  field.enemies={field.makeEnemy(817,type,at)};
  field.player=hero;
  if(run)field.equipment[4]=item(Kind::Boots);
  field.enemies[0].abilityCd=ready;
  field.enemies[0].attack=0;
  check(field.walkable(hero)&&field.canSeePlayer(field.enemies[0]),"unobstructed initial sighting beside cover");
  V reference[2]{};
  for(int hz:{480,20,23,24,36,60,132,144,0})for(bool beyond:{false,true}){
   auto g=field;
   auto& actor=g.enemies.front();
   if(beyond)actor.pos=actor.home=at+normalized(at-hero)*.005f;
   CombatTimeline{g,hz}.advance(ready,normalized(move),run);
   if(hz==480)reference[beyond]=actor.pos;
   else check(distance(actor.pos,reference[beyond])<.003f,"the same path round the obstacle at each update rate");
   check(actor.abilityCasts==int(!beyond),"round cover only after the actual change of course");
  }
 }
 // A turn and the loss of sight can occur in the same stride. A gap
 // between the supports of a marsh prop can be visible for under 2 ms.
 // Includes a failed search, a retry, and a detour round a tight corner.
 struct SightTurn{int type;V from,hero,move;bool sprint;};
 for(const auto& site:{
  SightTurn{SlateIbex,{49.708225f,75.055916f},{51.024014f,78.952644f},{.74057704f,-.6719715f},true},
  SightTurn{FrostLynx,{100.12587f,85.399025f},{103.622917f,87.10598f},{.20224048f,-.9793359f},true},
  SightTurn{BellKeeper,{28.788788f,50.802673f},{32.480202f,51.8512f},{-.08888659f,.9960418f},true},
  SightTurn{BellKeeper,{32.56978f,52.56978f},{30.324003f,49.483963f},{1,-1},false},
  SightTurn{DesertBossType,{76.78953f,65.313774f},{74.93337f,61.471584f},{-.5917896f,.8060925f},false},
  SightTurn{DesertBossType,{67.25653f,61.602692f},{70.95448f,59.96905f},{-1,-1},true}
 }){
  Game field(5337289);
  field.activateField(enemyInfo(site.type).realm);
  field.enemies={field.makeEnemy(1220,site.type,site.from)};
  field.player=site.hero;
  auto& actor=field.enemies.front();
  actor.attack=0;
  actor.patrolWait=1.3f;
  if(field.canSeePlayer(actor))field.rememberPursuitTarget(actor,field.player);
  if(site.type==BellKeeper)actor.abilityCd=actor.abilityProfile().cooldown;
  auto sightClock=[](Enemy& e)->double&{
   return e.type==DesertBossType?e.sandPrisonCd:e.type==BellKeeper?e.keeperRootsCd:e.boarChargeCd;
  };
  sightClock(actor)=1.5;
  double reference=0;
  V foot{};
  for(int hz:{600,20,24,25,30,44,55,60,144,0}){
   auto g=field;
   CombatTimeline{g,hz}.advance(.289,normalized(site.move),site.sprint);
   auto& who=g.enemies.front();
   const double elapsed=1.5-sightClock(who);
   if(hz==600){
    check(elapsed>.02&&elapsed<.288,"the target crosses the edge of cover");
    reference=elapsed;foot=who.pos;
   }else{
    check(std::abs(elapsed-reference)<.0015,"only time with sight of the hero advances the cooldown at a bend");
    check(distance(foot,who.pos)<.003f,"the pursuit keeps its progress through a turn or a failed search");
   }
   if(site.type==BellKeeper||site.type==DesertBossType)for(bool early:{false,true}){
    auto cast=field;
    auto& boss=cast.enemies.front();
    sightClock(boss)=reference+(early?-.006:.006);
    CombatTimeline{cast,hz}.advance(.289,normalized(site.move),site.sprint);
    const bool caught=site.type==BellKeeper?boss.keeperRootsCasting:cast.sandPrisonRemaining>0;
    check(caught==early,"cover protects against a late cast but cannot undo an earlier one");
   }
  }
 }
 // Rounding at large coordinates must not add up over hundreds of steps.
 for(int hz:{20,60,144,240,300,360,0}){
  auto g=enemyAbilityArena(BellKeeper,6.45f);
  g.shrines={};
  auto& keeper=g.enemies.front();
  keeper.abilityCd=keeper.abilityProfile().cooldown;
  const V from{129,12};
  keeper.pos=keeper.home=from;g.player=from+V{6.45f,0};
  check(g.walkable(g.player)&&g.clearEnemySegment(from,g.player,keeper.radius()),"unobstructed keeper approach");
  CombatTimeline timeline{g,hz};
  timeline.advance(2.82);
  check(near(keeper.pos.x,from.x+enemySpeed(BellKeeper)*2.82f),
        "a long approach retains subpixel stride at the far end of the map");
 }
 // Start the warning on entry into range, including the last part of
 // the approach. A slower update must not turn a late roll into a dodge.
 for(int hz:{20,27,60,144,240,0})for(bool close:{false,true}){
  constexpr float approach=.017f;
  auto initial=base;
  initial.player={32,30};
  const V move{close?1.f:0.f,0};
  const float speed=enemySpeed(1)+(close?WalkSpeed:0.f);
  const float reach=enemyInfo(1).attackReach;
  initial.enemies={initial.makeEnemy(56,1,initial.player+V{reach+speed*approach,0})};
  for(double margin:{-.012,.012}){
   auto g=initial;
   CombatTimeline timeline{g,hz};
   timeline.advance(.05,move);
   const auto& wolf=g.enemies.front();
   check(near(wolf.windup,meleeWindup(1)-(.05f-approach))&&
         near(wolf.pos.x,initial.player.x+reach+move.x*WalkSpeed*approach),
         "wolf starts the warning and plants its paws at the instant it reaches the hero");
   timeline.advance(approach+meleeWindup(1)+margin);
   check(g.startRoll({1,0}),"roll across an approaching wolf");
   timeline.advance(approach+meleeWindup(1)+.08);
   check((g.hp<initial.hp)==(margin>0),"a roll after contact cannot dodge the first bite");
  }
 }
 // The same pursuit boundary applies to a pounce and to a ranged cast.
 for(int type:{FrostLynx,SlateIbex,SandCobraType,ObsidianSentinelType}){
  auto initial=enemyAbilityArena(type);
  initial.shrines={};
  auto& e=initial.enemies.front();
  const bool pounce=chargingSpecies(type);
  const auto& rush=chargeProfile(type);
  const auto& cast=enemyAbilityProfile(type);
  const float reach=pounce?rush.speed*rush.duration+e.radius():cast.maxRange;
  const float full=pounce?rush.windup:cast.windup;
  e.boarChargeCd=e.abilityCd=0;
  initial.player=e.pos+V{reach+.082f,0};
  auto warning=[&](const Game& g){
   const auto& foe=g.enemies[0];
   return pounce?foe.boarWindup:foe.abilityBusy()?full-foe.abilityAge:0.f;
  };
  Game reference=initial;
  CombatTimeline{reference,240}.advance(.05,{-1,0});
  for(int hz:{20,27,60,144,0}){
   auto g=initial;
   CombatTimeline{g,hz}.advance(.05,{-1,0});
   check(warning(g)>full-.05f&&warning(g)<full&&near(warning(g),warning(reference))&&
         distance(g.enemies[0].pos,reference.enemies[0].pos)<.001f,
         "walking into pounce or spell range never consumes warning time before entry");
  }
 }
 // A ready throw or charge has two boundaries. The hero can come
 // into view or step back far enough from a pursuing creature.
 for(int type:{BoarType,StoneGuardianType})for(bool distant:{false,true})for(int hz:{20,27,60,144,240,0}){
  constexpr float crossing=.017f;
  auto g=base;
  g.player={32,30};
  const bool thrower=type==StoneGuardianType;
  const float pace=distant?0.f:enemySpeed(type);
  const float inner=thrower?BoulderMinRange:BoarChargeMinRange;
  const float start=distant?EnemySightRange+WalkSpeed*crossing:inner-(WalkSpeed-pace)*crossing;
  const V origin=g.player+V{start,0};
  g.enemies={g.makeEnemy(56,type,origin)};
  auto& e=g.enemies.front();
  e.boarChargeCd=e.boulderCd=0;e.patrolWait=1;
  CombatTimeline{g,hz}.advance(.05,{distant?1.f:-1.f,0});
  const float left=thrower?e.boulderWindup:e.boarWindup;
  check(near(left,(thrower?BoulderWindup:BoarChargeWindup)-(.05f-crossing))&&near(e.pos.x,origin.x-pace*crossing),
        "a rush or throw uses only time after first sight or reaching minimum range");
 }
 // A special that becomes ready at the end of a stride must not
 // shorten that stride or make its range check at the previous feet.
 for(int type:{BoarType,CinderhornType,SlateIbex,FrostLynx,StoneGuardianType,VolcanoBossType}){
  constexpr float wait=.05f;
  const bool thrower=type==StoneGuardianType,eruption=type==VolcanoBossType;
  const float minimum=thrower?BoulderMinRange:eruption?3.f:chargeProfile(type).minRange;
  auto source=enemyAbilityArena(type);
  source.shrines={};
  if(source.inRidge())source.ridgeLight={true,true,true};
  const V origin=source.enemies.front().pos;
  source.enemies={source.makeEnemy(8000,type,origin)};
  auto clock=[&](Enemy& e)->double&{return thrower?e.boulderCd:eruption?e.eruptionCd:e.boarChargeCd;};
  for(int hz:{20,27,60,144,240,0})for(float extra:{.02f,.56f}){
   auto g=source;
   g.player=origin+V{minimum+extra,0};
   clock(g.enemies.front())=wait;
   Game control=g;
   clock(control.enemies.front())=1;
   CombatTimeline{control,hz}.advance(wait);
   CombatTimeline{g,hz}.advance(wait);
   const auto& e=g.enemies.front();
   check(distance(control.enemies.front().pos,e.pos)<.0005f&&distance(e.pos,origin)>.02f,
         "finishing a cooldown cannot steal the last approach step");
   const bool commit=eruption||distance(e.pos,g.player)>=minimum;
   const float warning=thrower?e.boulderWindup:eruption?e.eruptionWindup:e.boarWindup;
   const float full=thrower?BoulderWindup:eruption?VarkhorFirstFissure:chargeProfile(type).windup;
   check(near(warning,commit?full:0.f),"use the landing range and give a full charge or spell warning");
  }
  if(type==BoarType)for(int hz:{20,27,60,144,240,0})for(float start:{.01f,.039f}){
   auto g=source;
   g.player=origin+V{3.03f,0};g.equipment[4]=item(Kind::Boots);
   clock(g.enemies.front())=wait;
   const float hp=g.hp;
   CombatTimeline timeline{g,hz};
   timeline.advance(wait+BoarChargeWindup+start);
   timeline.advance(wait+BoarChargeWindup+BoarChargeDuration,{0,1});
   check(g.enemies.front().boarCharges==1&&(g.hp<hp)==(start>.02f),
         "the same early or late sidestep gives the same result at the edge of a boar charge");
  }
 }
 // Four charges and the guardian's throw have an inclusive inner rim.
 // Approach along open ground, including the steady uphill ridge grade.
 for(int type:{BoarType,CinderhornType,SlateIbex,FrostLynx,StoneGuardianType}){
  Game arena(5520);
  const auto realm=enemyInfo(type).realm;
  if(arena.location!=realm)arena.activateField(realm);
  if(arena.inRidge())arena.ridgeLight={true,true,true};
  const V at=arena.inRidge()?V{95,41}:arena.inVolcano()?V{112,118}:V{44,46};
  arena.enemies={arena.makeEnemy(1220,type,at)};
  const bool rock=type==StoneGuardianType;
  const double wait=rock?BoulderFirstDelay:BoarChargeFirstDelay;
  const double minRange=rock?BoulderMinRange:chargeProfile(type).minRange;
  const double stride=wait*enemySpeed(type)/std::sqrt(arena.inRidge()?1.+.011*.011:1.);
  for(int hz:{20,60,115,240,480,0})for(double edge:{-.0003,0.,.0003}){
   auto g=arena;g.player=at+V{float(minRange+stride+edge),0};
   CombatTimeline{g,hz}.advance(wait+.012);
   const auto& e=g.enemies.front();
   check(((rock?e.boulderWindup:e.boarWindup)>0)==(edge>=0),
         "the last approach stride counts exact contact at the minimum charge or throw radius");
  }
 }
 // The first eruption coincides with the second punch. On the ridge
 // the first storm competes with the third dive, after two full flights.
 for(int type:{VolcanoBossType,CopperOwl}){
  const bool owl=type==CopperOwl;
  Game arena(21673);arena.activateField(enemyInfo(type).realm);
  if(owl)arena.ridgeLight={true,true,true};
  arena.attributes[int(Attribute::Vitality)]=20;arena.hp=arena.maxHp();
  arena.player=owl?V{115.1f,28}:V{112.91f,119.576164f};
  arena.enemies={arena.makeEnemy(1220,type,owl?V{111,28}:V{112,118})};
  const auto& boss=arena.enemies.front();
  const double cd=owl?boss.owlStormCd:boss.eruptionCd;
  const double elapsed=owl?2.*(ridge::Lift+ridge::High+ridge::Dive+ridge::OwlCooldown):enemyInfo(type).cooldown;
  for(int hz:{20,60,115,240,480,0})for(double edge:{-.0006,0.,.0006}){
   auto g=arena;auto& e=g.enemies.front();
   (owl?e.owlCooldown:e.attack)=cd-elapsed+edge;
   CombatTimeline{g,hz}.advance(cd+.012);
   const bool special=owl?e.owlFlight==ridge::Flight::StormRise:e.eruptionWindup>0;
   const bool regular=owl?e.owlFlight==ridge::Flight::Rise:e.windup>0;
   check(!g.dead()&&special==(edge>=0)&&regular!=special,
         "the eruption or tornado wins an exact tie but does not interrupt an earlier attack");
  }
 }
 // Diagonal boot steps cross the edge of a boulder pulse on the forest
 // slope. A hit on the rim counts. Leaving half a millisecond earlier
 // puts the hero outside the damage ring but still in the knockback area.
 {
  auto field=enemyAbilityArena(StoneGuardianType);
  field.shrines={};
  field.equipment[4]=item(Kind::Boots);
  const V axis{std::cos(2.42f),std::sin(2.42f)};
  const V at=field.enemies.front().pos;
  field.enemies={field.makeEnemy(8000,StoneGuardianType,at)};
  field.enemies.front().boulderCd=.12f;
  field.player=at+axis*3.3186667f;
  for(int hz:{20,24,30,45,60,90,120,165,240,360,0})for(float step:{.0555f,.056f,.0565f}){
   auto g=field;
   CombatTimeline test{g,hz};
   const double release=.12f+BoulderWindup;
   test.advance(release+step);
   check(g.boulders.size()==1,"an aimed rock is airborne before the sidestep");
   test.advance(release+.5,{axis.y,-axis.x});
   check(g.knockedBack()&&(g.hp<field.hp)==(step>=.056f),
         "a grazing boulder pulse has one inclusive damage boundary at every tick rate");
  }
 }
 // A charge may stop partway through a collision step. The first
 // ordinary blow after it must have the full telegraph and no idle frame.
 for(int type:{BoarType,CinderhornType,SlateIbex,FrostLynx,StoneGuardianType})for(int hz:{20,27,60,144,240,0}){
  auto g=base;
  g.location=enemyInfo(type).realm;
  g.player=g.inRidge()?ridge::Arena:V{20,20};
  const bool stone=type==StoneGuardianType;
  const float range=stone?1.05f:type==BoarType?5.83f:3.1f;
  g.enemies={g.makeEnemy(91,type,g.player-V{range,0})};
  auto& e=g.enemies.front();
  const auto& profile=chargeProfile(type);
  float ready=0;
  if(stone){
   e.boulderRecovery=.2935f;e.boulderCd=BoulderCooldown-(BoulderRecovery-e.boulderRecovery);
   ready=e.boulderRecovery;
  }else{
   e.boarChargeCd=0;
   const float rush=type==BoarType?profile.duration:(distance(e.pos,g.player)-e.radius()-HeroBodyRadius)/profile.speed;
   ready=profile.windup+rush+profile.recovery;
  }
  CombatTimeline timeline{g,hz};
  timeline.advance(ready+.003);
  check(near(e.windup,meleeWindup(type)-.003f)&&!e.chargeBusy()&&e.boulderRecovery==0,
        "an adjacent target gets a full warning starting exactly when the rush or throw recovers");
  const float hp=g.hp;
  timeline.advance(ready+meleeWindup(type)-.0008);
  check(g.hp==hp,"the follow-up cannot hit before its warning ends");
  timeline.advance(ready+meleeWindup(type)+.0008);
  check(g.hp<hp,"the first follow-up cannot slip into the next input frame");
 }
 // Back up to the edge of a committed swing, an eruption and the
 // rounded end of the owl's talon sweep. The warning includes its rim.
 for(int type:{7,VolcanoBossType,CopperOwl}){
  const bool owl=type==CopperOwl,eruption=type==VolcanoBossType;
  Game field(owl?54321:eruption?58419:66681);
  if(field.location!=enemyInfo(type).realm)
   check(field.activateField(enemyInfo(type).realm),"reach the ground of the marked attack");
  if(owl)field.ridgeLight={true,true,true};
  field.player=owl?V{111,27}:eruption?V{83,20}:V{100.0141983f,46.2694397f};
  const V from=owl?V{115.342f,27}:eruption?V{83.21980286f,23.99796295f}:V{101,47};
  field.enemies={field.makeEnemy(817,type,from)};
  auto& caster=field.enemies.front();
  if(owl){
   caster.owlCooldown=0;
   for(int step=0;step<100&&caster.owlFlight!=ridge::Flight::Dive;step++)field.update(.02f,{},false);
   check(caster.owlFlight==ridge::Flight::Dive&&caster.owlWhistled&&distance(caster.owlTarget,field.player)<.00001f,
         "the owl locks its dive before the hero steps aside");
  }else if(eruption){
   caster.eruptionCd=0;
   field.update(.01f,{},false);
   check(std::any_of(field.fissures.begin(),field.fissures.end(),[&](const auto& f){return distance(f.pos,field.player)<.00001f&&f.age==0;}),
         "the central eruption is marked at the start of the retreat");
  }else{
   field.update(1.f/60,{},false);
   check(caster.windup==meleeWindup(type),"the tree is committed before the retreat");
  }
  const V axis=owl?V{-.39446047f,.91891289f}:eruption?V{.32420176f,-.94598794f}:normalized(field.player-from);
  const float travel=owl?.64709705f:eruption?VarkhorFissureReach:enemyInfo(type).attackReach+.35f-distance(field.player,from);
  const double due=owl?ridge::Dive-caster.owlClock:eruption?VarkhorFirstFissure:caster.windup;
  for(int hz:{20,30,60,90,144,240,480,0})for(float margin:{-.00015f,0.f,.00015f}){
   auto g=field;
   const V end=g.player+axis*(travel+margin);
   CombatTimeline clock{g,hz};
   clock.advance(g.surfaceDistance(g.player,end)/WalkSpeed,axis);
   clock.advance(due+.001);
   check(distance(g.player,end)<.00004f&&(g.hp<field.hp)==(margin<=0),
         "melee, ground fire and talons hit on the rim while a step beyond it is safe");
  }
 }
 // Back out of the second swing, either during its windup or just
 // before the preceding cooldown ends. Only the latter lets the enemy
 // follow for another 24 ms before planting its feet.
 for(int type:{0,1,6})for(int hz:{20,23,30,60,144,240,0})for(float lead:{0.f,.024f})for(float margin:{-.012f,.012f}){
  auto g=base;
  const auto& info=enemyInfo(type);
  const V start=g.player;
  g.enemies={g.makeEnemy(22,type,start-V{info.attackReach-.01f,0})};
  g.update(1.f/60,{},false);
  CombatTimeline clock{g,hz};
  clock.advance(info.cooldown-lead);
  const float hp=g.hp,follow=enemySpeed(type)*lead;
  const double step=(.55f+follow+margin)/WalkSpeed;
  clock.advance(info.cooldown-lead+step,{1,0});
  auto& foe=g.enemies.front();
  const V held=start-V{info.attackReach-.2f,0};
  check(foe.windup>0&&std::abs(g.surfaceDistance(held,foe.pos)-follow)<.0002f,
        "the second windup starts at the end of the last legal recovery stride");
  clock.advance(info.cooldown+meleeWindup(type)+.001);
  check(foe.strike>0&&(g.hp<hp)==(margin<0),
        "a retreat just beyond the second blow is safe regardless of frame time");
 }
 // At the map edge a roll cannot carry the hero out of reach. The sixth
 // bite must still hit inside the same guard or dodge window as the first.
 for(int hz:{20,27,60,144,240,360,0})for(int defense:{0,1,2}){
  auto g=base;
  g.player={MapWalkMin+.035f,30};
  g.enemies={g.makeEnemy(22,1,g.player+V{1.18f,0})};
  if(!defense)check(g.holdShield({1,0}),"hold guard against repeated bites");
  g.update(1.f/60,{},false);
  check(g.enemies[0].windup==meleeWindup(1),"first bite gets its complete warning");
  CombatTimeline timeline{g,hz};
  const double due=5.*enemyInfo(1).cooldown+meleeWindup(1);
  if(defense){
   timeline.advance(due-RollProtection+(defense==1?.003:-.003));
   check(g.startRoll({-1,0}),"start roll just inside or outside protection");
  }
  timeline.advance(due-.0006);
  const float before=g.hp;
  if(!defense)check(g.equipment[2].shieldWear==5,"no premature wear on sixth bite");
  timeline.advance(due+.0006);
  if(!defense)check(g.equipment[2].shieldWear==6&&g.hp==base.hp,"shield blocks on the sixth scheduled contact");
  else check((g.hp<before)==(defense==2)&&g.enemies[0].strike>0&&!g.dead(),
             "refresh rate cannot delay a repeated bite until after the roll");
 }
 // The hero has backed off after the windup began. A short last step
 // decides the hit, even when the frame ends partway through recovery.
 for(int type:{MarshLeech,CinderhornType,DuneJackalType}){
  auto arena=enemyAbilityArena(type,1.30f);
  arena.shrines={};
  auto& foe=arena.enemies.front();foe.abilityCd=20;
  arena.update(0,{},false);
  check(near(foe.windup,meleeWindup(type)),"a close target starts an ordinary lunge");
  const float range=type==MarshLeech?1.84f:enemyInfo(type).attackReach+.35f+(type==DuneJackalType?.62f:.395f);
  const float travel=type==MarshLeech?.923f:type==DuneJackalType?.728f:.476f;
  V end=foe.pos;
  for(int n=0;n<32;n++)end=end+terrain_height::step(arena.location,end,{travel/32,0});
  for(int hz:{20,24,30,45,60,90,120,240})for(float offset:{0.f,.012f}){
   auto g=arena;
   auto& e=g.enemies.front();e.windup-=offset;
   g.player=e.pos+V{range,0};
   for(int f=0;f<hz&&e.windup>0;f++){
    g.update(1.f/hz,{},false);
    if(e.windup>meleeLunge(type).duration+.00001f)
     check(near(distance(e.pos,foe.pos),0),"lunge never moves the attacker before its launch window");
   }
   check(e.strike>0&&distance(e.pos,end)<.004f,"terrain-adjusted lunge includes the first and last partial frame exactly once");
   check(near(g.hp,arena.hp-arena.incomingDamage(float(foe.damage()),foe.attackType())),
         "the last lunge step reaches the same retreating hero at every update rate");
  }
  for(bool cover:{false,true}){
   auto g=arena;
   auto& e=g.enemies.front();
   g.player=e.pos+V{range+.3f,0};
   if(cover){
    g.player=e.pos+V{range,0};
    g.props.push_back({e.pos+V{range*.5f,0},1,1});
   }
   for(int f=0;f<16&&e.windup>0;f++)g.update(.05f,{},false);
   check(e.strike>0&&g.hp==arena.hp,"cover or stepping beyond the full lunge prevents the hit");
  }
  // Place the projectile from an independently advanced, unopposed
  // lunge. A lethal hit two milliseconds either side of the bite or horn
  // strike must produce opposite outcomes, even inside a single frame.
  auto encounter=arena;
  constexpr float due=.027f;
  const auto stride=meleeLunge(type);
  const float reach=type==MarshLeech?marsh_leech::BiteContact:enemyInfo(type).attackReach+.35f;
  const float rest=foe.radius()+HeroBodyRadius+stride.clearance;
  encounter.level=61;encounter.hp=encounter.maxHp();
  encounter.player=foe.pos+V{(reach+rest)*.5f+stride.speed*due,0};
  encounter.enemies.front().windup=due;
  for(bool early:{false,true})for(bool spell:{false,true}){
   auto target=encounter;
   const float impact=due+(early?-.002f:.002f);
   target.update(std::min(impact,due),{},false);
   const auto at=target.enemies.front().pos;
   const float speed=spell?FireballSpeed:15.f;
   const V origin=at+V{foe.radius()+(spell?.18f:.09f)+speed*impact,0};
   for(int hz:{20,30,60,144,240}){
    auto g=encounter;
    if(spell)g.fireballs.push_back({origin,{-speed,0},7,10000});
    else g.arrows.push_back({origin,{-speed,0},7,10000});
    for(int f=0;f<hz&&g.enemies.front().alive;f++)g.update(1.f/hz,{},false);
    check(!g.enemies.front().alive&&near(g.hp,target.hp)&&(g.hp==encounter.hp)==early,
          "a lethal projectile interrupts only a later lunge contact");
    check(distance(at,g.enemies.front().pos)<.003f,"the body starts falling where the projectile met the lunge");
   }
  }
 }
 for(int type:{FireImpType,AshWraithType,SandCobraType})for(bool close:{false,true}){
  auto g=enemyAbilityArena(type,close?(type==SandCobraType?1.1f:.65f):3.8f);
  auto& caster=g.enemies.front();
  if(type==SandCobraType){
   caster.abilityAge=caster.abilityProfile().windup-.01f;caster.abilityDirection={1,0};caster.abilityCd=4;
  }else{caster.windup=.01f;caster.attack=1;}
  const V input=close?V{}:V{0,1};
  auto split=g;g.update(.05f,input,false);split.update(.01f,input,false);split.update(.04f,input,false);
  if(close){
   check(g.hp<100&&near(g.hp,split.hp),"a newly launched shot can hit during the remainder of the same frame");
  }else if(type==SandCobraType){
   check(g.venomGlobs.size()==3&&split.venomGlobs.size()==3&&near(g.venomGlobs.front().remaining,6.76f)&&
         distance(g.venomGlobs.front().pos,split.venomGlobs.front().pos)<.001f,"venom travels for exactly the time since release");
  }else{
   check(g.cinders.size()==1&&split.cinders.size()==1&&near(g.cinders.front().remaining,6.7f)&&
         distance(g.cinders.front().velocity,split.cinders.front().velocity)<.001f,"fire uses the target at release and travels for the rest of the frame");
  }
 }
 auto enchant=[&](Game& g,Spell spell){
  g.advancedCooldowns[int(spell)-int(Spell::FireRain)]=spellDefinition(spell).cooldown-EnchantmentDuration+expires;
 };
 for(int steps:{1,2,3,6,10}){
  auto play=[steps](Game& g){for(int i=0;i<steps;i++)g.update(.05f/steps,{},false);};
  for(float at:{early,late}){
   const bool active=at<expires;
   for(int lock=0;lock<6;lock++){
    auto g=base;
    const auto& e=add(g,1,1.14f,at);
    const float unguarded=g.hp-g.incomingDamage(float(e.damage()),e.attackType());
    switch(lock){
    case 0:g.swing=expires;break;
    case 1:g.marshRootsRemaining=MarshRootsFade+expires;break;
    case 2:g.sandPrisonRemaining=expires;break;
    case 3:g.rollRemaining=expires;g.rollDirection={0,1};break;
    case 4:g.heroKnockdownRemaining=expires;break;
    case 5:g.meleeDuration=powerAttack(PowerStyle::Sword).duration;g.swing=expires*powerAttackRate(PowerStyle::Sword);break;
    }
    check(g.holdShield({1,0})&&!g.guarding(),"guard input waits for the current action to finish");
    play(g);
    check(g.guarding()&&near(g.hp,active?unguarded:100)&&g.equipment[2].shieldWear==int(!active),
          "the final part of a roll, attack, prison, roots or knockdown must not guard early");
   }
   for(int mask:{1,2,3}){
    auto g=base;
    g.attributes[int(Attribute::Defense)]=3;
    const auto& e=add(g,1,1.14f,at);
    const float normal=g.incomingDamage(float(e.damage()),e.attackType());
    if(mask&1)g.defenseSeconds=expires;
    if(mask&2)enchant(g,Spell::StoneSkin);
    const float reduced=g.incomingDamage(float(e.damage()),e.attackType());
    play(g);
    check(normal>reduced&&near(g.hp,100-(active?reduced:normal))&&g.defenseSeconds==0&&!g.enchantmentTime(Spell::StoneSkin),
          "armor gifts and stone skin expire at contact, including stacked bonuses");
    g=base;g.equipment[0]=item(Kind::Axe);
    auto& target=add(g,1,1.24f,.7f);
    if(mask&1)g.attackSeconds=expires;
    if(mask&2)enchant(g,Spell::Fury);
    const float factor=active?g.attackMultiplier():1;
    g.meleeDuration=AxeAttackDuration;g.swing=AxeAttackDuration-AxeImpactFrame/60.f+at;
    const float damage=damageAfterArmor(float(g.damage()),g.enemyDefense(target,DamageType::Physical));
    play(g);
    check(g.combatImpacts.size()==1&&g.combatImpacts[0].fury==bool(active&&(mask&2))&&
          near(300-target.hp,damage*factor*(g.combatImpacts[0].critical?CriticalMultiplier:1.f)),
          "axe impact and its flash use the same timed physical bonuses");
   }
   for(PowerStyle style:{PowerStyle::Axe,PowerStyle::Sword,PowerStyle::Dagger,PowerStyle::Spear}){
    auto g=base;const auto& power=powerAttack(style);
    g.equipment[0]=item(power.weapon);
    auto& target=add(g,1,1.20f,.7f);
    g.attackSeconds=expires;enchant(g,Spell::Fury);
    g.meleeDuration=power.duration;g.swing=power.duration-power.contact+at*powerAttackRate(style);
    const float damage=damageAfterArmor(g.damage()*power.multiplier,g.enemyDefense(target,DamageType::Physical));
    const float factor=active?g.attackMultiplier():1.f;
    play(g);
    check(g.combatImpacts.size()==1&&g.combatImpacts[0].fury==active&&
          near(300-target.hp,damage*factor*(g.combatImpacts[0].critical?CriticalMultiplier:1.f)),
          "charged melee hits sample both bonuses in real seconds, not authored animation seconds");
   }
  }
  {
   auto g=base;
   // Truncate the flight at its range before the step ends.
   const auto& target=add(g,1,1.8f,.7f);
   const V start=target.pos-V{target.radius()+.09f+12*early,0};
   g.arrows.push_back({start,{12,0},12*.017f,50});
   g.attackSeconds=expires;enchant(g,Spell::Fury);
   const float damage=damageAfterArmor(50,g.enemyDefense(target,DamageType::Physical))*g.attackMultiplier();
   play(g);
   check(g.arrows.empty()&&near(300-target.hp,damage)&&g.combatImpacts.size()==1&&g.combatImpacts[0].fury,
         "a short arrow flight uses its travel time rather than the whole frame for bonus expiry");
  }
  for(bool reversed:{false,true}){
   auto g=base;
   add(g,1,1.14f,late);add(g,2,-1.14f,early);
   auto broken=g;broken.equipment[2]={};
   const float expected=100-broken.incomingDamage(float(g.enemies[0].damage()),g.enemies[0].attackType());
   if(reversed)std::reverse(g.enemies.begin(),g.enemies.end());
   g.equipment[2].shieldWear=9;g.holdShield({1,0});play(g);
   check(g.equipment[2].empty()&&!g.guarding()&&near(g.hp,expected),
         "first contact takes the final block regardless of enemy order and next hit uses reduced armor");
   for(bool venom:{false,true}){
    g=base;const float arrowTime=reversed?early:late;
    const auto& attacker=add(g,1,1.14f,reversed?late:early);
    const V from=g.player-V{.42f+6*arrowTime,0};
    if(venom)g.venomGlobs.push_back({from,{6,0},3,42,99});
    else g.cinders.push_back({from,{6,0},3,42,99});
    const float loss=reversed?broken.incomingDamage(float(attacker.damage()),attacker.attackType()):broken.incomingDamage(42,DamageType::Magic);
    g.equipment[2].shieldWear=9;g.holdShield({1,0});play(g);
    check(g.equipment[2].empty()&&near(g.hp,100-loss)&&g.venomGlobs.empty()&&g.cinders.empty(),
          "melee, venom and fire compete for the last shield block in chronological order");
   }
  }
 }
}

// Preserve each side of a control change, including the result if a fatal
// return shot would otherwise erase a hit from earlier in the frame.
void combatOrderTests(){
 Game base;
 base.enemies.clear();base.props.clear();base.forage.clear();base.ground.clear();base.shrines={};
 base.player={30,30};base.facing={1,0};
 base.location=base.fieldLocation=WorldLocation::Desert;
 auto add=[](Game& g,int type,float x,float impact)->Enemy&{
  const V at=g.player+V{x,0};
  g.enemies.push_back({99+int(g.enemies.size()),type,at,at,300,300});
  auto& e=g.enemies.back();e.windup=impact;e.attack=1;e.abilityCd=2;return e;
 };
 // At the high end of the map a float tile has less fractional precision.
 // Test contacts on both sides of the endpoint and of a tangential pass.
 for(int hz:{20,60,144,240,360})for(bool spell:{false,true})for(bool graze:{false,true})
  for(float gap:{-.00012f,0.f,.00012f}){
   Game g=base;
   g.player={131.4375f,132.78125f};
   const V axis=normalized(V{-.84f,-.41f}),side{-axis.y,axis.x};
   const float range=spell?FireballRange:13.8f;
   const float margin=enemyInfo(1).radius+(spell?.18f:.09f)+gap;
   const V at=g.player+(graze?axis*(.81f*range)+side*margin:axis*(range+margin));
   g.enemies={g.makeEnemy(56,1,at)};
   if(spell)g.fireballs.push_back({g.player,axis*FireballSpeed,range,10});
   else g.arrows.push_back({g.player,axis*24,range,10});
   std::vector<Game::ProjectileHit> contacts;
   for(int frame=0;frame<2*hz&&contacts.empty();++frame){
    if(spell)g.traceFireballs(1.f/hz,{},contacts);
    else if(g.arrows.front().remaining>0)g.traceArrows(1.f/hz,{},contacts);
    else break;
   }
   const bool touched=std::any_of(contacts.begin(),contacts.end(),[](const auto& hit){return hit.target!=nullptr;});
   // A spell also explodes at the end of its range. Both triggers place
   // the same impact on this tie. Check the position instead of its owner.
   if(spell&&!graze&&gap==0)
    check(!contacts.empty()&&distance(contacts.front().position,g.player+axis*range)<.00005f,
          "a spell meeting a body exactly at maximum range still bursts at the tip");
   else check(touched==(gap<=0),"projectile range and grazing contacts are independent of step count");
  }
 // A fully drawn bow can just reach the front of a distant wolf. At this
 // bearing the result used to depend on the update rate.
 {
  Game forest(183981);forest.player={105,100};
  forest.enemies.clear();forest.equipment[0]=item(Kind::Bow);forest.bag[0]=item(Kind::Arrow,0,9);
  const V aim=normalized(V{-.29028475f,.95694041f});
  for(float gap:{0.f,.00012f})for(int hz:{20,25,30,60,144,240}){
   auto g=forest;
   auto wolf=g.makeEnemy(1220,1,g.player+aim*BowMaxRange+aim*(enemyInfo(1).radius+.09f+gap));
   wolf.patrolWait=3;g.enemies={wolf};
   check(g.beginBow(aim),"the hero begins to draw the bow");
   g.bowDrawTime=BowDrawDuration;
   check(g.releaseBow(),"the hero shoots the distant wolf");
   for(int f=0;f<hz&&!g.arrows.empty();++f)g.update(1.f/hz,{},false);
   check(g.arrows.empty()&&(g.enemies.front().hp<wolf.hp)==(gap==0),
         "an arrow includes the last point of its path and stops there");
  }
 }
 // A skim along a tree, a bridge upright or a stair post is blocked.
 // Leave the same narrow space beside it and the wolf or hedgehog is hit.
 auto shotPastCover=[](unsigned seed,int type,V start,V aim){
  Game field(seed);
  if(type==ShardHedgehog){
   check(field.activateField(WorldLocation::Ridge),"set up the ridge shot");
   field.ridgeLight={true,true,true};
  }
  field.equipment[0]=item(Kind::Bow);field.bag[0]=item(Kind::Arrow,0,9);
  const V side{-aim.y,aim.x};
  for(float gap:{-.00012f,0.f,.00012f})for(int hz:{20,25,60,144,240}){
   auto g=field;g.player=start-side*gap;
   auto foe=g.makeEnemy(1220,type,g.player+aim*7.84f);
   foe.patrolWait=3;g.enemies={foe};
   check(g.beginBow(aim),"aim past the obstacle");
   g.bowDrawTime=BowDrawDuration;
   check(g.releaseBow(),"launch the arrow beside the obstacle");
   for(int f=0;f<hz&&!g.arrows.empty();++f)g.update(1.f/hz,{},false);
   check(g.arrows.empty()&&(g.enemies.front().hp<foe.hp)==(gap>0),
         "a projectile skimming cover cannot go through it");
  }
 };
 shotPastCover(452003,1,{43.02362442f,5.018779755f},{.985391736f,.1703031957f});
 shotPastCover(36532,ShardHedgehog,{67.3157196f,66.8210144f},{.81895715f,-.5738546848f});
 shotPastCover(147931,ShardHedgehog,{52.50965881f,84.10381317f},{-.700594306f,.7135598063f});
 // At the second flight, the icicle touches the moving target just
 // before the stairs slow it down. The rest of the stride is uphill.
 {
  Game stairs(84322);
  check(stairs.activateField(WorldLocation::Ridge),"set up the stair landing");
  stairs.player={47,91};stairs.ridgeLight={true,true,true};stairs.learnedSpells=AllSpells;
  const V aim{-.881921351f,.471396625f};
  const V at{41.8989563f,94.73118591f};
  const V normal=normalized(V{42.62525177f,94.19993591f}-(stairs.player+aim*5.381902218f));
  for(float gap:{-.00012f,0.f,.00012f})for(int hz:{20,21,23,25,30,60,144,240}){
   auto g=stairs;
   auto foe=g.makeEnemy(1220,ShardHedgehog,at+normal*gap);g.enemies={foe};
   check(g.chooseSpell(Spell::IceShard)&&g.spell(aim),"fire an icicle at the approaching hedgehog");
   for(int f=0;f<hz&&!g.fireballs.empty();++f)g.update(1.f/hz,{},false);
   check(g.fireballs.empty()&&(g.enemies.front().hp<foe.hp)==(gap<=0),
         "the uphill stride does not change a grazing hit on the landing");
  }
 }
 // A final fraction left from earlier steps cannot bend a fireball into
 // a tree. The impact radius around the tree cannot reach this wolf.
 {
  Game field(226476);field.player={84.45757294f,139.5710602f};
  const V aim{.2479795963f,-.9687652588f};
  auto target=field.makeEnemy(1220,1,field.player+aim*7.84f);
  target.patrolWait=3;field.enemies={target};field.learnedSpells=AllSpells;
  for(int hz:{20,23,30,60,144,240,480}){
   Game shot=field;
   check(shot.chooseSpell(Spell::Fireball)&&shot.spell(aim),"shoot a fireball past the tree");
   for(int frame=0;frame<2*hz&&!shot.fireballs.empty();++frame)shot.update(1.f/hz,{},false);
   check(shot.fireballs.empty()&&shot.enemies[0].hp<target.hp,"the fireball clears the same edge each time");
  }
 }
 // At a simultaneous binding, a guard already in place still protects.
 // At release, protection starts at the moment the binding ends.
 for(int hz:{20,60,120,240})for(bool fire:{false,true})for(bool ending:{false,true})
  for(float offset:{-.00006f,0.f,.00007f}){
   auto g=base;g.player={131.4375f,132.78125f};
   constexpr float at=.671f;
   const V direction=normalized(V{1,1});
   g.equipment[2]=item(Kind::Shield);
   if(ending)g.sandPrisonRemaining=at;
   else{
    auto& boss=add(g,DesertBossType,-4,0);boss.sandPrisonCd=at;boss.strike=1;
   }
   g.holdShield(direction);
   const float speed=fire?7.5f:6.f;
   const V from=g.player-direction*(.42f+speed*(at+offset));
   if(fire)g.cinders.push_back({from,direction*speed,7,23,105});
   else g.venomGlobs.push_back({from,direction*speed,7,23,105});
   for(int n=0;n<hz&&(!g.cinders.empty()||!g.venomGlobs.empty());++n)g.update(1.f/hz,{},false);
   const bool blocked=ending?offset>=0:offset<=0;
   check(g.cinders.empty()&&g.venomGlobs.empty()&&g.equipment[2].shieldWear==int(blocked)&&
         (g.hp==base.hp)==blocked,"venom and cinders meet a shield on the correct side of the interruption");
  }
 for(int steps:{1,2,3,6,10}){
  auto play=[steps](Game& g,V direction=V{}){for(int i=0;i<steps;i++)g.update(.05f/steps,direction,false);};
  for(bool returnFire:{false,true}){
   auto g=base;
   const auto& wave=enemyAbilityProfile(9);
   const float gap=copperWaveRadius(.5f)-(.16f+HeroBodyRadius)-.022f;
   auto& caster=add(g,9,-gap,0);
   caster.abilityAge=wave.windup+wave.active*.5f;
   caster.abilityDirection={1,0};
   g.chests[0].location=g.location;
   g.chests[0].pos=g.player+V{ChestRadius+HeroBodyRadius+.112f,0};
   check(g.startRoll({1,0}),"begin a roll inside a travelling wave");
   g.rollRemaining=.09f; // Past the protected part of the roll.
   if(returnFire)g.arrows.push_back({g.player-V{5,0},{-18,0},4,18});
   // The player catches the inner rim, stops at the chest, and is
   // behind it again at 50 ms. Both endpoints alone look safe.
   play(g,{1,0});
   check(g.hp<base.hp&&g.enemies[0].abilityMask==1,
         "the wave catches a roll before a chest stops it, even without a counterattack");
  }
  for(bool fire:{false,true}){
   auto g=base;g.sandPrisonRemaining=.032f;
   if(fire)g.cinders.push_back({g.player-V{.42f+.013f*7.5f,0},{7.5f,0},.0135f*7.5f,25,100});
   else g.venomGlobs.push_back({g.player-V{.42f+.013f*6,0},{6,0},.0135f*6,25,100});
   play(g,{1,0});
   check(g.hp==75&&g.player.x>30.06f,"movement after a hold cannot retroactively outrun a short-ranged bolt");
   for(bool stop:{false,true})for(bool inside:{false,true}){
    auto runner=base;
    const float speed=fire?7.5f:6.f;
    const V v=stop?V{.96f,-.28f}*speed:V{0,speed};
    // At 25 ms the player is already at the chest or just losing a
    // speed bonus. In each case the relative distance is minimal then.
    const V normal=stop?V{.28f,.96f}:normalized(V{speed,WalkSpeed*(1+Game::ShrineBonus*.5f)});
    const float travel=stop?.068f:WalkSpeed*(1+Game::ShrineBonus)*.025f;
    if(stop){
     runner.chests[0].location=runner.location;
     runner.chests[0].pos=runner.player+V{travel+ChestRadius+HeroBodyRadius,0};
    }else runner.speedSeconds=.025;
    const V from=runner.player+V{travel,0}+normal*(inside?.416f:.424f)-v*.025f;
    if(fire)runner.cinders.push_back({from,v,4,25,100});
    else runner.venomGlobs.push_back({from,v,4,25,100});
    play(runner,{1,0});
    check((runner.hp<base.hp)==inside,"grazing shots follow the actual stride through stops and expiring bonuses");
   }
  }
  for(bool reverse:{false,true}){
   auto g=base;g.equipment[2]=item(Kind::Shield);g.swing=.0205f;g.holdShield({1,0});
   for(float angle:{-.28f,0.f,.28f})
    g.venomGlobs.push_back({g.player-V{.54f,0},rotateAbilityDirection({1,0},angle)*6.f,7,25,100});
   if(reverse)std::swap(g.venomGlobs[0],g.venomGlobs[1]);
   play(g);
   check(g.hp==75&&g.equipment[2].shieldWear==0&&g.venomGlobs.empty(),
         "only the first arrival from a venom fan counts, including the centre shot just before guard");
   for(bool guard:{false,true})for(float contact:{.013f,.032f,.042f}){
    g=base;
    if(guard){g.equipment[2]=item(Kind::Shield);g.holdShield({1,0});}
    else g.startRoll({0,1});
    add(g,DesertBossType,-3,.5f).sandPrisonCd=.032;
    add(g,1,1.14f,contact);
    if(reverse)std::reverse(g.enemies.begin(),g.enemies.end());
    play(g);
    const bool protectedHit=contact<=.032f;
    check((g.hp==100)==protectedHit&&g.sandTrapped()&&!g.rolling()&&
          (!guard||g.equipment[2].shieldWear==int(protectedHit))&&std::abs(g.player.y-(guard?30.f:30.224f))<.002f&&
          std::abs(g.sandPrisonRemaining-(SandPrisonDuration-.018f))<.0001f,
          "sand interrupts a roll or block only for later hits, independent of enemy order");
   }
  }
  for(bool bow:{false,true}){
   auto g=base;
   add(g,DesertBossType,-3,.5f).sandPrisonCd=.013;
   add(g,1,1.16f,.6f);
   if(bow){
    g.equipment[0]=item(Kind::Bow);
    check(g.beginBow({1,0})&&g.releaseBow(),"queue a real quick shot before the trap");
    g.bowDrawTime=BowMinDrawTime-.035f;
   }else{
    g.equipment[0]=item(Kind::Axe);
    g.meleeDuration=AxeAttackDuration;g.swing=AxeAttackDuration-AxeImpactFrame/60.f+.035f;
   }
   play(g);
   check(g.sandTrapped()&&!g.bowDrawing&&g.arrows.empty()&&g.ammoCount()==base.ammoCount()&&
         g.enemies[1].hp==300&&g.swing==0,"a trap cancels later axe and queued bow strikes without spending ammunition");
  }
  {
   auto g=base;g.location=g.fieldLocation=WorldLocation::Swamp;
   auto& keeper=add(g,BellKeeper,-3,0);
   keeper.keeperRootsCasting=true;keeper.keeperRootsTarget=g.player;keeper.keeperRootsCd=4;
   keeper.abilityAge=MarshRoots.windup-.018f;
   g.equipment[2]=item(Kind::Shield);g.holdShield({1,0});add(g,1,1.14f,.036f);
   play(g,{1,0});
   check(g.rootBound()&&g.hp<100&&g.equipment[2].shieldWear==0&&std::abs(g.player.x-30.0684f)<.001f&&
         distance(g.player,g.marshRootsAnchor)<.0001f,"roots anchor the moving hero and stop guard before a later blow");
  }
  const float reach=enemyInfo(1).attackReach+.35f;
  for(int mode=0;mode<3;mode++){
   auto g=base;
   if(mode==0){g.rollDirection={1,0};g.rollRemaining=.021f;}
   if(mode==1)g.sandPrisonRemaining=.032f;
   if(mode==2)g.heroKnockdownRemaining=.032f;
   add(g,1,reach+(mode==0?.05f:.01f),.015f);
   play(g,{mode==0?-1.f:1.f,0});
   check((g.hp<100)==(mode==0),"a reversal after a roll or walk after a hold cannot move an earlier contact");
  }
  for(bool early:{false,true})for(bool lethal:{false,true})for(int kind=0;kind<3;kind++){
   auto g=base;
   g.location=g.fieldLocation=WorldLocation::Forest;
   auto& target=add(g,1,1.20f,early?.013f:.041f);target.hp=1;g.hp=lethal?1:80;
   const float start=g.hp;
   if(kind==0){
    g.equipment[0]=item(Kind::Axe);g.meleeDuration=AxeAttackDuration;g.swing=AxeAttackDuration-AxeImpactFrame/60.f+.035f;
   }else if(kind==1)g.arrows.push_back({target.pos-V{target.radius()+.09f+.035f*12,0},{12,0},7,50});
   else g.fireballs.push_back({target.pos-V{target.radius()+.18f+.035f*8,0},{8,0},7,50,false,Spell::Fireball});
   play(g);
   check((g.hp<start)==early&&g.dead()==(lethal&&early)&&target.alive==(lethal&&early),
         "a lethal axe, arrow or fireball cannot undo an earlier enemy hit or go off after death");
  }
  for(bool fire:{false,true})for(bool early:{false,true}){
   auto g=base;
   if(fire)g.location=g.fieldLocation=WorldLocation::Volcano;
   auto& target=add(g,fire?FireImpType:SandCobraType,1.20f,.6f);target.hp=1;
   const float when=early?.013f:.043f;
   if(fire)g.cinders.push_back({g.player+V{.42f+7.5f*when,0},{-7.5f,0},7,23,target.id});
   else g.venomGlobs.push_back({g.player+V{.42f+6*when,0},{-6,0},7,23,target.id});
   g.arrows.push_back({target.pos-V{target.radius()+.09f+.035f*12,0},{12,0},7,50});
   play(g);
   check(!target.alive&&g.hp==(early?77:100)&&g.venomGlobs.empty()&&g.cinders.empty(),
         "killing a caster cancels only bolts that were still flying at death");
  }
  // Two independent casters, the slower shot stored first. A lethal
  // second hit must neither erase the first nor reverse the recoil.
  for(bool fire:{false,true})for(bool lethal:{false,true}){
   auto g=base;g.hp=lethal?17:100;
   if(fire)g.location=g.fieldLocation=WorldLocation::Volcano;
   auto bolt=[&](V axis,float at,float damage,int owner){
    if(fire)g.cinders.push_back({g.player-axis*(.42f+7.5f*at),axis*7.5f,3,damage,owner});
    else g.venomGlobs.push_back({g.player-axis*(.42f+6*at),axis*6.f,3,damage,owner});
   };
   bolt({0,1},.0187f,21,100);bolt({1,0},.0074f,9,101);
   play(g);
   check(g.hp==(lethal?0:70)&&g.combatImpacts.size()==2&&g.combatImpacts[0].direction.x>.99f&&
         g.combatImpacts[1].direction.y>.99f&&(lethal||g.heroHitDirection.y>.99f),
         "incoming missiles without a shield land in time order even on the last hit");
  }
  for(bool early:{false,true}){
   auto g=base;g.location=g.fieldLocation=WorldLocation::Volcano;
   g.animation.runBlend=.5f;g.animation.motionInitialized=g.animation.moving=g.animation.sprinting=true;
   auto& caster=add(g,FireImpType,5,.25f);caster.hp=1;
   const V retreat{-1,0};const float at=.021f;
   const V contact=g.travelEnd(g.player,retreat*g.walkDistance(at,at,true,true));
   g.cinders.push_back({contact+V{.42f+at*7.5f,0},{-7.5f,0},3,23,caster.id});
   const float counter=at+(early?-.0004f:.0004f);
   g.arrows.push_back({caster.pos-V{caster.radius()+.09f+counter*16,0},{16,0},6,320});
   for(int i=0;i<steps;i++)g.update(.05f/steps,retreat,false,true);
   check(!caster.alive&&g.hp==(early?100:77),"a sprinting retreat uses the speed up to the bolt, not the rest of the frame");
  }
  {
   auto g=base;g.location=g.fieldLocation=WorldLocation::Forest;
   add(g,1,1.14f,.011f);g.equipment[2]=item(Kind::Shield);g.equipment[2].shieldWear=9;
   g.holdShield({1,0});
   const V dest=g.player-V{.1f,0};
   g.boulders.push_back({dest-V{2,0},dest,dest-V{.18f,0},.182f,.2f,2,100,30,123});
   play(g);
   check(g.knockedBack()&&g.equipment[2].empty()&&std::abs(100-g.hp-g.incomingDamage(30,DamageType::Physical))<.001f,
         "a guardian boulder landing after the final block sees the loss of passive armor");
  }
 }
}

// Check both the approach and the retreat, then which side gets the hit
// first. A dead runner must stop exactly where the arrow or axe struck.
void combatChargeTests(){
 Game base;
 base.enemies.clear();base.props.clear();base.forage.clear();base.ground.clear();base.shrines={};
 base.level=60; // Avoid levelling during a fatal contact.
 // An arrow is already in flight when a guardian's rock throws the hero
 // towards a charging boar. The player can be moving without any key down.
 for(float touch:{.012f,.044f})for(int hz:{20,30,60,120,240}){
  auto g=base;
  g.player={20.04f,20};
  g.boulders.push_back({{17,20},{20,20},{19.7f,20},.45f,.5f,25,70,BoulderDamage,13});
  g.updateBoulders(.05f,g.player);
  const float hp=g.hp,u=touch/BoulderKnockbackDuration;
  const float gap=BoarChargeSpeed*touch+length(g.heroKnockback)*u*(2-u);
  const float arrowTime=(gap+HeroBodyRadius-.09f)/(12+BoarChargeSpeed);
  const auto from=g.player+V{gap+HeroBodyRadius+enemyInfo(BoarType).radius,0};
  g.enemies.push_back(g.makeEnemy(731,BoarType,from));
  auto& e=g.enemies.front();e.boarRush=.35f;e.boarDirection={-1,0};e.boarAim=g.player;e.hp=1;
  g.arrows.push_back({g.player,{12,0},7,45});
  for(int f=0;f<hz&&e.alive;f++)g.update(1.f/hz,{},false);
  check(g.knockedBack()&&!e.alive&&(g.hp<hp)==(touch<arrowTime),
        "the first contact during a boulder knockback accounts for the hero's actual travel");
 }
 for(int type:{BoarType,CinderhornType,SlateIbex,FrostLynx}){
  base.location=base.fieldLocation=enemyInfo(type).realm;
  base.player=base.inRidge()?ridge::Arrival:base.inVolcano()?VolcanoArrival:V{30,30};
  const auto& charge=chargeProfile(type);
  for(int steps:{1,3,6,10,50})for(int mode=0;mode<8;mode++){
   auto g=base;
   const bool retreat=mode==1||mode==3;
   const float heroContact=mode%2?.043f:.012f;
   const float start=mode<4?2.65f:enemyInfo(type).radius+HeroBodyRadius+charge.speed*heroContact;
   const V origin=g.player+V{start,0};
   g.enemies.push_back(g.makeEnemy(731,type,origin));
   auto& e=g.enemies.front();
   e.boarRush=charge.duration;e.boarDirection={retreat?1.f:-1.f,0};e.boarAim=g.player;e.boarChargeCd=charge.cooldown;
   const float gap=retreat?.30f:.66f;
   const float startHp=e.hp;
   if(mode<2)g.arrows.push_back({origin-V{e.radius()+.09f+gap,0},{12,0},.48f,25});
   else if(mode<4)g.fireballs.push_back({origin-V{e.radius()+.55f+gap,0},{12,0},.48f,25,false,Spell::IceShard});
   else{
    e.hp=1;g.facing={1,0};
    if(mode<6){
     g.equipment[0]=item(Kind::Axe);g.meleeDuration=AxeAttackDuration;
     g.swing=AxeAttackDuration-AxeImpactFrame/60.f+.035f;
    }else g.arrows.push_back({g.player,{12,0},7,45});
   }
   for(int i=0;i<steps;i++)g.update(.05f/steps,{},false);
   if(mode<4){
    check((e.hp<startHp)==!retreat,"a short ranged shot and a rushing body meet only when their paths coincide");
   }else{
    const float impact=mode<6?.035f:(start-e.radius()-.09f)/(12+charge.speed);
    const float travel=charge.speed*(type==BoarType?impact:std::min(heroContact,impact));
    check(!e.alive&&(g.hp<100)==(heroContact<impact),"only a charge reaching the hero before a fatal hit can hurt");
    check(distance(e.pos,origin-V{travel,0})<.001f,"stop a charge at the contact, including the final position of the body");
   }
  }
 }
}

// One target is about to die. Only the shot that actually reached it
// should be spent. A later one still has its range and a second target.
void overlappingAttacksTests(){
 enum class Attack { Arrow, Fire, Rain, Axe };
 Game base;
 base.enemies.clear();base.props.clear();base.forage.clear();base.ground.clear();base.shrines={};
 base.level=60;base.player={30,30};base.facing={1,0};base.learnedSpells=AllSpells;
 base.equipment[0]=item(Kind::Axe);
 for(int i=0;i<2;i++){
  auto e=base.makeEnemy(810+i,1,base.player+V{i?3.55f:1.48f,0});
  e.windup=.6f;e.attack=1;e.hp=e.maxHp=i?500:1;base.enemies.push_back(e);
 }
 for(int steps:{1,3,6,10,50})for(bool reverse:{false,true}){
  for(const auto& pair:{
   std::pair{Attack::Rain,Attack::Fire},std::pair{Attack::Rain,Attack::Arrow},
   std::pair{Attack::Fire,Attack::Arrow},std::pair{Attack::Axe,Attack::Fire},
   std::pair{Attack::Rain,Attack::Axe},std::pair{Attack::Fire,Attack::Fire}}){
   auto g=base;
   const auto& target=g.enemies.front();
   auto schedule=[&](Attack kind,float t,float amount){
    switch(kind){
    case Attack::Arrow:
     g.arrows.push_back({target.pos-V{target.radius()+.09f+12*t,0},{12,0},7,amount});
     break;
    case Attack::Fire:
     g.fireballs.push_back({target.pos-V{target.radius()+.18f+8*t,0},{8,0},7,amount,false,Spell::Fireball});
     break;
    case Attack::Rain:
     g.rain={target.pos,amount,false};
     g.advancedCooldowns[0]=spellDefinition(Spell::FireRain).cooldown-rainHitTime(0)+t;
     break;
    case Attack::Axe:
     g.meleeDuration=AxeAttackDuration;g.swing=AxeAttackDuration-AxeImpactFrame/60.f+t;
     break;
    }
   };
   const auto first=reverse?pair.second:pair.first,second=reverse?pair.first:pair.second;
   schedule(first,.013f,40);schedule(second,.037f,45);
   if(reverse&&g.fireballs.size()==2)std::reverse(g.fireballs.begin(),g.fireballs.end());
   for(int n=0;n<steps;n++)g.update(.05f/steps,{},false);
   const bool physical=first==Attack::Arrow||first==Attack::Axe;
   check(!target.alive&&g.kills==1&&!g.combatImpacts.empty()&&
         g.combatImpacts.front().type==(physical?DamageType::Physical:DamageType::Magic),
         "the first real contact gets the killing blow, including collisions during rain");
   const bool fire=second==Attack::Fire,arrow=second==Attack::Arrow;
   check(g.arrows.size()==size_t(arrow)&&g.fireballs.size()==size_t(fire)&&(!fire||g.fireballs[0].damage==45),
         "a missile arriving after a fatal hit continues past the body regardless of processing order");
   const float hp=g.enemies[1].hp;
   for(int n=0;n<6;n++)g.update(.05f,{},false);
   check((g.enemies[1].hp<hp)==(fire||arrow)&&g.arrows.empty()&&g.fireballs.empty(),
         "only a surviving projectile reaches the next target");
  }
 }
 // The wolf closes the distance faster than a sweep against its starting
 // position predicts. Both impacts can occur before that first estimate.
 for(float dt:{.05f,.01667f,.005f})for(bool fireFirst:{true,false}){
  auto g=base;g.enemies.resize(1);
  auto& wolf=g.enemies.front();wolf=g.makeEnemy(810,1,g.player+V{4,0});wolf.hp=1;
  auto reference=g;reference.update(dt,{},false);
  const float travel=wolf.pos.x-reference.enemies[0].pos.x;
  check(travel>0,"target closes the distance during projectile test");
  const float arrow=(16*dt+travel)*(fireFirst?.52f:.50f);
  const float fire=(8*dt+travel)*(fireFirst?.50f:.52f);
  const float contact=wolf.pos.x-travel*.5f;
  g.arrows.push_back({wolf.pos-V{wolf.radius()+.09f+arrow,0},{16,0},5,30});
  g.fireballs.push_back({wolf.pos-V{wolf.radius()+.18f+fire,0},{8,0},5,30});
  g.update(dt,{},false);
  check(!wolf.alive&&std::abs(wolf.pos.x-contact)<.0001f&&
        g.fireballs.empty()==fireFirst&&g.arrows.empty()!=fireFirst,
        "first contact against the actual stride wins and leaves the other shot in flight");
 }
 {
  auto g=base;g.level=1;g.xp=experienceForLevel(1)-1;g.hp=1;
  g.enemies.clear();g.equipment={};
  auto victim=g.makeEnemy(1,1,g.player+V{4,0});victim.hp=1;g.enemies.push_back(victim);
  g.arrows.push_back({victim.pos-V{victim.radius()+.09f+.008f*16,0},{16,0},5,30});
  for(V axis:{V{1,0},V{-1,0},V{0,1},V{0,-1}}){
   auto enemy=g.makeEnemy(int(g.enemies.size())+1,ObsidianSentinelType,g.player+axis*1.41f);
   enemy.windup=.0095f;g.enemies.push_back(enemy);
  }
  g.update(.01f,{},false);
  check(g.level==2&&g.dead()&&!g.allocationRequired,"defeat takes precedence over a same-step promotion");
  g.allocationRequired=true; // Older saves can have both flags.
  Attributes points{};points[int(Attribute::Vitality)]=g.attributePoints;
  check(!g.distribute(points)&&g.dead(),"a defeated hero cannot revive through attribute allocation");
 }
}
