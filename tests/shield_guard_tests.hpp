#pragma once

// Start with an actual AI cast. Change the guard while the same shot is in
// flight to distinguish a block on impact from protection at launch time.
void projectileGuardTests(){
 for(int type:{FireImpType,AshWraithType,SandCobraType}){
  auto shot=type==SandCobraType?enemyAbilityArena(type):volcanoArena(type);
  shot.equipment[2]=item(Kind::Shield);
  const auto flying=[](const Game& arena){return !arena.cinders.empty()||std::any_of(arena.venomGlobs.begin(),arena.venomGlobs.end(),[](const auto& shot){return !shot.spent;});};
  for(int n=0;n<120&&!flying(shot);n++)shot.update(1.f/60,{},false);
  check(flying(shot)&&shot.hp==100&&shieldDurability(shot.equipment[2])==10,"enemy launches a real shot before guard is raised");
  for(int fps:{30,60,120}){
   auto resolve=[&](Game& arena){
    for(int n=0;n<fps&&flying(arena);n++)arena.update(1.f/fps,{},false);
    check(!flying(arena),"the first impact spends the whole fan damage while missed projectiles continue");
   };
   Game arena=shot;
   check(arena.holdShield({-1,0})&&arena.guarding(),"shield can be raised in flight");
   resolve(arena);
   check(arena.hp==100&&arena.hurt==0&&shieldDurability(arena.equipment[2])==9,
         "blocking a live caster costs one durability without HP loss or a second hit from the burst");
   arena=shot;
   arena.holdShield({-1,0});arena.update(1.f/fps,{},false);arena.shieldHeld=false;
   resolve(arena);
   check(arena.hp<100&&shieldDurability(arena.equipment[2])==10,"releasing before impact takes damage without wear");
   arena=shot;
   arena.equipment[2].shieldWear=9;arena.holdShield({-1,0});
   resolve(arena);
   check(arena.hp==100&&arena.equipment[2].empty()&&!arena.guarding(),"the last block absorbs the whole shot before breaking");
  }
 }
 auto boss=guardianArena();
 boss.equipment[2]=item(Kind::Shield);boss.holdShield({-1,0});
 for(int n=0;n<180&&boss.hp==100;n++)boss.update(1.f/60,{},false);
 check(boss.knockedBack()&&boss.hp<100&&shieldDurability(boss.equipment[2])==10,
       "the guardian's boulder bypasses guard and does not wear the shield");
}

