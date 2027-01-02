#pragma once
#include "items.hpp"
#include "difficulty.hpp"
#include "entity_info.hpp"
#include <array>
#include <cmath>
#include <limits>
#include <optional>
#include <random>
namespace ember {
constexpr int CorpseLootSize=15;
constexpr int QuestLootSlot=4;
struct DropRule {
 Kind kind=Kind::None;int minCount=1,maxCount=1,tier=0;
 constexpr DropRule(Kind k=Kind::None,int lo=1,int hi=1,int t=0):kind(k),minCount(lo),maxCount(hi),tier(t){}
};
inline constexpr std::array FieldRealms{WorldLocation::Forest,WorldLocation::Desert,WorldLocation::Volcano,
                                         WorldLocation::Swamp,WorldLocation::Ridge};
inline constexpr const char* RegionNames[]={"Wielka Knieja","Morze Piasków","Kaldera Popiołu",
                                           "Mokradła Cichych Dzwonów","Grań Zaćmienia"};
inline constexpr int regionIndex(WorldLocation realm){
 for(int i=0;i<int(FieldRealms.size());++i)if(FieldRealms[i]==realm)return i;
 return -1;
}
// The catalogue of possible drops is larger than the fixed-size saved corpse.
constexpr int RegionalTypesPerEnemy=4;
constexpr int SpecialAmmoCount=int(AmmoTypes.size())-1;
constexpr int LootTableSize=CorpseLootSize+1+RegionalTypesPerEnemy*SetsPerRealm+SpecialAmmoCount+BookCount;
// One additional bundle at most. Use basis points so even 1% responds to difficulty.
inline constexpr int ammoOdds(const AmmoType& ammo,Difficulty difficulty){
 return difficultyRules(difficulty).rareChance(100*rarityDropChance(ammo.rarity));
}
inline Item rollBonusAmmo(std::mt19937& rng,Difficulty difficulty){
 int roll=std::uniform_int_distribution<int>(1,10000)(rng);
 for(int i=SpecialAmmoCount;i>0;--i){
  const auto& ammo=AmmoTypes[i];
  roll-=ammoOdds(ammo,difficulty);
  if(roll<=0)return item(ammo.kind,0,ammo.bundle);
 }
 return {};
}
using LootTable=std::array<DropRule,LootTableSize>;
inline const LootTable& enemyLootTable(int type){
 static constexpr std::array<DropRule,CorpseLootSize> species[]={
  {{{Kind::Gold,4,15,0},{Kind::SlimeGel,1,3,0},{Kind::Health},{Kind::Crystal,1,2,0},{Kind::Amulet},{Kind::GelAmulet},{Kind::SlimeBlade},{Kind::SlimeCowl},{Kind::SlimeRing},{Kind::EchoRing}}},
  {{{Kind::Gold,4,15,0},{Kind::WolfFur,1,2,0},{Kind::Health},{Kind::WolfKnife},{Kind::WolfCloak},{Kind::MoonBow},{Kind::WolfHood},{Kind::WolfBoots},{Kind::WolfHeartAmulet},{Kind::BirchBow}}},
  {{{Kind::Gold,4,15,0},{Kind::Dagger},{Kind::Mana},{Kind::BoneHelmet},{Kind::CryptSword},{Kind::BoneShield},{Kind::BoneArmor},{Kind::GraveBow},{Kind::BriarSword},{Kind::RivetedGreathelm},{Kind::EchoRing}}},
  {{{Kind::Gold,25,45,0},{Kind::GuardianSword},{Kind::GuardianArmor},{Kind::GuardianHelmet},{Kind::DawnShard,1,1,2},{Kind::ForestEssence,1,2,0},{Kind::RuneStone},{Kind::EchoRing},{Kind::Health,1,2,0},{Kind::Mana,1,2,0},{Kind::Crystal},{Kind::GuardianBoots},{Kind::GuardianShield},{Kind::GuardianAxe},{Kind::OathAxe}}},
  {{{Kind::Gold,4,15,0},{Kind::BoarHide},{Kind::Health},{Kind::BoarArmor},{Kind::TuskAxe},{Kind::BoarBoots},{Kind::BoarShield},{Kind::BoarHelm},{Kind::WolfHeartAmulet}}},
  {{{Kind::Gold,4,15,0},{Kind::VenomSac},{Kind::Mana},{Kind::SilkBoots},{Kind::WebCowl},{Kind::VenomRing},{Kind::SpiderDagger},{Kind::WebRobe},{Kind::NightSilkCloak},{Kind::FlintDagger}}},
  {{{Kind::Gold,4,15,0},{Kind::Dagger,1,1,1},{Kind::Health,1,2,0},{Kind::BanditBow},{Kind::BanditBoots},{Kind::Arrow,5,10,0},{Kind::BanditSword},{Kind::BanditHelm},{Kind::OutlawRing},{Kind::TrailFalchion},{Kind::BanditJack},{Kind::Spear},{Kind::NightSilkCloak}}},
  {{{Kind::Gold,4,15,0},{Kind::ForestEssence},{Kind::RuneStone},{Kind::RootShield},{Kind::GroveAmulet},{Kind::BarkHelm},{Kind::RootBoots},{Kind::GroveBow},{Kind::DewSword},{Kind::GroveBarkArmor},{Kind::BriarSpear},{Kind::IronwoodRoundshield}}},
  {{{Kind::Gold,10,24,0},{Kind::VenomSac},{Kind::Health},{Kind::Mana},{Kind::StingDagger},{Kind::ScorpionAxe},{Kind::StingShield},{Kind::AmberRing},{Kind::OasisBow},{Kind::ScorpionCarapace},{Kind::SunDagger},{Kind::OasisSpear},{Kind::SerpentAmulet}}},
  {{{Kind::Gold,8,22,0},{Kind::Crystal},{Kind::ScarabHelmet},{Kind::Arrow,5,10,0},{Kind::ScarabArmor},{Kind::DuneShield},{Kind::ScarabBoots},{Kind::ScarabAxe},{Kind::ScarabRing},{Kind::CopperHatchet},{Kind::DuneLamellar},{Kind::SunwheelShield}}},
  {{{Kind::Gold,8,20,0},{Kind::VenomSac},{Kind::Health},{Kind::CobraBoots},{Kind::VenomRing},{Kind::MirageBow},{Kind::CobraCloak},{Kind::ScaleShield},{Kind::SerpentAmulet},{Kind::SunTrailSword},{Kind::ReedBow}}},
  {{{Kind::Gold,60,110,0},{Kind::DuneBlade},{Kind::SandEssence,2,4,0},{Kind::Mana,1,3,0},{Kind::DawnShard,1,1,3},{Kind::SandRobe},{Kind::DuneShield},{Kind::SunAmulet},{Kind::MirageBow},{Kind::Health,1,3,0},{Kind::Crystal},{Kind::DuneBoots},{Kind::DuneHelmet},{Kind::DawnBow},{Kind::SunwardCuirass}}},
  {{{Kind::Gold,16,30},{Kind::Crystal},{Kind::RuneStone},{Kind::Armor,1,1,2},{Kind::Shield,1,1,2},{Kind::GuardianBoots},{Kind::AshBrigandine},{Kind::AshHookAxe},{Kind::ObsidianPlate},{Kind::ObsidianRoundshield}}},
  {{{Kind::Gold,14,28},{Kind::Crystal},{Kind::Health},{Kind::Boots,1,1,2},{Kind::Dagger,1,1,2},{Kind::SunAmulet},{Kind::GlassDagger},{Kind::SerpentAmulet}}},
  {{{Kind::Gold,18,32},{Kind::Mana,1,2},{Kind::Crystal},{Kind::Ring,1,1,2},{Kind::Cloak,1,1,2},{Kind::GuardianAxe},{Kind::AshHookAxe}}},
  {{{Kind::Gold,18,34},{Kind::Mana},{Kind::RuneStone},{Kind::Helmet,1,1,2},{Kind::Amulet,1,1,2},{Kind::EchoRing},{Kind::SpiderDagger},{Kind::Ring}}},
  {{{Kind::Gold,22,40},{Kind::Sword,1,1,2},{Kind::Armor,1,1,2},{Kind::Helmet,1,1,2},{Kind::RuneStone},{Kind::GuardianShield},{Kind::BasaltCleaver},{Kind::ObsidianPlate},{Kind::EmberSword},{Kind::BasaltSpear},{Kind::AshenVisor}}},
  {{{Kind::Gold,20,36},{Kind::Crystal,1,2},{Kind::Health},{Kind::Bow,1,1,2},{Kind::Boots,1,1,2},{Kind::DawnBow},{Kind::AshBow},{Kind::SunAmulet}}},
  {{{Kind::Gold,120,190},{Kind::GuardianAxe,1,1,2},{Kind::GuardianArmor,1,1,2},{Kind::Mana,2,3},{Kind::DawnShard,1,1,4},{Kind::RuneStone,2,4},{Kind::SunAmulet,1,1,2},{Kind::EchoRing,1,1,2},{Kind::Health,2,3},{Kind::Crystal,2,4},{Kind::DuneHelmet,1,1,2},{Kind::GuardianBoots,1,1,2},{Kind::RiftCarapace},{Kind::RiftBow},{Kind::DawnSpear}}},
  {{{Kind::Gold,5,16},{Kind::Mushroom,1,2},{Kind::ForestEssence},{Kind::Health},{Kind::GroveAmulet},{Kind::DewSword},{Kind::SporeHarness},{Kind::SporeDagger},{Kind::BarkHelm},{Kind::GroveBow}}},
  {{{Kind::Gold,10,26},{Kind::SandEssence,1,2},{Kind::Crystal},{Kind::Mana},{Kind::AmberRing},{Kind::DuneShield},{Kind::MirageSword},{Kind::SunwardHelm},{Kind::ReedBow},{Kind::OasisBow},{Kind::ScarabRing}}},
  {{{Kind::Gold,18,36},{Kind::RuneStone},{Kind::Crystal,1,2},{Kind::Health},{Kind::BasaltCleaver},{Kind::GuardianBoots},{Kind::CinderhornMail},{Kind::CinderBow},{Kind::ObsidianRoundshield},{Kind::AshBrigandine},{Kind::ObsidianPlate}}},
  {{{Kind::Gold,9,24},{Kind::SandEssence},{Kind::Health},{Kind::CobraBoots},{Kind::OasisSpear},{Kind::MirageBow},{Kind::CobraCloak},{Kind::WolfHeartAmulet}}},
  {{{Kind::Gold,14,29},{Kind::Crystal},{Kind::Mana},{Kind::GlassDagger},{Kind::SunTrailSword},{Kind::DuneLamellar},{Kind::MirageSword},{Kind::SandRobe}}},
  {{{Kind::Gold,20,42},{Kind::VenomSac},{Kind::Health},{Kind::RootShield},{Kind::CobraCloak},{Kind::BoarArmor},{Kind::GroveBarkArmor},{Kind::GroveBow}}},
  {{{Kind::Gold,18,38},{Kind::SlimeGel,1,3},{Kind::VenomRing},{Kind::Health},{Kind::SlimeBlade},{Kind::StingDagger},{Kind::SerpentAmulet}}},
  {{{Kind::Gold,26,48},{Kind::Mana,1,2},{Kind::ForestEssence},{Kind::EchoRing},{Kind::BirchBow},{Kind::WebCowl},{Kind::GroveAmulet},{Kind::GraveBow}}},
  {{{Kind::Gold,140,220},{Kind::RuneStone,2,4},{Kind::IronwoodRoundshield},{Kind::EchoRing},{Kind::DawnShard,1,1,5},{Kind::GroveAmulet},{Kind::DawnSpear},{Kind::GuardianArmor},{Kind::GraveBow},{Kind::NightSilkCloak}}},
  {{{Kind::Gold,32,55},{Kind::Crystal,1,3},{Kind::RuneStone},{Kind::Health},{Kind::TrailFalchion},{Kind::RivetedGreathelm},{Kind::BriarSpear},{Kind::BasaltSpear},{Kind::OathAxe},{Kind::GuardianShield},{Kind::EchoRing}}},
  {{{Kind::Gold,36,64},{Kind::Crystal,1,2},{Kind::Mana},{Kind::Spear},{Kind::SlimeCowl},{Kind::MoonBow},{Kind::SunwheelShield},{Kind::SunAmulet},{Kind::DawnSpear},{Kind::NightSilkCloak}}},
  {{{Kind::Gold,180,270},{Kind::Crystal,2,4},{Kind::RuneStone,2,3},{Kind::DawnBow},{Kind::DawnShard,1,1,6},{Kind::RivetedGreathelm},{Kind::SunwheelShield},{Kind::SunwardCuirass},{Kind::DawnSpear},{Kind::OathAxe},{Kind::EchoRing}}},
  {{{Kind::Gold,34,60},{Kind::Crystal,1,2},{Kind::Health},{Kind::Boots},{Kind::BriarSpear},{Kind::BasaltSpear},{Kind::MoonBow},{Kind::WolfCloak},{Kind::SunDagger},{Kind::EchoRing},{Kind::NightSilkCloak},{Kind::DawnSpear}}},
  {{{Kind::Gold,37,66},{Kind::Crystal,2,4},{Kind::RuneStone},{Kind::Mana},{Kind::Spear},{Kind::OasisSpear},{Kind::BasaltSpear},{Kind::RivetedGreathelm},{Kind::IronwoodRoundshield},{Kind::GlassDagger},{Kind::SunwardCuirass},{Kind::OathAxe}}},
 };
 static constexpr Kind types[][RegionalTypesPerEnemy]={
  {Kind::Dagger,Kind::Amulet,Kind::Boots,Kind::Ring}, // Szlam
  {Kind::Dagger,Kind::Bow,Kind::Cloak,Kind::Boots}, // Wilk
  {Kind::Sword,Kind::Helmet,Kind::Shield,Kind::Armor}, // Szkielet
  {Kind::Axe,Kind::Sword,Kind::Shield,Kind::Armor}, // Strażnik
  {Kind::Axe,Kind::Armor,Kind::Spear,Kind::Helmet}, // Dzik
  {Kind::Bow,Kind::Dagger,Kind::Boots,Kind::Ring}, // Pająk
  {Kind::Sword,Kind::Axe,Kind::Cloak,Kind::Bow}, // Rozbójnik
  {Kind::Spear,Kind::Shield,Kind::Amulet,Kind::Armor}, // Drzewiec
  {Kind::Spear,Kind::Dagger,Kind::Axe,Kind::Shield}, // Skorpion
  {Kind::Helmet,Kind::Armor,Kind::Shield,Kind::Axe}, // Skarabeusz
  {Kind::Dagger,Kind::Boots,Kind::Cloak,Kind::Amulet}, // Kobra
  {Kind::Sword,Kind::Bow,Kind::Helmet,Kind::Cloak}, // Wydma
  {Kind::Helmet,Kind::Shield,Kind::Boots,Kind::Armor}, // Pełzacz
  {Kind::Boots,Kind::Dagger,Kind::Spear,Kind::Ring}, // Salamandra
  {Kind::Dagger,Kind::Cloak,Kind::Bow,Kind::Amulet}, // Chochlik
  {Kind::Amulet,Kind::Ring,Kind::Cloak,Kind::Helmet}, // Upiór
  {Kind::Sword,Kind::Shield,Kind::Armor,Kind::Spear}, // Wojownik
  {Kind::Bow,Kind::Axe,Kind::Spear,Kind::Boots}, // Drak
  {Kind::Axe,Kind::Sword,Kind::Armor,Kind::Ring}, // Varkhor
  {Kind::Ring,Kind::Amulet,Kind::Cloak,Kind::Spear}, // Zarodnik
  {Kind::Bow,Kind::Ring,Kind::Sword,Kind::Amulet}, // Oko
  {Kind::Axe,Kind::Armor,Kind::Helmet,Kind::Sword}, // Rogacz
  {Kind::Sword,Kind::Boots,Kind::Bow,Kind::Spear}, // Szakal
  {Kind::Sword,Kind::Armor,Kind::Cloak,Kind::Ring}, // Żniwiarz
  {Kind::Spear,Kind::Shield,Kind::Boots,Kind::Armor}, // Ropucha
  {Kind::Dagger,Kind::Sword,Kind::Ring,Kind::Axe}, // Pijawka
  {Kind::Bow,Kind::Helmet,Kind::Cloak,Kind::Amulet}, // Błędnik
  {Kind::Amulet,Kind::Axe,Kind::Armor,Kind::Helmet}, // Dzwonnik
  {Kind::Boots,Kind::Axe,Kind::Spear,Kind::Helmet}, // Koziorożec
  {Kind::Cloak,Kind::Ring,Kind::Amulet,Kind::Bow}, // Ćma
  {Kind::Bow,Kind::Helmet,Kind::Amulet,Kind::Cloak}, // Sowa
  {Kind::Sword,Kind::Dagger,Kind::Cloak,Kind::Boots}, // Ryś
  {Kind::Shield,Kind::Armor,Kind::Spear,Kind::Dagger}, // Jeż
 };
 static_assert(std::size(species)==EnemyTypeCount&&std::size(types)==EnemyTypeCount);
 // One trophy, up to one piece of equipment and one bonus bundle, plus
 // every non-equipment rule (including the reserved quest fragment).
 static_assert([]{
  for(const auto& pool:species){
   int maximum=3;
   for(const auto& rule:pool)if(rule.kind!=Kind::None){
    if(isTrophy(rule.kind))return false;
    if(gearSlot(rule.kind)<0)++maximum;
   }
   if(maximum>CorpseLootSize)return false;
  }
  return true;
 }(),"Corpse rewards must fit without rerolling or duplicating trophies");
 static const auto tables=[]{
  std::array<LootTable,EnemyTypeCount> result{};
  for(int t=0;t<EnemyTypeCount;++t){
   result[t][0]=species[t][0]; // money
   result[t][1]=DropRule(EnemyTrophies[t]);
   auto next=std::copy(species[t].begin()+1,species[t].end(),result[t].begin()+2);
   for(int i=1;i<=SpecialAmmoCount;++i){
    const auto& ammo=AmmoTypes[i];
    *next++=DropRule(ammo.kind,ammo.bundle,ammo.bundle);
   }
   // A grimoire competes for the one equipment roll of its rarity.
   for(auto& book:Grimoires)if(!enemyBoss(t)||book.rarity!=Rarity::Common)*next++=DropRule(book.kind);
   const int realm=regionIndex(enemyInfo(t).realm);
   if(realm<0)continue;
   for(Kind shape:types[t]){
    const auto index=std::find(RegionalTypes.begin(),RegionalTypes.end(),shape)-RegionalTypes.begin();
    for(int grade=enemyBoss(t)?1:0;grade<SetsPerRealm;++grade)*next++=DropRule(regionalKind(realm,grade,int(index)));
   }
  }
  return result;
 }();
 return tables[std::clamp(type,0,EnemyTypeCount-1)];
}
inline bool rollDrop(int percent,std::mt19937& rng){return percent>=100||(percent>0&&std::uniform_int_distribution<int>(1,10000)(rng)<=percent*100);}

// Absolute chances per kill (out of 10,000), from any equipment through the top rarity.
// The shared roll keeps a long catalogue from giving an easy creature better rewards.
struct EquipmentOdds {
 std::array<int,4> atLeast;
 int exact(Rarity rarity)const{
  const int i=int(rarity);
  return atLeast[i]-(rarity==Rarity::ExtremelyRare?0:atLeast[i+1]);
 }
 std::optional<Rarity> rarityFor(int roll)const{
  for(int i=int(Rarity::ExtremelyRare);i>=0;--i)if(roll<atLeast[i])return Rarity(i);
  return std::nullopt;
 }
};
inline const EquipmentOdds& equipmentOdds(int type){
 struct RealmOdds{EquipmentOdds easiest,hardest,boss;};
 static constexpr RealmOdds realms[]={
  {{3000,650,100,12},{3600,1250,280,50},{6800,6800,2400,400}}, // Forest
  {}, // Mage Tower
  {{3850,1500,365,75},{4450,2250,590,150},{7700,7700,3500,700}}, // Desert
  {{4700,2450,670,175},{5300,3350,1000,295},{8600,8600,4800,1100}}, // Caldera
  {{5550,3550,1130,330},{6150,4450,1550,480},{9400,9400,6200,1600}}, // Marsh
  {{6250,4610,1650,520},{6850,4950,1850,640},{9900,9900,7500,2100}} // Ridge
 };
 static const auto byType=[](){
  std::array<EquipmentOdds,EnemyTypeCount> result{};
  std::array<float,std::size(realms)> low{},high{};
  low.fill(std::numeric_limits<float>::max());
  for(int t=0;t<EnemyTypeCount;t++)if(!enemyBoss(t)){
   const int realm=int(enemyInfo(t).realm);const float rating=encounterRating(t);
   low[realm]=std::min(low[realm],rating);high[realm]=std::max(high[realm],rating);
  }
  for(int t=0;t<EnemyTypeCount;t++){
   const int realm=int(enemyInfo(t).realm);const auto& band=realms[realm];
   if(enemyBoss(t)){result[t]=band.boss;continue;}
   const float span=high[realm]-low[realm];
   const float mix=span>0?(encounterRating(t)-low[realm])/span:0;
   for(int r=0;r<4;r++)result[t].atLeast[r]=band.easiest.atLeast[r]+int(std::lround(mix*(band.hardest.atLeast[r]-band.easiest.atLeast[r])));
  }
  return result;
 }();
 return byType[std::clamp(type,0,EnemyTypeCount-1)];
}
inline EquipmentOdds equipmentOdds(int type,Difficulty difficulty){
 auto odds=equipmentOdds(type);
 if(difficulty==Difficulty::Normal)return odds;
 auto& tiers=odds.atLeast;
 const int rare=tiers[1];
 // On a boss every equipment drop is rare or better. Preserve the proportions
 // between grades even at the Owl's 99% base chance, without saturating at 100%.
 const int adjusted=std::min(difficultyRules(difficulty).rareChance(rare),(10000+rare)/2);
 // Round down the smaller thresholds in basis points. Nearest rounding would
 // tie the wolf and forest spider at 0.18% on Hard.
 for(int i=2;i<4;i++)tiers[i]=tiers[i]*adjusted/rare;
 tiers[1]=adjusted;
 if(enemyBoss(type))tiers[0]=adjusted;
 return odds;
}
inline const DropRule* rollEquipment(int type,std::mt19937& rng,bool local=true,Difficulty difficulty=Difficulty::Normal){
 const auto rarity=equipmentOdds(type,difficulty).rarityFor(std::uniform_int_distribution<int>(0,9999)(rng));
 if(!rarity)return nullptr;
 std::array<const DropRule*,LootTableSize> candidates;
 int count=0;
 for(const auto& rule:enemyLootTable(type))
  if((local||!regionalGear(rule.kind))&&gearSlot(rule.kind)>=0&&itemRarity(rule.kind)==*rarity)candidates[count++]=&rule;
 return count?candidates[std::uniform_int_distribution<int>(0,count-1)(rng)]:nullptr;
}
inline std::array<Item,CorpseLootSize> rollEnemyLoot(int type,std::mt19937& rng,WorldLocation location,Difficulty difficulty=Difficulty::Normal){
 std::array<Item,CorpseLootSize> result{};int slot=0;const auto& table=enemyLootTable(type);
 // Summons can be defeated away from their home realm. Never import its exclusive loot.
 const auto* equipment=rollEquipment(type,rng,enemyInfo(type).realm==location,difficulty);
 const bool quest=std::any_of(table.begin(),table.end(),[](const DropRule& rule){return rule.kind==Kind::DawnShard;});
 for(const auto& rule:table){
  // The trophy always fits on page one. It costs no random roll and
  // never competes with equipment, coins or the boss's story fragment.
  if(isTrophy(rule.kind)){result[slot++]=item(rule.kind);continue;}
  if(specialArrow(rule.kind))continue;
  if(gearSlot(rule.kind)>=0){if(&rule!=equipment)continue;}
  else if(!rollDrop(supplyDropChance(rule.kind),rng))continue;
  Item value=item(rule.kind,rule.tier,std::uniform_int_distribution<int>(rule.minCount,rule.maxCount)(rng));
  if(value.kind==Kind::DawnShard){result[QuestLootSlot]=value;continue;}
  if(quest&&slot==QuestLootSlot)slot++;
  result[slot++]=value;
 }
 if(quest&&slot==QuestLootSlot)slot++;
 if(slot<CorpseLootSize)result[slot]=rollBonusAmmo(rng,difficulty);
 return result;
}
inline std::array<Item,CorpseLootSize> rollEnemyLoot(int type,std::mt19937& rng){
 return rollEnemyLoot(type,rng,enemyInfo(type).realm);
}
inline double lootChance(int type,Item value,Difficulty difficulty=Difficulty::Normal){
 if(value.kind==Kind::None)return 0;
 const auto& table=enemyLootTable(type);
 const auto match=std::find_if(table.begin(),table.end(),[&](const DropRule& r){return r.kind==value.kind&&r.tier==value.tier;});
 if(match==table.end())return 0;
 if(specialArrow(value.kind))return ammoOdds(ammoType(value.kind),difficulty)/100.0;
 if(gearSlot(value.kind)<0)return supplyDropChance(value.kind);
 const Rarity rarity=itemRarity(value.kind);
 const auto count=std::count_if(table.begin(),table.end(),[&](const DropRule& r){return gearSlot(r.kind)>=0&&itemRarity(r.kind)==rarity;});
 return equipmentOdds(type,difficulty).exact(rarity)/(100.0*count);
}
inline std::string lootHint(int type){
 std::string text="Łup: ";int count=0;
 for(const auto& r:enemyLootTable(type))if(material(r.kind)){
  if(count++)text+=" · ";
  text+=isTrophy(r.kind)?itemName(item(r.kind)):itemShortName(r.kind);
  text+=" "+std::to_string(supplyDropChance(r.kind))+"%";
  if(count==2)break;
 }
 return text;
}
}
