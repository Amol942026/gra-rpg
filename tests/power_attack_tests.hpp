#pragma once
void powerAttackTests(){
 auto setup=[](Kind kind){
  Game g=emptyArena();g.props.clear();g.enemies.clear();g.equipment[0]=item(kind);
  g.attributes={};return g;
 };
 auto enemy=[](Game& g,int id,V at){
  const V p=g.player+at;
  g.enemies.push_back({id,2,p,p,500,500});
  g.enemies.back().windup=4;
 };
 auto advance=[](Game& g,int frames){for(int i=0;i<frames;i++)g.update(1.f/60,{},false);};
 auto checkRecovery=[](Game action){
  const float seconds=action.attackCd;
  check(seconds>0&&action.attackCooldownFraction()==1,"the attack tile fills on release");
  for(int n=0;n<16;n++)action.update(seconds/32,{},false);
  check(std::abs(action.attackCooldownFraction()-.5f)<.001f,"half of the original attack lock fills half a tile");
  for(int n=0;n<17;n++)action.update(seconds/32,{},false);
  check(action.attackCd==0&&action.attackCooldownFraction()==0,"the tile clears when the attack unlocks");
 };
 for(Kind kind:{Kind::Sword,Kind::Axe,Kind::Dagger,Kind::Spear}){
  auto g=setup(kind);
  const auto style=powerStyle(kind);const auto& profile=powerAttack(style);
  auto quick=g;
  check(quick.attack({1,0}),"a fresh weapon can tap before measuring its cadence");
  checkRecovery(quick);
  const float cycle=PowerHoldTime+profile.cooldown/powerAttackRate(style);
  const float work=quick.attackCd*profile.multiplier*(profile.second>0?2:1);
  check(work>=cycle*.95f&&work<=cycle*1.10f,"a full charge pays for its windup without outclassing repeated taps");
  enemy(g,1,{1.55f,0});enemy(g,2,{1.56f,1.25f});enemy(g,3,{-1.55f,0});
  check(g.beginMeleeHold({1,0})&&g.swing==0,"mouse press holds a melee attack without damage");
  advance(g,36);
  check(g.powerHoldFraction()==1&&g.enemies[0].hp==500,"holding saturates the meter without auto-attacking");
  check(g.releaseMeleeHold({1,0})&&!g.releaseMeleeHold({1,0})&&g.activePowerMelee()==style,
        "one release commits the matching weapon power attack");
  check(!g.sounds.empty()&&g.sounds.back().cue==Cue(int(Cue::PowerSword)+int(style)),"power attacks have separate weapon audio events");
  checkRecovery(g);
  const float rate=powerAttackRate(style);
  advance(g,int(profile.contact*60/rate)-2);
  check(g.enemies[0].hp==500,"damage waits for the first visual contact");
  advance(g,4);const float hp=g.enemies[0].hp;
  check(hp<500&&g.enemies[2].hp==500,"forward contact damages its target without hitting behind the player");
  advance(g,20);
  check(style==PowerStyle::Dagger?g.enemies[0].hp<hp:g.enemies[0].hp==hp,
        "only the double dagger strike can hit on the second contact");
  if(kind==Kind::Sword||kind==Kind::Axe){
   const float expected=kind==Kind::Sword?.32f:.74f/1.4f;
   check(std::abs(profile.duration/rate-expected)<.001f&&g.swing==0&&g.attackCd<.06f,
         "the attack completes its strike and recovery on the weapon's release clock");
  }
 }
 auto g=setup(Kind::Spear);
 enemy(g,1,{.82f,0});enemy(g,2,{1.79f,0});enemy(g,3,{2.77f,0});
 g.beginMeleeHold({1,0});advance(g,34);g.releaseMeleeHold({1,0});advance(g,18);
 check(g.enemies[0].hp<500&&g.enemies[1].hp<500&&g.enemies[2].hp==500,"charged spear reaches two lined-up enemies within the rendered tip");
 g=setup(Kind::Sword);enemy(g,1,{1.5f,0});
 check(g.beginMeleeHold({1,0})&&g.releaseMeleeHold({1,0})&&g.activePowerMelee()==PowerStyle::Count&&g.enemies[0].hp<500,
       "a quick tap still uses the original sword attack");
 g=setup(Kind::Sword);
 enemy(g,1,{2.10f,0});enemy(g,2,{2.42f,0});enemy(g,3,{-1.05f,0});
 g.beginMeleeHold({-1,0});advance(g,34);g.releaseMeleeHold({1,0});advance(g,10);
 check(g.enemies[0].hp<500&&g.enemies[1].hp==500&&g.enemies[2].hp==500,
       "charged sword uses release aim, keeps its inner reach and misses both the old outer edge and a close rear target");
 for(V direction:{V{1,0},V{-1,-1},V{0,1},V{1,-1}}){
  g=setup(Kind::Axe);
  const V axis=normalized(direction),side{-axis.y,axis.x};
  g.props.push_back({g.player+axis*(propRadius(0)+.29f),0,1});
  enemy(g,1,axis*-1.12f);enemy(g,2,axis*.165f+side*1.12f);
  check(g.walkable(g.player)&&g.enemyPositionClear(g.enemies[0].pos,g.enemies[0].radius())&&
        g.enemyPositionClear(g.enemies[1].pos,g.enemies[1].radius()),"an axe can strike a tree with enemies in front and behind");
  check(g.beginMeleeHold(axis),"begin a power chop next to the trunk");
  advance(g,34);check(g.releaseMeleeHold(axis),"direct the power chop into the trunk");
  advance(g,15);
  check(g.enemies[0].hp==500&&g.enemies[1].hp<500,"a blocked chop still clips a forward target but cannot splash backwards");
 }
 g=setup(Kind::Axe);g.beginMeleeHold({1,0});advance(g,34);g.startRoll({0,1});
 check(!g.holdingMelee()&&!g.releaseMeleeHold({1,0}),"rolling clears pending charge");
 g=setup(Kind::Dagger);g.beginMeleeHold({1,0});advance(g,34);
 g.bag[10]=item(Kind::Sword);g.transfer({Place::Bag,10},{Place::Equip,0});
 check(!g.holdingMelee()&&!g.releaseMeleeHold({1,0}),"changing weapon clears pending charge");
 g=setup(Kind::Bow);g.bag[10]=item(Kind::Arrow,0,9);
 const int ammo=g.ammoCount();g.beginBow({1,0});advance(g,int(std::lround(BowNockDuration*60)));
 check(g.powerHoldFraction()<.00001f,"drawing an arrow from the quiver does not charge a power shot");
 advance(g,34);
 const float normal=g.arrowDamage(g.bowCharge());
 check(g.releaseBow(true)&&g.arrows.size()==1&&g.arrows[0].power&&g.arrows[0].damage>normal&&g.ammoCount()==ammo-1&&
       g.activePowerVisual()==PowerStyle::Bow&&g.sounds.back().cue==Cue::PowerBow,"charged bow fires one enhanced arrow and spends one");
 checkRecovery(g);
 auto quickBow=setup(Kind::Bow);quickBow.bag[10]=item(Kind::Arrow);
 check(quickBow.beginBow({1,0}),"draw a quick shot");
 quickBow.bowDrawTime=BowMinDrawTime;
 check(quickBow.releaseBow()&&!quickBow.lastBowPower,"fire a quick shot");
 checkRecovery(quickBow);
 auto cut=setup(Kind::Sword);cut.skillRanks[int(Skill::StrongCut)]=1;
 check(cut.strongCut({1,0}),"start a strong cut");
 checkRecovery(cut);
 for(auto ammoType:AmmoTypes){
  auto bow=setup(Kind::Bow);
  bow.bag[5]=item(ammoType.kind,0,4);
  for(int step=0;step<3;step++){
   auto shot=bow;
   check(shot.beginBow({1,0}),"draw the selected ammunition");
   shot.bowDrawTime=PowerHoldTime+(BowDrawDuration-PowerHoldTime)*(.5f*step);
   const float base=shot.arrowDamage(shot.bowCharge(),ammoType.kind);
   check(shot.releaseBow(true)&&shot.ammoCount()==3&&shot.arrows.size()==1&&
         shot.arrows[0].ammunition==ammoType.kind&&shot.arrows[0].power&&
         std::abs(shot.arrows[0].damage-base*(1.45f+.225f*step))<.001f,
         "each arrow earns a gradual bonus between the power threshold and full draw");
  }
 }
 for(int hz:{25,50,100,225})for(Kind kind:{Kind::Sword,Kind::Axe,Kind::Dagger,Kind::Spear,Kind::Bow}){
  const bool bow=kind==Kind::Bow;
  auto held=setup(kind);
  check(bow?held.beginBow({1,0}):held.beginMeleeHold({1,0}),"start charge");
  const int steps=std::lround((PowerHoldTime+(bow?BowNockDuration:0))*hz);
  for(int n=1;n<steps;n++)held.update(1.f/hz,{},false);
  auto early=held;
  auto release=[bow](Game& state){return bow?state.releaseBow(true):state.releaseMeleeHold({1,0});};
  check(early.powerHoldFraction()<1&&release(early)&&early.activePowerVisual()==PowerStyle::Count,
        "one tick short still gives an ordinary attack");
  held.update(1.f/hz,{},false);
  check(held.powerHoldFraction()==1&&release(held)&&held.activePowerVisual()==powerStyle(kind),
        "releasing on the threshold activates the charged attack");
 }
 for(int hz:{50,100,225}){
  auto tap=setup(Kind::Bow);
  check(tap.beginBow({1,0})&&tap.releaseBow(),"queue a tap before nocking");
  const int steps=std::lround((BowNockDuration+BowMinDrawTime)*hz);
  for(int n=1;n<steps;n++)tap.update(1.f/hz,{},false);
  check(tap.arrows.empty()&&tap.ammoCount()==20,"tap waits for minimum draw");
  tap.update(1.f/hz,{},false);
  check(tap.arrows.size()==1&&!tap.arrows.front().power&&tap.ammoCount()==19,"tap fires once at minimum draw");
 }
 for(int hz:{160,320}){
  auto shot=setup(Kind::Bow);
  shot.beginBow({1,0});
  for(int n=0;n<2*hz;n++)shot.update(1.f/hz,{},false);
  check(shot.bowCharge()==1&&shot.releaseBow(true)&&shot.arrows.size()==1,"full charge after two seconds");
  const auto& arrow=shot.arrows.front();
  const int steps=std::lround(arrow.remaining*hz/length(arrow.velocity));
  for(int n=1;n<steps;n++)shot.updateArrows(1.f/hz);
  check(shot.arrows.size()==1,"charged shot stays in flight until the end of its range");
  shot.updateArrows(1.f/hz);
  check(shot.arrows.empty(),"charged shot expires on reaching its range");
 }
}