void shieldGuardTests(){
 projectileGuardTests();
 Game g;
 g.enemies.clear();g.props.clear();g.ground.clear();g.player={15,15};
 check(!g.holdShield({1,0})&&!g.guarding(),"shield in backpack does not block");
 check(g.quickTransfer({Place::Bag,2}),"starter shield equips through the normal transfer");
 g.takeMonsterDamage(5,g.player);
 check(g.hp==95&&shieldDurability(g.equipment[2])==10,"wear only starts on an active block");
 check(g.holdShield({0,1}),"raise equipped shield");
 for(int i=0;i<60;i++)g.update(1.f/60,{1,0},true,true);
 check(g.guarding()&&g.facing.y>.99f&&g.swing==0&&!g.animation.sprinting&&g.animation.shieldRaise==1,
       "guard keeps combat aim during movement and prevents attacks and sprint");
 g.enemyAbilityDamage(20,DamageType::Magic,g.player,true,.01f,0);
 g.takeMonsterDamage(0,g.player);
 check(shieldDurability(g.equipment[2])==10,"neither holding, dodging nor zero damage spends a block");
 for(int type=0;type<EnemyTypeCount;type++){
  const bool boss=type==StoneGuardianType||type==11||type==VolcanoBossType||type==BellKeeper||type==CopperOwl;
  g.equipment[2]=item(Kind::Shield);
  g.hp=100;g.hurt=0;
  g.takeMonsterDamage(7,g.player,.25f,{1,0},enemyInfo(type).attackType,enemyAttackSource(type));
  check(g.hp==(boss?93:100)&&g.equipment[2].shieldWear==(boss?0:1)&&((g.hurt>0)==boss),
        "only non-boss hits are deflected across all realms");
 }
 int variants[4]={};
 for(int n=1;n<int(Kind::Count);n++){
  Kind kind=Kind(n);
  if(gearSlot(kind)!=2||isGrimoire(kind)){check(!shieldCapacity(kind),"other gear has no block pool");continue;}
  const int rank=int(itemRarity(kind)),limit=10*(rank+1);
  ++variants[rank];g.hp=100;g.equipment[2]=item(kind,2);g.holdShield({-1,0});
  check(shieldDurability(g.equipment[2])==limit,"shield capacity follows rarity, independent of tier");
  for(int i=1;i<=limit;i++){
   g.takeMonsterDamage(1000,g.player);
   check(g.hp==100&&shieldDurability(g.equipment[2])==limit-i&&g.equipment[2].empty()==(i==limit),
         "each shield blocks the final lethal hit before breaking");
  }
  g.takeMonsterDamage(5,g.player);
  check(!g.guarding()&&g.hp==95,"next hit passes through even in the same frame");
 }
 for(int count:variants)check(count>0,"all four shield rarities exercised");
 g.equipment[2]=item(Kind::Shield);g.bag[2]=item(Kind::Shield);
 g.holdShield({1,0});g.takeMonsterDamage(1,g.player);
 check(g.quickTransfer({Place::Bag,2})&&g.bag[2].shieldWear==1&&!g.equipment[2].shieldWear&&!g.guarding(),
       "two identical shields keep separate wear on swap");
 check(g.drop({Place::Bag,2},g.player)&&g.transfer({Place::Ground,g.ground.back().id},{Place::Bag,2})&&
       g.bag[2].shieldWear==1,"drop and pickup preserve wear");
 for(auto weapon:{Kind::Sword,Kind::Axe,Kind::Dagger,Kind::Spear,Kind::Bow}){
  g.equipment[0]=item(weapon);g.holdShield({1,0});
  check(g.guarding()&&!g.beginMeleeHold({1,0})&&!g.beginBow({1,0})&&!g.attack()&&!g.spell(),
        "all weapon families support guard without simultaneous offensive actions");
  g.resetShieldGuard();
 }
 for(int fps:{30,60,120}){
  auto boar=boarArena();
  boar.equipment[2]=item(Kind::Shield);boar.holdShield({1,0});
  for(int i=0;i<fps*3/2;i++)boar.update(1.f/fps,{},false);
  check(boar.hp==100&&boar.equipment[2].shieldWear==1,"one block per swept charge at varying frame rates");
 }
 for(int type:{9,10,16,17}){
  auto arena=enemyAbilityArena(type);
  arena.equipment[2]=item(Kind::Shield);arena.holdShield({-1,0});
  arena.update(.05f,{},false);
  for(int i=0;i<300&&arena.enemies[0].abilityBusy();i++)arena.update(.01f,{},false);
  check(arena.hp==100&&arena.equipment[2].shieldWear==(type==17?3:1),
        "wave, venom, cleave and three separate breath hits charge once per contact");
 }
 for(int type:{FireImpType,AshWraithType}){
  auto arena=volcanoArena(type);
  arena.equipment[2]=item(Kind::Shield);arena.holdShield({-1,0});
  arena.launchCinder(arena.enemies[0]);arena.enemies.clear();arena.updateVolcanoAttacks(1.6f,arena.player,false,0);
  check(arena.hp==100&&arena.equipment[2].shieldWear==1&&arena.cinders.empty(),
        "an ordinary projectile remains blockable after its owner disappears");
 }
 for(int type:{EclipseMoth,ShardHedgehog,BellKeeper}){
  auto arena=emptyArena();
  arena.location=enemyInfo(type).realm;
  arena.player=type==BellKeeper?marsh::Guardian:ridge::Arena;
  check(arena.clearEnemySegment(arena.player,arena.player+V{2.1f,0},.05f),"special attack fixture has clear terrain");
  arena.equipment[2]=item(Kind::Shield);arena.holdShield({1,0});
  auto caster=arena.makeEnemy(705,type,arena.player+V{2.1f,0});
  caster.keeperRootsCd=5;caster.abilityCd=0;
  check(arena.prepareEnemyAbility(caster,.01f,true,2.1f),"prepare pollen, shard or bell attack");
  for(int frame=0;frame<180&&caster.abilityBusy();frame++){
   arena.updateVenomGlobs(.02f,arena.player,false,0);
   arena.advanceEnemyAbility(caster,.02f,caster.pos,arena.player,false,0);
  }
  check(type==BellKeeper?arena.hp<100&&arena.equipment[2].shieldWear==0:
                         arena.hp==100&&arena.equipment[2].shieldWear==1,
        "pollen and shard fan blocked, keeper bell bypasses the same guard as the scarab wave");
 }
 {
  auto arena=volcanoArena();arena.equipment[2]=item(Kind::Shield);arena.holdShield({1,0});
  arena.enemies[0].eruptionCd=0;
  for(int i=0;i<26;i++)arena.update(.05f,{},false);
  check(arena.hp<100&&!arena.equipment[2].shieldWear,"boss eruption bypasses guard and costs no durability");
 }
 {
  auto arena=emptyArena();arena.equipment[2]=item(Kind::Shield);arena.holdShield({1,0});
  auto owl=arena.makeEnemy(12,CopperOwl,arena.player+V{3,0});
  owl.owlFlight=ridge::Flight::Storm;owl.owlTarget=arena.player;
  arena.updateRidgeOwl(owl,.01f,false);
  check(arena.hp<100&&!arena.equipment[2].shieldWear,"owl storm bypasses guard and costs no durability");
 }
}
