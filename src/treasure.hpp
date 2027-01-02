#pragma once
// Included after V and WorldLocation. Stable IDs keep loot with its realm.
constexpr int RidgeVaultChest=10,TreasureCount=11,LegacyChestSlots=3;
constexpr int RegionalChestSlot=LegacyChestSlots,AmmoChestSlot=RegionalChestSlot+1,ChestLootSize=AmmoChestSlot+1;
constexpr float ChestUseRange=2.5f,ChestRadius=.65f;
constexpr float ChestOpenTime=.8f;
inline constexpr int ForestCircleChestId=1,RedPassChestId=5;
inline constexpr int MarshFerryChestId=8,MarshMillChestId=9;
struct TreasureChest {
 int id;V pos;WorldLocation location;bool opened=false;
 std::array<Item,ChestLootSize> loot{};
 float lidTimeLeft=0; // Transient. A loaded chest resumes in its final pose.
};
inline constexpr std::array<TreasureChest,TreasureCount> TreasureLayout{{
 {0,{12,41},WorldLocation::Forest},
 {ForestCircleChestId,ForestRitualCircle,WorldLocation::Forest},
 {2,{23,43},WorldLocation::Desert},
 {3,{44,15},WorldLocation::Desert},
 {4,{17,23},WorldLocation::Volcano},
 {RedPassChestId,{58,51},WorldLocation::Volcano},
 {6,{72,75},WorldLocation::Swamp},
 {7,{60,24},WorldLocation::Swamp},
 {MarshFerryChestId,{43,94},WorldLocation::Swamp},
 {MarshMillChestId,{104,98},WorldLocation::Swamp},
 {RidgeVaultChest,ridge::Vault,WorldLocation::Ridge}
}};
inline bool nearTreasure(V p,WorldLocation location,float radius=2.4f){
 for(const auto& chest:TreasureLayout)if(chest.location==location&&distance(p,chest.pos)<radius)return true;
 return false;
}
inline Item regionalTreasure(WorldLocation location,std::mt19937& rng,Difficulty difficulty=Difficulty::Normal){
 const int region=regionIndex(location);
 if(region<0)return {};
 const int roll=std::uniform_int_distribution<int>(0,99)(rng);
 const auto rules=difficultyRules(difficulty);
 const int grade=roll<100-rules.rareChance(45)?0:roll<100-rules.rareChance(10)?1:2;
 return item(regionalKind(region,grade,std::uniform_int_distribution<int>(0,SetWidth-1)(rng)));
}
inline Item ordinaryTreasure(const TreasureChest& chest,std::mt19937& rng,Difficulty difficulty){
 constexpr Kind common[]={Kind::Sword,Kind::Bow,Kind::Armor,Kind::Shield,Kind::Boots,
  Kind::TrailFalchion,Kind::BirchBow,Kind::CopperHatchet,Kind::FlintDagger};
 constexpr Kind rare[]={Kind::Axe,Kind::Helmet,Kind::Dagger,Kind::Cloak,Kind::Amulet,
  Kind::WolfKnife,Kind::WolfCloak,Kind::BoarArmor,Kind::SilkBoots,Kind::WebCowl,
  Kind::BoneHelmet,Kind::BanditBow,Kind::BanditBoots,Kind::RootShield,Kind::GelAmulet,
  Kind::GuardianHelmet,Kind::StingDagger,Kind::ScarabHelmet,Kind::CobraBoots,
  Kind::DewSword,Kind::SunTrailSword,Kind::BasaltCleaver,Kind::GlassDagger,Kind::OasisBow,Kind::AshBow};
 const bool uncommon=std::uniform_int_distribution<int>(0,99)(rng)<difficultyRules(difficulty).rareChance(25);
 const Kind* pool=uncommon?rare:common;
 const int size=uncommon?int(std::size(rare)):int(std::size(common));
 const int start=std::uniform_int_distribution<int>(0,size-1)(rng);
 for(int offset=0;offset<size;offset++){
  const Kind kind=pool[(start+offset)%size];
  if(std::none_of(chest.loot.begin(),chest.loot.end(),[&](Item i){return i.kind==kind;}))return item(kind);
 }
 return {}; // Both pools are larger than the largest chest.
}
inline std::array<TreasureChest,TreasureCount> makeTreasure(unsigned seed,Difficulty difficulty=Difficulty::Normal){
 auto result=TreasureLayout;
 // Count never depends on rarity, ammo rolls, the order of opening or combat.
 std::mt19937 counts(seed^0x1af923d5u),equipment(seed^0x736b727au),books(seed^0xd74a1ce3u);
 std::mt19937 local(seed^0x6a61726du),ammunition(seed^0x3e84c571u);
 for(auto& chest:result){
  const int count=std::uniform_int_distribution<int>(1,ChestLootSize)(counts);
  const bool vault=chest.id==RidgeVaultChest;
  // Even a single-slot vault keeps its expedition weapon.
  const Item regional=regionalTreasure(chest.location,local,difficulty);
  const Item arrows=rollBonusAmmo(ammunition,difficulty);
  int slot=0;
  if(vault)chest.loot[slot++]=item((seed&1)?Kind::DawnBow:Kind::DawnSpear);
  if(slot<count)chest.loot[slot++]=regional;
  const int end=count-(!arrows.empty()&&slot<count?1:0);
  if(vault){
   if(slot<end)chest.loot[slot++]=item(Kind::Gold,1,87);
   if(slot<end)chest.loot[slot++]=item(Kind::RuneStone,1,3);
  }
  const int first=slot;
  for(;slot<end;++slot)chest.loot[slot]=ordinaryTreasure(chest,equipment,difficulty);
  if(!vault&&first<end&&std::uniform_int_distribution<int>(0,99)(books)<14){
   auto& value=chest.loot[end-1];
   const int roll=std::uniform_int_distribution<int>(0,99)(books);
   const int region=regionIndex(chest.location);
   const int grade=itemRarity(value)==Rarity::Common?0:roll<3+region*2?3:roll<21+region*6?2:1;
   value=item(Grimoires[grade].kind);
  }
  if(slot<count)chest.loot[slot]=arrows;
 }
 return result;
}
