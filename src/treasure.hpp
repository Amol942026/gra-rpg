#pragma once
// Included after V and WorldLocation. Stable IDs keep loot with its realm.
constexpr int RidgeVaultChest=10,TreasureCount=11,LegacyChestSlots=3;
constexpr int RegionalChestSlot=LegacyChestSlots,AmmoChestSlot=RegionalChestSlot+1,ChestLootSize=AmmoChestSlot+1;
constexpr float ChestUseRange=2.5f,ChestRadius=.65f;
constexpr float ChestOpenTime=.8f;
inline constexpr int ForestCircleChestId=1;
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
 {5,{55,52},WorldLocation::Volcano},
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
inline std::array<TreasureChest,TreasureCount> makeTreasure(unsigned seed,Difficulty difficulty=Difficulty::Normal){
 auto result=TreasureLayout;
 // Separate stream: opening a chest never changes combat, enemy loot or plants.
 std::mt19937 random(seed^0x736b727au);
 constexpr Kind common[]={Kind::Sword,Kind::Bow,Kind::Armor,Kind::Shield,Kind::Boots,
  Kind::TrailFalchion,Kind::BirchBow,Kind::CopperHatchet,Kind::FlintDagger};
 constexpr Kind rare[]={Kind::Axe,Kind::Helmet,Kind::Dagger,Kind::Cloak,Kind::Amulet,
  Kind::WolfKnife,Kind::WolfCloak,Kind::BoarArmor,Kind::SilkBoots,Kind::WebCowl,
  Kind::BoneHelmet,Kind::BanditBow,Kind::BanditBoots,Kind::RootShield,Kind::GelAmulet,
  Kind::GuardianHelmet,Kind::StingDagger,Kind::ScarabHelmet,Kind::CobraBoots,
  Kind::DewSword,Kind::SunTrailSword,Kind::BasaltCleaver,Kind::GlassDagger,Kind::OasisBow,Kind::AshBow};
 for(auto& chest:result)for(int slot=0;slot<LegacyChestSlots;slot++){
  bool uncommon=std::uniform_int_distribution<int>(0,99)(random)<difficultyRules(difficulty).rareChance(25);
  const Kind* pool=uncommon?rare:common;int size=uncommon?int(std::size(rare)):int(std::size(common));
  int start=std::uniform_int_distribution<int>(0,size-1)(random);
  for(int step=0;step<size;step++){
   Kind kind=pool[(start+step)%size];bool duplicate=false;
   for(int previous=0;previous<slot;previous++)duplicate|=chest.loot[previous].kind==kind;
   if(!duplicate){chest.loot[slot]=item(kind);break;}
  }
 }
 // The cartographers' sealed cache gives one expedition weapon and two supplies.
 auto& cache=result[RidgeVaultChest];
 cache.loot={item((seed&1)?Kind::DawnBow:Kind::DawnSpear),item(Kind::Gold,1,87),item(Kind::RuneStone,1,3)};
 // Preserve the original three rewards, including the cartographers' cache.
 std::mt19937 local(seed^0x6a61726du);
 std::mt19937 ammunition(seed^0x3e84c571u);
 for(auto& chest:result){
  chest.loot[RegionalChestSlot]=regionalTreasure(chest.location,local,difficulty);
  chest.loot[AmmoChestSlot]=rollBonusAmmo(ammunition,difficulty);
 }
 return result;
}
