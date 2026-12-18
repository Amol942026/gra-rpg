#pragma once

void fieldReturnSaveTests(){
 Game hub(182);hub.enterMageTower();hub.dawnQuest=DawnQuest::AtTower;
 hub.collectedFragments=4;hub.bossDead=hub.desertBossDead=hub.volcanoBossDead=hub.marshBossDead=true;
 hub.player=MagePosition+V{-1.4f,0};
 auto resume=[](const Game& g){return saves::decode(saves::encode({g})).game;};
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
  const float windup=e.windup,cooldown=e.attack;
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
