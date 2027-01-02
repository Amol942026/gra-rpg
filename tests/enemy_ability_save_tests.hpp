#pragma once
#include "enemy_ability_fixture.hpp"
void enemyAbilitySaveTests(){
 // Long-lived fans must survive an interrupted expedition, even when
 // siblings already connected and can no longer damage the same hero.
 for(int type:{SandCobraType,ShardHedgehog}){
  const bool ice=type==ShardHedgehog;
  saves::Snapshot active;auto& g=active.game;
  g=enemyAbilityArena(type);g.shrines={};
  if(ice)g.ridgeLight={true,true,true};
  const V origin=ice?V{103,28}:V{36,34};
  g.enemies={g.makeEnemy(1220,type,origin)};auto& e=g.enemies.front();
  g.player=origin+V{11.5f,0};
  check(g.walkable(g.player)&&g.walkable(origin),"both ends of the long test lane are on land");
  e.abilityDirection={1,0};e.abilityCasts=3;e.abilityAge=enemyAbilityProfile(type).windup+.06f;e.abilityMask=1;
  g.launchFan(e,e.pos,ice);
  auto& shots=ice?g.shardBolts:g.venomGlobs;
  check(shots.size()==(ice?5:3),"each released ray has a live projectile");
  if(ice){
   auto old=active;old.game.enemies.front().abilityMask=0;old.game.shardBolts.clear();
   const auto before=saves::decode(envelope(old,71));
   check(before.game.shardBolts.size()==5&&before.game.enemies.front().abilityMask==1,
         "v71 mid-volley upgrades once with the five rays in flight");
   roundtrip(before);
  }
  e.endAbility();
  const float speed=ice?ShardSpeed:VenomSpeed;
  g.updateVenomGlobs(8.f/speed,g.player,false,0);
  check(shots.size()==(ice?5:3)&&distance(shots.front().pos,origin)>7,"misses travel past the former limit");
  roundtrip(active);
  const float before=g.hp;
  g.updateVenomGlobs(4.f/speed,g.player,false,0);
  check(g.hp<before&&g.explosions.size()==1&&g.explosions.front().fanBurst==(ice?2:1)&&
        shots.size()==(ice?4:2)&&std::all_of(shots.begin(),shots.end(),[](const auto& b){return b.spent;}),
        "one hit per fan with a visible burst and surviving side missiles");
  roundtrip(active);
  const float after=g.hp;
  g.player=shots.back().pos;
  g.updateVenomGlobs(.025f,g.player,false,0);
  check(g.hp==after&&g.explosions.size()==2,"a spent ray still bursts on contact without stacking damage");
 }
 // Check each clock on its own species. Flight fields, for example,
 // exist only in the owl's record on disk.
 for(int type:{BoarType,StoneGuardianType,VolcanoBossType,CopperOwl}){
  saves::Snapshot active;auto& g=active.game;
  g=enemyAbilityArena(type);g.shrines={};
  if(g.inRidge()){g.ridgeLight={true,true,true};g.player={115.1f,28};}
  const V at=g.inRidge()?V{111,28}:g.enemies.front().pos;
  g.enemies={g.makeEnemy(1220,type,at)};
  g.update(1.f/115,{},false);
  auto now=saves::decode(saves::encode(active));
  auto prior=saves::decode(envelope(active,64));
  auto verify=[&](double Enemy::* member){
   const auto clock=g.enemies.front().*member;
   check(clock>0&&clock!=float(clock)&&now.game.enemies.front().*member==clock&&
         prior.game.enemies.front().*member==float(clock),
         "special movement and boss clocks keep their original precision in both formats");
  };
  if(type==BoarType)verify(&Enemy::boarChargeCd);
  else if(type==StoneGuardianType)verify(&Enemy::boulderCd);
  else if(type==VolcanoBossType)verify(&Enemy::eruptionCd);
  else{verify(&Enemy::owlCooldown);verify(&Enemy::owlStormCd);}
 }
 // Save after a partial frame. Rounding just one recovery timer can
 // swap a regular swing with a simultaneous special after loading.
 // Also keep the older 0.9 s recovery: the third punch then starts
 // before the roots are ready and delays them until its recovery ends.
 for(bool simultaneous:{true,false}){
  saves::Snapshot active;auto& g=active.game;
  g=enemyAbilityArena(BellKeeper,1.6f);g.shrines={};
  g.player=marsh::Guardian+normalized(V{92,52}-marsh::Guardian)*1.6f;
  auto& boss=g.enemies.front();
  boss.attack=simultaneous?double(MarshRootsFirstDelay)-2*enemyInfo(BellKeeper).cooldown:.9;
  boss.abilityCd=6.;
  g.attributes[int(Attribute::Vitality)]=40;g.hp=g.maxHp();
  g.update(1.f/115,{},false);
  auto now=saves::decode(saves::encode(active));
  auto prior=saves::decode(envelope(active,64));
  const auto& exact=now.game.enemies.front();
  const auto& old=prior.game.enemies.front();
  check(exact.attack==boss.attack&&exact.abilityCd==boss.abilityCd&&exact.keeperRootsCd==boss.keeperRootsCd,
        "an active fight retains all three overlapping cooldowns exactly");
  check(old.attack==float(boss.attack)&&old.abilityCd==float(boss.abilityCd)&&old.keeperRootsCd==float(boss.keeperRootsCd),
        "version 64 reads the original four-byte enemy clocks");
  for(int frame=1;frame<625;frame++){
   g.update(1.f/115,{},false);now.game.update(1.f/115,{},false);prior.game.update(1.f/115,{},false);
  }
  if(!simultaneous){
   check(!boss.keeperRootsCasting&&!old.keeperRootsCasting&&boss.attack>0&&old.attack>0&&
         saves::encode(active)==saves::encode(now),"a punch in progress delays roots across save formats");
   for(int frame=625;frame<765;frame++){
    g.update(1.f/115,{},false);now.game.update(1.f/115,{},false);prior.game.update(1.f/115,{},false);
   }
  }
  check(boss.keeperRootsCasting&&exact.keeperRootsCasting&&old.keeperRootsCasting&&saves::encode(active)==saves::encode(now),
        "the keeper binds on schedule after reloading the current or previous format");
 }
 {
  saves::Snapshot breath;breath.game=enemyAbilityArena(EmberDrakeType);
  for(int i=0;i<337;i++)breath.game.update(1.f/240,{},false);
  auto& drake=breath.game.enemies.front();
  check(drake.abilityMask==3&&drake.abilityAgeCarry!=0,"save between the second and third breath pulses");
  auto previous=saves::decode(envelope(breath,63));
  const auto& old=previous.game.enemies.front();
  check(old.abilityMask==3&&old.abilityAge==drake.abilityAge&&old.abilityAgeCarry==0,
        "an older save preserves pending attacks without adding clock error");
  auto loaded=saves::decode(saves::encode(breath));
  check(loaded.game.enemies.front().abilityAgeCarry==drake.abilityAgeCarry,"restore the cast clock down to the last fraction");
  for(int i=0;i<70;i++){
   breath.game.update(1.f/240,{},false);
   loaded.game.update(1.f/240,{},false);
   previous.game.update(1.f/240,{},false);
  }
  check(saves::encode(loaded)==saves::encode(breath)&&drake.abilityMask==7&&previous.game.hp==breath.game.hp,
        "reload resolves the last pulse once, also when upgrading a save");
  drake.abilityAgeCarry=.01f;
  rejects([&]{saves::encode(breath);},"reject a forged fractional attack clock");
 }
 check(saves::CurrentVersion>=11,"special-attack clocks and projectiles retain their version 11 fields with explicit legacy support");
 for(int type:{9,10,16,17}){
  const auto spec=enemyAbilityProfile(type);
  for(float elapsed:{.2f,spec.windup+.05f,spec.windup+spec.active+.12f}){
   saves::Snapshot original;original.game=enemyAbilityArena(type);for(int frame=0;frame<int(std::round(elapsed*100));frame++)original.game.update(.01f,{},false);
   check(original.game.enemies[0].abilityBusy(),"save fixture contains a real windup, active hit or recovery");roundtrip(original);auto restored=saves::decode(saves::encode(original));
   for(int frame=0;frame<240;frame++){original.game.update(1.f/120,{},false);restored.game.update(1.f/120,{},false);}
   check(saves::encode(original)==saves::encode(restored),"saving and resuming mid-special preserves exact phase, damage, projectiles and RNG");
  }
 }
 saves::Snapshot flying;flying.game=enemyAbilityArena(10);while(flying.game.venomGlobs.empty())flying.game.update(.01f,{},false);
 check(flying.game.venomGlobs.size()==3,"save fixture contains the actual three-glob venom fan");roundtrip(flying);
 auto bad=flying;bad.game.venomGlobs[0].velocity={90,0};rejects([&]{saves::encode(bad);},"overspeed venom projectile rejected");
 bad=flying;bad.game.venomGlobs[0].owner=987654;rejects([&]{saves::encode(bad);},"ownerless venom projectile rejected");
 bad=flying;bad.game.enemies[0].abilityAge=99;rejects([&]{saves::encode(bad);},"oversized ability clock rejected");
 bad=flying;bad.game.enemies[0].abilityMask=2;rejects([&]{saves::encode(bad);},"impossible single-hit event mask rejected");
 bad=flying;bad.game.enemies[0].alive=false;rejects([&]{saves::encode(bad);},"dead caster cannot retain an active saved ability");
 saves::Snapshot legacy;legacy.game=enemyAbilityArena(10);legacy.game.enemies[0].abilityCd=2;
 saves::Archive payload(false,{},10);payload(legacy);saves::Archive envelope(false);std::string magic="EMBERFALL-SAVE";int version=10;size_t size=payload.bytes.size();uint64_t hash=saves::checksum(payload.bytes);envelope(magic,version,size,hash);auto upgraded=saves::decode(envelope.bytes+payload.bytes);
 check(upgraded.game.enemies[0].abilityAge==-1&&upgraded.game.enemies[0].abilityCd==3&&upgraded.game.venomGlobs.empty(),"v10 format defaults new specials to a safe idle state without altering enemies or loot");roundtrip(upgraded);
 auto real=saves::read("art/volcano/layout/fixtures/revision-3-v10.efs");check(std::all_of(real.game.enemies.begin(),real.game.enemies.end(),[](const Enemy& e){return e.abilityAge<0&&e.abilityCasts==0;}),"real previous-release v10 save loads all four new special attacks without an invented active cast");
 saves::Snapshot dialogue;dialogue.game=Game{};dialogue.game.enterMageTower();dialogue.game.collectedFragments=3;dialogue.game.dawnQuest=DawnQuest::AtTower;dialogue.tower.beginTalk(true,3,true,true,false);dialogue.tower.line=1;roundtrip(dialogue);
 check(saves::decode(saves::encode(dialogue)).tower.missingDesertShard,"v11 also retains contextual dialogue flags while combat is paused");
}
