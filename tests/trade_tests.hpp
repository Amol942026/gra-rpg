#pragma once
void tradeTests(){
 auto trader=[](){Game g;g.enterMageTower();g.towerFloor=MerchantFloor;g.dawnQuest=DawnQuest::AtTower;g.player=MerchantPosition+V{-1,0};return g;};
 auto same=[](const auto& a,const auto& b){for(size_t i=0;i<a.size();i++)if(a[i].kind!=b[i].kind||a[i].tier!=b[i].tier||a[i].count!=b[i].count)return false;return true;};
 Game g=trader();
 {
  auto pack=trader();
  pack.bag.assign(InitialBagSlots,item(Kind::Sword));
  pack.gold=150;pack.bag[27]=item(Kind::Gold,0,49);
  check(pack.nextBagPrice()==200&&pack.buyBagUpgrade(30)==TradeResult::NotEnoughGold&&
        pack.gold==150&&pack.bag[27].count==49&&pack.bag.size()==30,"insufficient funds leave full pack intact");
  pack.bag[27].count=65;
  check(pack.buyBagUpgrade(30)==TradeResult::Success&&pack.gold==0&&pack.bag[27].count==15&&
        pack.bagCount(Kind::Sword)==29&&pack.bag.size()==35,"wallet and purse pay for five permanent slots");
  pack.gold=1500;
  check(pack.buyBagUpgrade(30)==TradeResult::InvalidItem&&pack.gold==1500,"stale quote cannot purchase another row");
  check(pack.nextBagPrice()==500&&pack.buyBagUpgrade(35)==TradeResult::Success&&pack.nextBagPrice()==1000&&
        pack.buyBagUpgrade(40)==TradeResult::Success&&pack.bag.size()==45&&pack.goldBalance()==15,"all three prices and rows");
  check(!pack.nextBagPrice()&&pack.buyBagUpgrade(45)!=TradeResult::Success&&pack.bag.size()==45,"no fourth row");
  pack=trader();pack.developerSession=true;pack.gold=10000;
  pack.bag.resize(DeveloperBagLimit);
  for(int n=0;n<3;n++)check(pack.nextBagPrice()==BagUpgradePrices[n]&&pack.buyBagUpgrade(400+5*n)==TradeResult::Success,"DEV buys the same row at the same price");
  check(!pack.nextBagPrice()&&pack.bag.size()==415&&pack.gold==8300,"DEV fourth upgrade not available");
  pack=trader();pack.gold=10000;
  pack.developerSession=false;pack.towerFloor=0;
  check(pack.buyBagUpgrade(30)==TradeResult::Unavailable&&pack.gold==10000,"only Miron can expand the pack");
 }
 // Verify the exact offer used by the shop and transaction, on both axes.
 for(int cleared=0;cleared<=5;cleared++)for(int d=0;d<3;d++){
  g.collectedFragments=cleared;g.difficulty=Difficulty(d);
  std::array<bool,ItemKindCount> seen{};
  int grade=0,strength=0;
  auto totals=[&](int rank){
   int r=0,p=0;
   for(const auto& line:MerchantOffers){
    Item v=line.at(rank);r+=int(itemRarity(v));p+=power(v);
   }
   return std::pair{r,p};
  };
  for(int i=0;i<int(MerchantOffers.size());++i){
   const Item v=g.merchantOfferItem(i);
   check(!v.empty()&&!seen[int(v.kind)]&&merchantSellable(v)&&!regionalGear(v.kind)&&!isTrophy(v.kind),
         "Miron offers distinct goods without exclusive drops or story items");
   seen[int(v.kind)]=true;grade+=int(itemRarity(v));strength+=power(v);
   if(i<3)check(v.kind==MerchantOffers[i].kind,"basic supplies never leave the first three slots");
   else check(gearSlot(v.kind)==gearSlot(MerchantOffers[i].kind),"gear replacements keep their equipment slot");
   g.gold=100000;std::fill(g.bag.begin(),g.bag.end(),Item{});g.merchantArrows=MerchantArrowCapacity;
   check(g.buyMerchantItem(i)==TradeResult::Success&&g.gold==100000-itemBuyPrice(v)&&
         g.bag[0].kind==v.kind&&g.bag[0].tier==v.tier,"posted price, delivered item and equipment tier agree");
  }
  for(int step:{1,3})if(step==1?d>0:cleared>0){
   auto [r,p]=totals(3*cleared+d-step);
   check(grade>r&&strength>p,"stock gets rarer and stronger with every map and each difficulty step");
  }
 }
 g=trader();
 for(int cash:{1,1000}){
  auto full=trader();
  std::fill(full.bag.begin(),full.bag.end(),item(Kind::Helmet));
  const int price=itemBuyPrice(g.merchantOfferItem(0));
  full.gold=cash;full.bag[1]=item(Kind::Gold,0,price);full.bag[9]=item(Kind::Gold,0,price+1);
  const auto money=full.goldBalance();
  check(full.buyMerchantItem(0)==TradeResult::Success&&full.gold==cash&&full.goldBalance()==money-price&&
        full.bag[1].kind==Kind::Health&&full.bag[9].count==price+1,
        "a full bag can pay with a complete pile even when the wallet covers part or all of the cost");
  full.gold=1000;full.bag[1]=item(Kind::Helmet);full.bag[5]=item(Kind::Gold,0,price-1);
  full.bag[12]=item(Kind::Gold,0,3);
  check(full.buyMerchantItem(0)==TradeResult::Success&&full.gold==1000-(price-3)&&
        full.bag[12].kind==Kind::Health&&full.bag[5].count==price-1,
        "only the smallest sufficient pile moves when a slot is needed");
 }
 for(bool reverse:{false,true}){
  auto full=trader();
  std::fill(full.bag.begin(),full.bag.end(),item(Kind::Helmet));
  full.gold=itemBuyPrice(g.merchantOfferItem(0))-1;
  full.bag[0]=item(Kind::Gold,0,99);full.bag[20]=item(Kind::Gold);
  if(reverse)std::swap(full.bag[0],full.bag[20]);
  check(full.buyMerchantItem(0)==TradeResult::Success&&full.gold==0&&full.goldBalance()==99&&
        full.bagCount(Kind::Health)==1&&full.bag[reverse?0:20].kind==Kind::Health,
        "after paying from the wallet a single coin frees a slot regardless of bag order");
 }
 check(g.merchantReachable()&&g.walkable(g.player),"merchant has a walkable approach on the alchemy floor");
 check(!g.walkable(MerchantPosition),"trader and stall have physical collision");
 int traderIndex=-1;for(int i=0;i<int(towerFurnishings(MerchantFloor).size());i++)if(towerFurnishings(MerchantFloor)[i].type==MerchantObjectType)traderIndex=i;
 check(traderIndex>=0&&g.towerObjectReachable(traderIndex),"merchant is an interactive tower object");
 check(Game{}.goldBalance()==0,"new character receives no unrequested starting gold");
 check(itemSellValue(item(Kind::Gold))==1&&itemSellValue(item(Kind::Arrow))==1,"currency and arrows have one-gold unit value");
 check(itemSellValue({})==0&&itemSellValue(item(Kind::DawnShard))==0&&!merchantSellable(item(Kind::DawnShard)),"story shards cannot be exchanged for money");
 for(int kind=1;kind<ItemKindCount;kind++){
  Item value=item(Kind(kind),0,1);
  check(itemSellValue(value)>0||dawnArtifact(value.kind),"every ordinary item has a positive merchant value");
  if(dawnArtifact(value.kind))continue;
  check(itemSellValue(item(value.kind,0,7))==itemSellValue(value)&&itemStackValue(item(value.kind,0,7))==7LL*itemSellValue(value),"unit value is independent of stack size");
  if(gearSlot(value.kind)>=0)check(itemSellValue(item(value.kind,1))>itemSellValue(value),"upgraded equipment is worth more than its ordinary form");
  g=trader();g.bag[10]=value;auto before=g.goldBalance();
  check(g.sellMerchantItem({Place::Bag,10})==TradeResult::Success&&g.bag[10].empty()&&g.goldBalance()==before+itemSellValue(value)-(value.kind==Kind::Gold?1:0),"merchant buys each equipment and monster material kind at its displayed value");
 }
 for(int index=0;index<int(MerchantOffers.size());index++){
  g=trader();std::fill(g.bag.begin(),g.bag.end(),Item{});g.gold=100000;Item offered=g.merchantOfferItem(index);auto money=g.goldBalance();
  check(g.buyMerchantItem(index)==TradeResult::Success&&g.bagCount(offered.kind)==1&&g.goldBalance()==money-itemBuyPrice(offered),"each stocked item can be bought for its quoted price");
  check(itemBuyPrice(offered)>itemSellValue(offered),"buying and immediately reselling cannot create gold");
  auto spent=g.goldBalance();check(g.sellMerchantItem({Place::Bag,0})==TradeResult::Success&&g.goldBalance()<money&&g.goldBalance()==spent+itemSellValue(offered),"round trip through the merchant conserves inventory and loses only the trading margin");
  if(offered.tier>0)check(power(offered)>power(item(offered.kind)),"stock upgrades improve equipment over the starting item");
 }
 g=trader();g.bag[10]=item(Kind::CobraScale,0,12);
 check(g.sellMerchantItem({Place::Bag,10},4)==TradeResult::Success&&g.bag[10].count==8&&g.gold==4*itemSellValue(item(Kind::CobraScale)),"partial cobra-scale sale preserves the remainder and pays exact unit value");
 check(g.sellMerchantItem({Place::Bag,10},8)==TradeResult::Success&&g.bag[10].empty(),"whole-stack sale clears only the sold slot");
 auto beforeGold=g.gold;check(g.sellMerchantItem({Place::Bag,10})==TradeResult::InvalidItem&&g.gold==beforeGold,"repeated sale of an empty slot cannot duplicate gold");
 g=trader();g.bag[10]=item(Kind::DawnShard,3);auto old=g.bag;
 check(g.sellMerchantItem({Place::Bag,10})==TradeResult::Protected&&same(g.bag,old)&&g.gold==0,"quest fragment remains protected after selection");
 g=trader();auto worn=g.equipment[0];g.weaponWheel[0]={worn.kind,worn.tier};
 check(g.sellMerchantItem({Place::Equip,0})==TradeResult::Success&&g.equipment[0].empty()&&g.gold==itemSellValue(worn),"worn equipment can be sold and its stats are removed");
 check(g.weaponSource(0).place==Place::None,"selling a bound weapon cannot leave a usable ghost wheel entry");
 g=trader();std::fill(g.bag.begin(),g.bag.end(),Item{});g.gold=10;g.bag[0]=item(Kind::Gold,0,30);
 check(g.goldBalance()==40&&g.buyMerchantItem(0)==TradeResult::Success&&g.goldBalance()==16&&g.gold==0&&g.bagCount(Kind::Gold)==16&&g.bagCount(Kind::Health)==1,"buying pays from wallet and then existing coin stacks");
 g=trader();std::fill(g.bag.begin(),g.bag.end(),Item{});for(auto& value:g.bag)value=item(Kind::Crystal,0,99);g.bag[0]=item(Kind::Gold,0,itemBuyPrice(g.merchantOfferItem(0)));
 check(g.buyMerchantItem(0)==TradeResult::Success&&g.bag[0].kind==Kind::Health,"spending an entire coin stack can free the slot needed by a purchased item");
 g=trader();std::fill(g.bag.begin(),g.bag.end(),Item{});g.gold=10000;g.bag[0]=item(Kind::Health,0,98);
 check(g.buyMerchantItem(0,3)==TradeResult::Success&&g.bag[0].count==99&&g.bag[1].kind==Kind::Health&&g.bag[1].count==2,"purchased potions fill the old stack and spill into a new slot without exceeding 99");
 g=trader();g.bag[10]=item(Kind::Gold,0,20);auto balance=g.goldBalance();
 check(g.sellMerchantItem({Place::Bag,10},20)==TradeResult::Success&&g.goldBalance()==balance&&g.bag[10].empty(),"exchanging bag coins for wallet gold does not create extra currency");
 g=trader();g.gold=0;old=g.bag;
 check(g.buyMerchantItem(0)==TradeResult::NotEnoughGold&&same(old,g.bag)&&g.gold==0,"insufficient gold leaves all inventory and currency unchanged");
 g=trader();for(auto& value:g.bag)value=item(Kind::Health,0,99);g.gold=10000;old=g.bag;beforeGold=g.gold;
 check(g.buyMerchantItem(0)==TradeResult::NoSpace&&same(old,g.bag)&&g.gold==beforeGold,"full bag and full matching stacks cannot consume gold");
 for(int quantity:{0,-1,100}){
  check(g.buyMerchantItem(0,quantity)==TradeResult::InvalidQuantity&&same(old,g.bag)&&g.gold==beforeGold,"invalid purchase quantity leaves state untouched");
  check(g.sellMerchantItem({Place::Bag,0},quantity)==TradeResult::InvalidQuantity&&same(old,g.bag)&&g.gold==beforeGold,"invalid sale quantity leaves state untouched");
 }
 check(g.buyMerchantItem(-1)==TradeResult::InvalidItem&&g.buyMerchantItem(999)==TradeResult::InvalidItem,"invalid stock indexes are rejected");
 check(g.buyMerchantItem(3,2)==TradeResult::InvalidQuantity,"nonstackable equipment cannot be bought as a stack");
 for(Place place:{Place::None,Place::Ground,Place::Corpse,Place::Forage})check(g.sellMerchantItem({place,0})==TradeResult::InvalidItem,"remote loot cannot be sold directly without collecting it");
 g=trader();g.gold=GoldLimit;g.bag[10]=item(Kind::WolfFang);old=g.bag;
 check(g.sellMerchantItem({Place::Bag,10})==TradeResult::GoldLimit&&same(old,g.bag)&&g.gold==GoldLimit,"wallet limit cannot destroy the item or overflow the gold balance");
 for(int state=0;state<6;state++){
  g=trader();g.gold=1000;old=g.bag;auto gear=g.equipment;
  if(state==0)g.location=WorldLocation::Forest;if(state==1)g.towerFloor=0;if(state==2)g.player=MerchantPosition+V{-TowerUseRange-.5f,0};
  if(state==3)g.hp=0;if(state==4)g.allocationRequired=true;if(state==5)g.dawnQuest=DawnQuest::Returning;
  check(g.buyMerchantItem(0)==TradeResult::Unavailable&&g.sellMerchantItem({Place::Bag,0})==TradeResult::Unavailable&&same(old,g.bag)&&same(gear,g.equipment)&&g.gold==1000,"wrong location, distance, death and locked story states cannot trade");
 }
 g=trader();g.gold=10000;std::fill(g.bag.begin(),g.bag.end(),Item{});beforeGold=g.gold;
 check(g.merchantArrows==20&&g.buyMerchantItem(2,21)==TradeResult::OutOfStock&&g.gold==beforeGold&&g.bagCount(Kind::Arrow)==0,"arrow shop rejects quantities above its total stock atomically");
 check(g.buyMerchantItem(2,7)==TradeResult::Success&&g.merchantArrows==13&&g.bagCount(Kind::Arrow)==7,"partial arrow purchase decrements the shared stock");
 for(int n=0;n<13;n++)check(g.buyMerchantItem(2)==TradeResult::Success,"single purchases consume the same finite arrow stock");
 old=g.bag;beforeGold=g.gold;
 check(g.merchantArrows==0&&g.buyMerchantItem(2)==TradeResult::OutOfStock&&same(old,g.bag)&&g.gold==beforeGold,"twenty arrows exhaust stock across separate transactions");
 check(g.sellMerchantItem({Place::Bag,0},5)==TradeResult::Success&&g.merchantArrows==0,"selling arrows cannot replenish the one-off store supply");
 g.enterMageTower();g.towerFloor=MerchantFloor;g.player=MerchantPosition+V{-1,0};
 check(g.merchantArrows==0&&g.buyMerchantItem(2)==TradeResult::OutOfStock,"closing and reopening the store or travelling cannot restock arrows");
 Enemy forestBoss{13,3,g.player,g.player,1,1};g.hit(forestBoss,1000);check(g.merchantArrows==0,"first boss does not refill the arrow supply");
 g.activateField(WorldLocation::Desert);auto* dune=g.findEnemy(DesertBossId);g.hit(*dune,10000);
 check(g.desertBossDead&&g.merchantArrows==20,"actual death of the second boss restores a fresh stock of twenty arrows");
 g.merchantArrows=3;Enemy duplicate{9999,DesertBossType,g.player,g.player,1,1};g.hit(duplicate,1000);
 check(g.merchantArrows==3,"repeated death notifications cannot create another arrow shipment");
 for(auto mode:{Difficulty::Easy,Difficulty::Normal,Difficulty::Hard}){
  Game route(12593,mode);
  for(auto field:{WorldLocation::Desert,WorldLocation::Volcano,WorldLocation::Swamp}){
   route.activateField(field);
   auto boss=std::find_if(route.enemies.begin(),route.enemies.end(),[](const Enemy& e){return enemyBoss(e.type);});
   check(boss!=route.enemies.end(),"the shipment is tied to a real guardian");
   if(boss==route.enemies.end())continue;
   route.merchantArrows=0;
   const char* next=field==WorldLocation::Desert?"Wydmy":field==WorldLocation::Volcano?"Varkhora":"Dzwonnika";
   check(std::string(route.merchantMessage(TradeResult::OutOfStock)).find(next)!=std::string::npos,
         "the empty shop names the next guardian");
   route.merchantArrows=3;
   route.hit(*boss,10000);
   check(!boss->alive&&route.merchantArrows==MerchantArrowCapacity,
         "a new shipment tops up remaining stock without exceeding the cap");
   route.merchantArrows=0;
   Enemy again{9999,boss->type,route.player,route.player,1,1};
   route.hit(again,10000);
   check(route.merchantArrows==0,"a defeated guardian never restocks twice");
  }
  check(std::string(route.merchantMessage(TradeResult::OutOfStock)).find("ostatnia")!=std::string::npos,
        "no more deliveries are promised after the marsh");
 }
 g=trader();g.gold=321;g.player=TowerStairDown;check(g.climbTower(-1)&&g.gold==321,"gold survives ordinary floor changes");
}
