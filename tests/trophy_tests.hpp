#pragma once
void trophyTests(std::ostream* report){
 check(EnemyTrophies[1]==Kind::WolfFang&&EnemyTrophies[2]==Kind::BoneShard,"wolf and skeleton keep their original trophy IDs");
 for(int type=0;type<EnemyTypeCount;type++){
  const Kind kind=EnemyTrophies[type];
  const Item value=item(kind);
  const int price=itemSellValue(value);
  check(isTrophy(kind)&&trophyOwner(kind)==type&&stackable(kind)&&!isAmmo(kind)&&
        gearSlot(kind)<0&&power(value)==0&&potionSlotFor(kind)<0,"a trophy is a stackable non-consumable without stats");
  check(merchantSellable(value)&&price>0&&std::none_of(MerchantOffers.begin(),MerchantOffers.end(),
        [kind](MerchantOffer offer){return offer.kind==kind;}),"Miron only buys trophies");
  for(int other=0;other<EnemyTypeCount;other++){
   check(lootChance(other,value)==(other==type?100:0),"trophy belongs to exactly one enemy, with 100 percent probability");
   if(encounterRating(other)<encounterRating(type))
    check(itemSellValue(item(EnemyTrophies[other]))<price,"harder encounters always have a more valuable trophy");
  }
  if(report)*report<<"trophy\t"<<type<<'\t'<<enemyInfo(type).name<<'\t'<<itemName(value)<<'\t'<<encounterRating(type)<<'\t'<<price<<'\n';
  for(auto mode:{Difficulty::Easy,Difficulty::Normal,Difficulty::Hard}){
   std::mt19937 rng(481+type);
   for(auto realm:FieldRealms)for(int n=0;n<100;n++){
    const auto loot=rollEnemyLoot(type,rng,realm,mode);
    int total=0;
    for(auto drop:loot)if(isTrophy(drop.kind))total+=drop.kind==kind?drop.count:100;
    check(total==1,"native enemies and foreign DEV summons always award one trophy at every difficulty");
   }
  }
  Game g=emptyArena();g.level=20;
  for(auto& slot:g.bag)slot={};
  g.bag[0]=item(kind,0,2);
  const V p=g.player+V{1,0};
  g.enemies.push_back({70,type,p,p,1,enemyInfo(type).health});
  auto& body=g.enemies.back();
  g.hit(body,10000);g.hit(body,10000);
  while(body.dying())g.advanceEnemyDeaths(.05f);
  check(g.kills==1&&g.openCorpse(70)&&g.takeAllLoot()&&g.bagCount(kind)==3,"corpse collection adds one to the existing stack just once");
  check(!g.takeAllLoot()&&!g.use({Place::Bag,0})&&g.bagCount(kind)==3,"empty corpse cannot regenerate a trophy and using one does nothing");
  g.enterMageTower();g.towerFloor=MerchantFloor;g.player=MerchantPosition+V{-1,0};g.dawnQuest=DawnQuest::AtTower;
  const auto balance=g.goldBalance();
  check(g.sellMerchantItem({Place::Bag,0})==TradeResult::Success&&g.goldBalance()==balance+price&&g.bagCount(kind)==2,
        "Miron pays exactly the unit price for a single trophy");
  check(g.sellMerchantItem({Place::Bag,0},2)==TradeResult::Success&&g.goldBalance()==balance+3*price&&g.bagCount(kind)==0,
        "selling the remaining trophies pays the displayed stack price");
 }
}
