#pragma once
// Included inside Game. Validate a complete transaction before changing state.
// Use recovered fragments, never the character level or the currently visited
// map. Returning to the tower, browsing and loading a save cannot reroll stock.
int merchantRank()const{return std::clamp(collectedFragments,0,5)*3+int(difficulty);}
Item merchantOfferItem(int index)const{
 if(index<0||index>=int(MerchantOffers.size()))return {};
 return MerchantOffers[index].at(merchantRank());
}
bool merchantReachable()const{return towerUseAllowed()&&towerFloor==MerchantFloor&&distance(player,MerchantPosition)<=TowerUseRange;}
const char* merchantMessage(TradeResult result)const{
 if(result!=TradeResult::OutOfStock||merchantArrows>0)return tradeMessage(result);
 if(!desertBossDead)return "Strzały wyprzedane. Następna dostawa po pokonaniu Żywej Wydmy.";
 if(!volcanoBossDead)return "Strzały wyprzedane. Następna dostawa po pokonaniu Varkhora.";
 if(!marshBossDead)return "Strzały wyprzedane. Następna dostawa po pokonaniu Dzwonnika Topieli.";
 return "To była ostatnia dostawa. Szukaj strzał w skrzyniach i przy pokonanych przeciwnikach.";
}
std::int64_t goldBalance()const{
 std::int64_t balance=gold;for(const auto& value:bag)if(!value.empty()&&value.kind==Kind::Gold)balance+=value.count;return balance;
}
// A permanent row is a service. Its price depends only on the saved capacity.
int baseBagSize()const{return developerSession?DeveloperBagLimit:InitialBagSlots;}
int nextBagPrice()const{
 const int extra=int(bag.size())-baseBagSize();
 if(extra<0||extra%BagUpgradeSlots||extra>=UpgradeCapacity)return 0;
 return BagUpgradePrices[extra/BagUpgradeSlots];
}
TradeResult bagUpgradeStatus(int quotedSlots)const{
 if(!merchantReachable())return TradeResult::Unavailable;
 if(!nextBagPrice()||int(bag.size())!=quotedSlots)return TradeResult::InvalidItem;
 return goldBalance()<nextBagPrice()?TradeResult::NotEnoughGold:TradeResult::Success;
}
TradeResult buyBagUpgrade(int quotedSlots){
 auto status=bagUpgradeStatus(quotedSlots);
 std::vector<Item> next;
 auto wallet=gold;
 if(status==TradeResult::Success&&!planBagExchange(Kind::Gold,nextBagPrice(),{},next,&wallet))
  status=TradeResult::NotEnoughGold;
 if(status!=TradeResult::Success){say(merchantMessage(status));sound(Cue::Reject,player);return status;}
 next.resize(next.size()+BagUpgradeSlots);
 bag.swap(next);gold=wallet;
 sound(Cue::MerchantBuy,player);
 say("Plecak powiększony do "+std::to_string(bag.size())+" pól.");
 return status;
}
TradeResult merchantPurchasePlan(int index,int quantity,std::vector<Item>& result,std::int64_t& wallet)const{
 if(!merchantReachable())return TradeResult::Unavailable;
 Item offer=merchantOfferItem(index);if(offer.empty())return TradeResult::InvalidItem;
 if(quantity<1||quantity>99||(!stackable(offer.kind)&&quantity!=1))return TradeResult::InvalidQuantity;
 if(offer.kind==Kind::Arrow&&quantity>merchantArrows)return TradeResult::OutOfStock;
 std::int64_t cost=std::int64_t(itemBuyPrice(offer))*quantity;
 if(cost>goldBalance())return TradeResult::NotEnoughGold;
 wallet=gold;
 offer.count=quantity;
 return planBagExchange(Kind::Gold,cost,offer,result,&wallet)?TradeResult::Success:TradeResult::NoSpace;
}
TradeResult buyMerchantItem(int index,int quantity=1){
 std::vector<Item> result;std::int64_t wallet=0;TradeResult status=merchantPurchasePlan(index,quantity,result,wallet);
 if(status!=TradeResult::Success){say(merchantMessage(status));sound(Cue::Reject,player);return status;}
 Item bought=merchantOfferItem(index);bag=result;gold=wallet;if(bought.kind==Kind::Arrow)merchantArrows-=quantity;cancelBow();sound(Cue::MerchantBuy,player);
 say("Kupiono: "+itemName(bought)+" × "+std::to_string(quantity)+".");return status;
}
TradeResult merchantSaleStatus(Slot source,int quantity)const{
 if(!merchantReachable())return TradeResult::Unavailable;
 const Item* value=source.place==Place::Bag&&source.index>=0&&source.index<int(bag.size())?&bag[source.index]:
  source.place==Place::Equip&&source.index>=0&&source.index<EquipSize?&equipment[source.index]:nullptr;
 if(!value||value->empty())return TradeResult::InvalidItem;
 if(dawnArtifact(value->kind))return TradeResult::Protected;
 if(!merchantSellable(*value))return TradeResult::InvalidItem;
 if(quantity<1||quantity>value->count||(!stackable(value->kind)&&quantity!=1))return TradeResult::InvalidQuantity;
 std::int64_t gain=std::int64_t(itemSellValue(*value))*quantity;
 if(goldBalance()+gain-(value->kind==Kind::Gold?quantity:0)>GoldLimit)return TradeResult::GoldLimit;
 return TradeResult::Success;
}
TradeResult sellMerchantItem(Slot source,int quantity=1){
 TradeResult status=merchantSaleStatus(source,quantity);
 if(status!=TradeResult::Success){say(tradeMessage(status));sound(Cue::Reject,player);return status;}
 Item* value=get(source);std::string name=itemName(*value);
 gold+=std::int64_t(itemSellValue(*value))*quantity;
 value->count-=quantity;if(value->empty())*value={};cancelBow();
 if(source.place==Place::Equip&&source.index==2)offhandChanged();
 sound(Cue::MerchantSell,player);
 say("Sprzedano: "+name+" × "+std::to_string(quantity)+".");return status;
}
