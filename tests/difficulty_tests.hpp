#pragma once

void difficultyTests(std::ostream* report){
 Game easy(51,Difficulty::Easy),normal(51),hard(51,Difficulty::Hard);
 check(normal.difficulty==Difficulty::Normal,"new programmatic games default to Normal");
 for(int type=0;type<EnemyTypeCount;type++){
  const auto low=easy.makeEnemy(1,type,{}),base=normal.makeEnemy(1,type,{}),high=hard.makeEnemy(1,type,{});
  check(low.maxHp<base.maxHp&&high.maxHp>base.maxHp,"each species gains HP at both difficulty steps");
  for(auto channel:{DamageType::Physical,DamageType::Magic}){
   check(easy.enemyDefense(low,channel)<normal.enemyDefense(base,channel)&&
         hard.enemyDefense(high,channel)>normal.enemyDefense(base,channel),"both defenses improve for each species");
   const float hit=normal.incomingDamage(float(base.damage()),channel);
   check(easy.incomingDamage(float(base.damage()),channel)<hit&&hard.incomingDamage(float(base.damage()),channel)>hit,
         "physical and magic attacks get stronger on each difficulty");
  }
  auto a=equipmentOdds(type,Difficulty::Easy),b=equipmentOdds(type),c=equipmentOdds(type,Difficulty::Hard);
  for(int tier=1;tier<4;tier++){
   check(a.atLeast[tier]>b.atLeast[tier]&&b.atLeast[tier]>c.atLeast[tier],"each cumulative rare chance decreases");
   check(a.exact(Rarity(tier))>b.exact(Rarity(tier))&&b.exact(Rarity(tier))>c.exact(Rarity(tier)),
         "each individual rare grade also becomes less likely");
  }
  for(const auto& rule:enemyLootTable(type)){
   if(gearSlot(rule.kind)<0||itemRarity(rule.kind)==Rarity::Common)continue;
   const Item value=item(rule.kind,rule.tier);
   check(lootChance(type,value,Difficulty::Easy)>lootChance(type,value)&&
         lootChance(type,value)>lootChance(type,value,Difficulty::Hard),"each rare item has decreasing odds");
  }
 }
 for(const Game* preset:{&easy,&normal,&hard}){
  const auto mode=preset->difficulty;
  const float k=mode==Difficulty::Easy?.8f:mode==Difficulty::Hard?1.2f:1.f;
  Game g=*preset;
  g.props.clear();
  const V at=g.player,from=at+V{2,0};
  g.boulders.push_back({from,at,from,0,.2f,0,0,BoulderDamage,13});
  g.updateBoulders(.25f,at);
  check(std::abs(100-g.hp-damageAfterArmor(BoulderDamage,g.defense())*k)<.001f,"the guardian's rock scales once on landing");
  g=*preset;
  g.enemyAbilityDamage(24,DamageType::Magic,g.player,false,0,0);
  check(std::abs(100-g.hp-24*k)<.001f,"ability damage is scaled after armor");
  g.hp=100;g.enemyAbilityDamage(24,DamageType::Magic,g.player,true,0,0);
  check(g.hp==100,"roll still avoids an ability at every setting");
  g.activateField(WorldLocation::Ridge);g.player=ridge::Arrival;
  auto owl=g.makeEnemy(1,CopperOwl,g.player+V{1,0});owl.owlTarget=g.player;
  g.steerOwlStorm(owl,.01f,false);
  check(std::abs(100-g.hp-ridge::StormDamage*k)<.001f,"a tornado tick obeys difficulty");
  g=*preset;
  g.enemies.front().hp/=2;const float wounded=g.enemies.front().hp;
  g.activateField(WorldLocation::Desert);g.activateField(WorldLocation::Forest);
  check(g.enemies.front().hp==wounded,"travel does not apply HP scaling again or heal wounded enemies");
  // Exercise the real corpse path, independently of the odds helper.
  for(int type=0;type<EnemyTypeCount;type++){
   const auto realm=enemyInfo(type).realm;
   g=*preset;g.location=g.fieldLocation=realm;g.enemies={g.makeEnemy(73,type,g.player)};
   auto& foe=g.enemies.front();
   if(type==CopperOwl){foe.owlFlight=ridge::Flight::Exposed;foe.owlClock=.32f;g.ridgeLight.arena=2;}
   const auto odds=equipmentOdds(type,mode);
   check(odds.atLeast[0]<=10000&&odds.exact(Rarity::Common)>=0,"loot distribution is valid");
   std::mt19937 rng(7021+type);
   int rare=0;bool valid=true;
   constexpr int trials=12000;
   for(int n=0;n<trials;n++){
    const auto loot=rollEnemyLoot(type,rng,realm,mode);
    if(enemyBoss(type))valid&=loot[QuestLootSlot].kind==Kind::DawnShard;
    for(const auto& value:loot)if(gearSlot(value.kind)>=0){
     if(itemRarity(value)!=Rarity::Common)++rare;
     if(regionalGear(value.kind))valid&=regionalRealm(value.kind)==regionIndex(realm);
    }
   }
   const double p=odds.atLeast[1]/10000.;
   check(valid&&std::abs(rare-trials*p)<6*std::sqrt(trials*p*(1-p))+1,"sampled rare odds match the table and all quest drops stay guaranteed");
   if(report)*report<<"difficulty-loot\t"<<int(mode)<<'\t'<<type<<'\t'<<rare<<'\t'<<trials<<'\t'<<odds.atLeast[1]<<'\n';
   auto expectedRng=g.rng;
   auto predicted=rollEnemyLoot(type,expectedRng,realm,mode);
   check(!foe.highOwl(),"corpse test targets a reachable opponent");
   g.hit(foe,99999);
   check(!foe.alive&&g.rng==expectedRng,"kill rolls exactly once on the selected difficulty");
   for(int i=0;i<CorpseLootSize;i++)check(foe.loot[i].kind==predicted[i].kind,"corpse contains the selected roll");
  }
  constexpr int seeds=4000;
  std::array<int,TreasureCount> rare{},local{},veryRare{},rolls{},regionalRolls{};
  bool valid=true;
  for(unsigned seed=0;seed<seeds;seed++)for(const auto& chest:makeTreasure(seed,mode))for(auto value:chest.loot){
   if(value.empty()||specialArrow(value.kind))continue;
   if(regionalGear(value.kind)){
    valid&=regionalRealm(value.kind)==regionIndex(chest.location);
    regionalRolls[chest.id]++;
    local[chest.id]+=itemRarity(value)>=Rarity::Rare;
    veryRare[chest.id]+=itemRarity(value)>=Rarity::VeryRare;
   }else if(chest.id!=RidgeVaultChest){
    rolls[chest.id]++;
    rare[chest.id]+=itemRarity(value)>=Rarity::Rare;
   }
  }
  check(valid,"regional items respect all eleven treasure locations");
  const auto chance=mode==Difficulty::Easy?1.2:mode==Difficulty::Hard?.8:1.;
  for(int i=0;i<TreasureCount;i++){
   if(i!=RidgeVaultChest)check(rolls[i]>seeds&&std::abs(rare[i]/double(rolls[i])-.25*chance)<.018,"standard chest rarity matches difficulty");
   check(regionalRolls[i]>seeds*.72&&std::abs(local[i]/double(regionalRolls[i])-.45*chance)<.03&&std::abs(veryRare[i]/double(regionalRolls[i])-.10*chance)<.018,
         "all regional chest slots including the vault scale their two rare tiers");
   if(report)*report<<"difficulty-chest\t"<<int(mode)<<'\t'<<i<<'\t'<<rare[i]<<'\t'<<local[i]<<'\t'<<veryRare[i]<<'\t'<<seeds<<'\n';
  }
 }
}
