#pragma once
// Included in Game. Changing floors preserves progress and isolates local loot.
bool groundVisible(const Ground& value)const{return value.location==location&&(!inTower()||value.floor==towerFloor);}
bool towerUseAllowed()const{return inTower()&&!dead()&&!storyBlocked()&&!allocationRequired&&!rolling();}
bool stairPresent(int direction)const{return direction==1?towerFloor<TowerFloorCount-1:direction==-1&&towerFloor>0;}
bool stairReachable(int direction)const{return towerUseAllowed()&&stairPresent(direction)&&distance(player,direction==1?TowerStairUp:TowerStairDown)<=TowerUseRange;}
bool climbTower(int direction){
 if(!stairReachable(direction))return false;
 towerFloor+=direction;player=towerStairApproach(-direction);travelRemainder={};
 cancelBow();closeCorpse();swing=rollRemaining=stepDistance=0;animation={};effects.clear();combatImpacts.clear();arrows.clear();fireballs.clear();explosions.clear();pierceFlashes.clear();
 facing=direction==1?V{-1,0}:V{1,0};animation.face(facing.x,facing.y);
 sound(direction>0?Cue::StairsUp:Cue::StairsDown,player);
 say(std::string("Piętro ")+std::to_string(towerFloor+1)+" / 5 — "+TowerFloors[towerFloor].name);return true;
}
void ensureTowerPosition(){
 if(!inTower()||walkable(player))return;
 // Old saves may place the hero where an inward-shifted flight now stands.
 travelRemainder={};
 V before=player;
 for(int ring=1;ring<=50;ring++)for(int angle=0;angle<64;angle++){
  float a=angle*6.28318530718f/64;V point=before+V{std::cos(a),std::sin(a)}*(ring*.05f);
  if(walkable(point)){player=point;cancelBow();rollRemaining=swing=0;animation={};animation.face(facing.x,facing.y);return;}
 }
 player=TowerArrival;cancelBow();rollRemaining=swing=0;animation={};animation.face(facing.x,facing.y);
}
bool towerObjectReachable(int index)const{
 const auto& objects=furnishings();
 return towerUseAllowed()&&index>=0&&index<int(objects.size())&&towerInteractive(objects[index].type)&&distance(player,objects[index].pos)<=TowerUseRange;
}
bool restAtTower(int index){
 if(!towerObjectReachable(index)||furnishings()[index].type!=4)return false;
 hp=float(maxHp());mana=float(maxMana());manaRegenTime=0;effects.push_back({player,"ODNOWA",1.2f,2});
 sound(Cue::TowerRenewal,furnishings()[index].pos);say("Źródło odnowiło zdrowie i manę.");return true;
}
bool toggleTowerRune(int index){
 if(!towerObjectReachable(index)||towerFloor!=3||furnishings()[index].type!=9||index>2)return false;
 towerRuneMask^=1<<index;sound(Cue::Ui,player);say(towerRuneMask==7?"Trzy pieczęci płoną. Blask Serca Świtu jest ustabilizowany.":"Runiczny kamień odpowiada na twój dotyk.");return true;
}
int bagCount(Kind kind)const{int count=0;for(const auto& value:bag)if(!value.empty()&&value.kind==kind)count+=value.count;return count;}
// Both recipes and Miron's orders fit in at most one new stack. When the
// backpack is full, an ingredient or coin stack may provide that last slot.
struct ExchangeSpace {
 int room=0,spendFirst=-1;
 int capacity()const{return spendFirst>=0?99:room;}
};
ExchangeSpace exchangeSpace(Kind payment,std::int64_t amount,Item product)const{
 ExchangeSpace plan;
 for(int i=0;i<int(bag.size());++i){
  const auto& slot=bag[i];
  if(slot.empty())return {99,-1};
  if(slot.kind==payment&&slot.count<=amount&&(plan.spendFirst<0||slot.count<bag[plan.spendFirst].count))plan.spendFirst=i;
  if(slot.kind==product.kind&&slot.tier==product.tier&&stackable(product.kind))plan.room+=std::max(0,99-slot.count);
 }
 return plan;
}
bool planBagExchange(Kind payment,std::int64_t amount,Item product,std::vector<Item>& result,std::int64_t* wallet=nullptr)const{
 const auto plan=exchangeSpace(payment,amount,product);
 if(product.count>plan.capacity())return false;
 result=bag;
 // Spend a whole pile only if it frees a needed slot. Use the wallet first
 // for the rest, including the entire purchase when there's already space.
 if(product.count>plan.room){
  amount-=result[plan.spendFirst].count;
  result[plan.spendFirst]={};
 }
 const auto fromWallet=wallet?std::min(amount,*wallet):0;
 amount-=fromWallet;
 for(auto& slot:result)if(amount>0&&slot.kind==payment&&!slot.empty()){
  const int used=int(std::min<std::int64_t>(amount,slot.count));
  slot.count-=used;amount-=used;if(slot.empty())slot={};
 }
 if(amount)return false;
 packItems(result,product);
 if(!product.empty())return false;
 if(wallet)*wallet-=fromWallet;
 return true;
}
bool brewTowerPotion(int index,Kind output){
 if(!towerObjectReachable(index)||towerFloor!=2||furnishings()[index].type!=7||(output!=Kind::Health&&output!=Kind::Mana))return false;
 Kind ingredient=output==Kind::Health?Kind::Mushroom:Kind::ForestEssence;
 if(bagCount(ingredient)<3){say(output==Kind::Health?"Potrzebujesz 3 borowików.":"Potrzebujesz 3 esencji lasu.");return false;}
 std::vector<Item> result;
 if(!planBagExchange(ingredient,3,item(output),result)){say("Zwolnij pole lub miejsce w stosie mikstur.");return false;}
 bag=result;sound(Cue::Pickup,player);effects.push_back({furnishings()[index].pos,"MIKSTURA GOTOWA",1.2f,2});say("Mikstura gotowa — znajdziesz ją w plecaku.");return true;
}

// No parallel quest inventory. Buying, dropping or selling a stack is
// reflected immediately, and hand-in only commits after all checks pass.
static constexpr int RequiredScales=5;
bool charmerReachable()const{
 return towerUseAllowed()&&towerFloor==0&&charmerVisiting()&&distance(player,CharmerPosition)<=TowerUseRange;
}
int scaleReward()const{
 const int premium=difficulty==Difficulty::Hard?4:difficulty==Difficulty::Normal?3:2;
 const int price=RequiredScales*itemSellValue(item(Kind::CobraScale))+premium*itemBuyPrice(item(Kind::Health));
 return 10*((price+5)/10);
}
bool acceptScales(){
 if(!charmerReachable()||cobraQuest!=CobraQuest::Available)return false;
 cobraQuest=CobraQuest::Accepted;
 sound(Cue::Ui,player);return true;
}
bool deliverScales(){
 if(!charmerReachable()||cobraQuest!=CobraQuest::Accepted||goldBalance()>GoldLimit-scaleReward())return false;
 std::vector<Item> next;
 if(!planBagExchange(Kind::CobraScale,RequiredScales,{},next))return false;
 bag.swap(next);gold+=scaleReward();cobraQuest=CobraQuest::Delivered;
 sound(Cue::MerchantSell,CharmerPosition);return true;
}
