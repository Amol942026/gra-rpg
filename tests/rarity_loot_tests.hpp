#pragma once
void rarityLootTests(){
 std::array<bool,ItemKindCount> reachable{};std::array<int,4> rarityCounts{};std::array<bool,EquipSize> slots{};
 const int expected[]={60,15,4,1};
 for(int k=1;k<ItemKindCount;k++){
  Kind kind=static_cast<Kind>(k);Item value=item(kind);
  check(!itemName(value).empty()&&std::string(rarityName(itemRarity(value))).size()>0,"every item has a readable name and one of the four rarity labels");
  if(kind==Kind::DawnHeart)check(supplyDropChance(kind)==0,"a complete DEV heart is excluded from all drops");
  else if(gearSlot(kind)<0)check(supplyDropChance(kind)==(kind==Kind::DawnShard||isTrophy(kind)?100:expected[int(itemRarity(value))]),"trophies and story drops are certain while supplies retain their rates");
  check(itemRarity(item(kind,3))==itemRarity(value),"equipment upgrade tier cannot change rarity");
  rarityCounts[int(itemRarity(value))]++;
 }
 for(int type=0;type<EnemyTypeCount;type++){
  const auto& rules=enemyLootTable(type);std::array<bool,ItemKindCount> seen{};
  for(const auto& rule:rules)if(rule.kind!=Kind::None){
   int k=int(rule.kind);check(!seen[k],"a species table contains each possible item only once");seen[k]=reachable[k]=true;
   const double chance=lootChance(type,item(rule.kind,rule.tier));
   check(chance>0&&chance<=100,"every entry in the species pool is attainable");
   check((rule.kind==Kind::DawnShard||isTrophy(rule.kind))?chance==100:chance<100,"only story fragments and trophies are guaranteed");
   check(rule.minCount>0&&rule.minCount<=rule.maxCount,"all loot quantity ranges are valid");
  }
 }
 for(int k=int(Kind::WolfKnife);k<FirstSpecialArrow;k++){
  Kind kind=static_cast<Kind>(k);Game g=emptyArena();g.bag[10]=item(kind);int slot=gearSlot(kind);slots[slot]=true;
  check(reachable[k],"every new thematic item can drop from an existing beast or boss");
  check(!gearDescription(kind).empty(),"every new item has its own thematic description");
  int before=total(g);check(g.transfer({Place::Bag,10},{Place::Equip,slot})&&g.equipment[slot].kind==kind&&total(g)==before,"new gear equips in its real slot without losing the previous item");
  if(slot==0){
   g.skillRanks={1,1,1};g.mana=100;
   check(g.bindWeapon({Place::Equip,0},6)&&g.weaponWheel[6].kind==kind,"every new weapon can be added to the weapon wheel");
   check(g.selectWeapon(0)&&g.selectWeapon(6)&&g.equipment[0].kind==kind,"weapon shortcuts select the actual named item after a swap");
   if(archetype(kind)==Kind::Bow){
    int arrows=g.ammoCount();check(g.skillWeaponMatches(Skill::PiercingArrow)&&!g.skillWeaponMatches(Skill::StrongCut),"thematic bows enable piercing arrows and block strong cuts");
    check(g.preparePiercingArrow()&&g.beginBow({1,0}),"new bows can arm the piercing skill and draw the string");
    g.bowDrawTime=BowDrawDuration;check(g.releaseBow()&&g.ammoCount()==arrows-1&&g.mana==80&&g.arrows.back().piercing,"new bow releases a real piercing arrow with exact ammo and mana costs");
    check(g.arrows.back().damage>14,"every new bow deals more damage than the starter sword");
   }else if(archetype(kind)==Kind::Sword){
    check(g.skillWeaponMatches(Skill::StrongCut)&&!g.skillWeaponMatches(Skill::PiercingArrow),"thematic swords enable strong cuts and block piercing arrows");
    check(g.strongCut()&&g.mana==90&&g.empoweredPose(),"new sword executes and animates strong cut for ten mana");
   }else check(g.attack(),"new daggers and axes still swing as real melee weapons");
  }
 }
 for(bool available:slots)check(available,"new loot covers all six equipment slots");
 check(!reachable[int(Kind::DawnHeart)],"no species can award a complete heart");
 for(int count:rarityCounts)check(count>0,"the item catalogue contains every rarity");
 std::mt19937 rng(90210);bool coinsMissing=false,trophyOnly=false;
 for(int n=0;n<3000;n++){
  auto loot=rollEnemyLoot(0,rng);bool gold=false;int items=0;
  for(const auto& value:loot){gold|=value.kind==Kind::Gold;items+=!value.empty();}
  coinsMissing|=!gold;trophyOnly|=items==1&&loot[0].kind==Kind::SlimePearl;
 }
 check(coinsMissing&&trophyOnly,"the trophy remains even when every optional roll misses");
 for(int boss:{StoneGuardianType,DesertBossType,VolcanoBossType,BellKeeper})for(int n=0;n<200;n++){
  auto loot=rollEnemyLoot(boss,rng);int shards=0;for(const auto& value:loot)shards+=value.kind==Kind::DawnShard;
  check(shards==1&&loot[QuestLootSlot].kind==Kind::DawnShard,"each boss always leaves exactly one fragment independently of all random rewards");
 }
}
