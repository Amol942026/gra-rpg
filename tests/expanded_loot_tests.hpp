#pragma once
void expandedLootTests(){
 static_assert(int(Kind::DawnShard)==30&&int(Kind::DuneShield)==62&&int(Kind::SlimeBlade)==63,"old save item IDs must never move");
 static_assert(int(Kind::DawnBow)==98&&int(Kind::TrailFalchion)==99&&int(Kind::AshBow)==108);
 static_assert(int(Kind::BanditJack)==109&&AdditionalArmorCount==10);
 static_assert(int(Kind::BriarSword)==119&&RealmWeaponCount==10);
 static_assert(int(Kind::Spear)==129&&int(Kind::DawnSpear)==133&&FirstProtectiveGear==134);
 static_assert(FirstRegionalGear==140&&ProtectiveGearCount==6);
 check(FirstTrophyIcon==323&&FirstSpecialArrow==320&&int(Kind::SunPrimer)==int(Kind::DawnHeart)+1&&EquipmentKindCount==297+BookCount,"trophies append after all previous equipment and ammunition IDs");
 for(int type=0;type<EnemyTypeCount;type++){
  const auto home=enemyInfo(type).realm;
  for(const auto& rule:enemyLootTable(type))if(regionalGear(rule.kind))
   check(regionalRealm(rule.kind)==regionIndex(home),"each species only awards its native regional gear");
  std::mt19937 rng(761+type);
  for(auto realm:FieldRealms)if(realm!=home)
   for(int trial=0;trial<500;trial++)for(auto value:rollEnemyLoot(type,rng,realm))
    if(!value.empty())check(!regionalGear(value.kind),"foreign summons never transfer regional loot");
 }
 for(auto offer:MerchantOffers)check(!regionalGear(offer.kind),"regional drops are absent from the merchant catalogue");
 for(int type=0;type<LegacyEnemyTypeCount;type++){
  for(int n=0;n<3;n++){
   const auto original=Kind(int(Kind::SlimeBlade)+3*type+n);
   check(lootChance(type,item(original))>0,"each original expansion item still drops from its native beast");
  }
 }
 for(int k=int(Kind::SlimeBlade);k<FirstSpecialArrow;k++){
  Kind kind=Kind(k);int owner=-1;for(int type=0;type<EnemyTypeCount;type++)for(const auto& rule:enemyLootTable(type))if(rule.kind==kind)owner=type;
  check(owner>=0,"new item has a real source beast");unsigned seed=0;bool found=false;
  for(;seed<20000&&!found;seed++){std::mt19937 rng(seed);auto loot=rollEnemyLoot(owner,rng);for(const auto& value:loot)found|=value.kind==kind;}
  check(found,"new item is attainable through its source creature");
  Game g=emptyArena();g.location=enemyInfo(owner).realm;g.level=20;g.rng.seed(seed-1);V p=g.player+V{.5f,0};g.enemies.push_back({910,owner,p,p,1,enemyInfo(owner).health});g.hit(g.enemies.back(),10000);
  auto& corpse=g.enemies.back();int slot=-1;for(int n=0;n<CorpseLootSize;n++)if(corpse.loot[n].kind==kind)slot=n;
  check(!corpse.alive&&slot>=0,"actual enemy death generates the selected new gear");auto before=corpse.loot;
  while(corpse.dying())g.advanceEnemyDeaths(.05f);
  if(owner==CopperOwl)g.player=corpse.pos+V{.5f,0}; // The owl can land several tiles away.
  check(g.openCorpse(910),"new gear is reachable through real corpse looting");g.closeCorpse();g.openCorpse(910);
  bool same=true;for(int n=0;n<CorpseLootSize;n++)same&=before[n].kind==corpse.loot[n].kind&&before[n].count==corpse.loot[n].count;
  check(same,"reopening a corpse cannot reroll new equipment");
  check(g.transfer({Place::Corpse,slot,910},{Place::Bag,10})&&g.bag[10].kind==kind,"new drop transfers from the corpse into the backpack");
  int defense=g.defense()-power(g.equipment[3]);
  check(g.transfer({Place::Bag,10},{Place::Equip,gearSlot(kind)})&&g.equipment[gearSlot(kind)].kind==kind,"looted item equips into its actual slot");
  if(additionalArmor(kind))
   check(gearSlot(kind)==3&&!stackable(kind)&&g.defense()==defense+power(item(kind)),
         "each newly looted armor contributes its full armor value when worn");
  check(itemSellValue(item(kind))>0,"new gear can be valued and sold using the existing economy");
 }
 int common=0,rare=0;
 for(int id=int(Kind::TrailFalchion);id<=int(Kind::AshBow);id++){
  Kind kind=Kind(id);
  check(gearSlot(kind)==0&&!stackable(kind),"all ten additions are single weapons for the weapon slot");
  common+=itemRarity(kind)==Rarity::Common;
  rare+=itemRarity(kind)==Rarity::Rare;
  check(std::count_if(MerchantOffers.begin(),MerchantOffers.end(),[&](const auto& offer){return offer.kind==kind;})==1,
        "each new weapon is available exactly once in Miron's catalogue");
 }
 check(common==4&&rare==6,"the new weapons preserve the chest rarity ceiling");
 constexpr int armorSources[]={6,SporekinType,7,9,8,11,12,CinderhornType,16,18};
 constexpr int armorRarities[]={0,1,2,0,1,3,0,1,2,3};
 for(int i=0;i<AdditionalArmorCount;i++){
  Kind kind=Kind(FirstAdditionalArmor+i);
  check(int(itemRarity(kind))==armorRarities[i]&&lootChance(armorSources[i],item(kind))>0,"new armor has its documented enemy and rarity");
 }
 constexpr int weaponSources[]={2,SporekinType,3,10,DuneEyeType,8,12,CinderhornType,16,18};
 constexpr int weaponRarities[]={0,1,3,0,2,1,0,1,2,3};
 for(int i=0;i<RealmWeaponCount;i++){
  Kind kind=Kind(FirstRealmWeapon+i);
  check(gearSlot(kind)==0&&!stackable(kind),"each realm weapon fits the weapon slot");
  check(int(itemRarity(kind))==weaponRarities[i]&&lootChance(weaponSources[i],item(kind))>0,"realm weapon has its documented enemy and rarity");
 }
}
