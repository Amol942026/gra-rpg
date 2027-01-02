#pragma once
#include "items.hpp"
#include <cstdint>
#include <algorithm>
namespace ember {
inline constexpr std::int64_t GoldLimit=999999999;
inline constexpr int MerchantArrowCapacity=20;
inline bool merchantSellable(Item value){
 return !value.empty()&&value.kind>Kind::None&&value.kind<Kind::Count&&!dawnArtifact(value.kind);
}
// Use the same encounter strength as gear drops, including bosses. The rank
// term keeps even similarly rated enemies distinct when prices round to gold.
inline int trophyPrice(int type){
 static const auto prices=[]{
  std::array<float,EnemyTypeCount> rating{};
  std::array<int,EnemyTypeCount> price{};
  for(int t=0;t<EnemyTypeCount;++t)rating[t]=encounterRating(t);
  for(int t=0;t<EnemyTypeCount;++t){
   const auto weaker=std::count_if(rating.begin(),rating.end(),[&](float v){return v<rating[t];});
   price[t]=3+int(weaker)+int(rating[t]/22.f);
  }
  return price;
 }();
 return type>=0&&type<EnemyTypeCount?prices[type]:0;
}
// Values are per unit; stack size never changes a unit's price.
inline int itemSellValue(Item value){
 if(value.empty()||value.kind<=Kind::None||value.kind>=Kind::Count||dawnArtifact(value.kind))return 0;
 if(isTrophy(value.kind))return trophyPrice(trophyOwner(value.kind));
 if(value.kind==Kind::Gold||value.kind==Kind::Arrow)return 1;
 int slot=gearSlot(value.kind),base=0;
 if(isGrimoire(value.kind))base=35+bookMana(value.kind)/2+value.tier*12;
 else if(slot>=0){constexpr int gearBase[]={40,30,35,55,25,45};base=gearBase[slot]+std::max(0,power(value))*4;}
 else switch(value.kind){
  case Kind::Health:base=12;break;case Kind::Mana:base=14;break;case Kind::Mushroom:base=3;break;
  case Kind::Crystal:base=20;break;case Kind::WolfFur:base=6;break;case Kind::BoarHide:base=9;break;
  case Kind::VenomSac:base=12;break;case Kind::SlimeGel:base=4;break;case Kind::ForestEssence:base=16;break;
  case Kind::RuneStone:base=24;break;case Kind::SandEssence:base=30;break;default:base=1;break;
 }
 constexpr int multiplier[]={1,2,4,8};
 return base*multiplier[int(itemRarity(value))];
}
inline std::int64_t itemStackValue(Item value){return std::int64_t(itemSellValue(value))*std::max(0,value.count);}
// Every three steps are a completed expedition. Each step replaces equipment
// in place, keeping the shop page and the prices used by transactions in sync.
struct MerchantOffer {
 Kind kind;
 int tier=0;
 int first=18; Kind improved=Kind::None;
 int second=18; Kind master=Kind::None;
 int third=18; Kind relic=Kind::None;
 Item at(int rank)const{
  if(relic!=Kind::None&&rank>=third)return item(relic);
  if(master!=Kind::None&&rank>=second)return item(master);
  if(improved!=Kind::None&&rank>=first)return item(improved);
  return item(kind,tier);
 }
};
inline constexpr std::array<MerchantOffer,25> MerchantOffers{{
 {Kind::Health},{Kind::Mana},{Kind::Arrow},
 {Kind::Sword,1,5,Kind::CryptSword,14,Kind::DuneBlade},
 {Kind::Bow,1,7,Kind::GraveBow,15,Kind::DawnBow},
 {Kind::Armor,1,1,Kind::BoarArmor,8,Kind::GuardianArmor},
 {Kind::Helmet,1,6,Kind::BoarHelm,15,Kind::AshenVisor},
 {Kind::Shield,1,2,Kind::RootShield,13,Kind::ObsidianRoundshield},
 {Kind::Boots,1,4,Kind::CobraBoots,11,Kind::DuneBoots},
 {Kind::WolfCloak,0,6,Kind::GroveBarkArmor,12,Kind::NightSilkCloak},
 {Kind::GelAmulet,0,5,Kind::GroveAmulet,13,Kind::SerpentAmulet},
 {Kind::BanditBow,0,7,Kind::MoonBow,12,Kind::GroveBow},
 {Kind::TrailFalchion,0,8,Kind::GuardianSword},
 {Kind::BirchBow,0,9,Kind::MirageBow},
 {Kind::CopperHatchet,0,2,Kind::ScarabAxe,14,Kind::GuardianAxe},
 {Kind::FlintDagger,0,3,Kind::StingDagger,11,Kind::SunDagger},
 {Kind::DewSword,0,10,Kind::MirageSword},
 {Kind::SunTrailSword,0,11,Kind::EmberSword},
 {Kind::BasaltCleaver,0,14,Kind::OathAxe},
 {Kind::GlassDagger},
 {Kind::OasisBow,0,10,Kind::CinderBow},
 {Kind::AshBow,0,17,Kind::RiftBow},
 {Kind::Spear,0,3,Kind::BriarSpear,9,Kind::BasaltSpear},
 {Kind::SlimeRing,0,16,Kind::EchoRing},
 {Kind::SunPrimer,0,5,Kind::GroveCodex,9,Kind::LunarAtlas,14,Kind::EclipseTome}
}};
inline int itemBuyPrice(Item value){return itemSellValue(value)*2;}
enum class TradeResult {Success,Unavailable,InvalidItem,InvalidQuantity,NotEnoughGold,NoSpace,GoldLimit,Protected,OutOfStock};
inline const char* tradeMessage(TradeResult result){switch(result){
 case TradeResult::Success:return "Transakcja zakończona.";
 case TradeResult::Unavailable:return "Podejdź do Mirona na 3. piętrze wieży.";
 case TradeResult::InvalidItem:return "Wybierz przedmiot z plecaka lub ekwipunku.";
 case TradeResult::InvalidQuantity:return "Wybierz prawidłową liczbę sztuk.";
 case TradeResult::NotEnoughGold:return "Nie masz wystarczająco dużo złota.";
 case TradeResult::NoSpace:return "Zwolnij miejsce w plecaku lub pasującym stosie.";
 case TradeResult::GoldLimit:return "Nie możesz pomieścić więcej złota.";
 case TradeResult::OutOfStock:return "Miron ma za mało strzał na tę sprzedaż.";
 case TradeResult::Protected:return "Fragment Serca Świtu nie jest na sprzedaż.";
 }return "";
}
}
