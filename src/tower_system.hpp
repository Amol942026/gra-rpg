#pragma once
// Included in Game. Changing floors preserves progress and isolates local loot.
bool groundVisible(const Ground& value)const{return value.location==location&&(!inTower()||value.floor==towerFloor);}
bool towerUseAllowed()const{return inTower()&&!dead()&&!storyBlocked()&&!allocationRequired&&!rolling();}
bool stairPresent(int direction)const{return direction==1?towerFloor<TowerFloorCount-1:direction==-1&&towerFloor>0;}
bool stairReachable(int direction)const{return towerUseAllowed()&&stairPresent(direction)&&distance(player,direction==1?TowerStairUp:TowerStairDown)<=TowerUseRange;}
bool climbTower(int direction){
 if(!stairReachable(direction))return false;
 towerFloor+=direction;player=towerStairApproach(-direction);
 cancelBow();closeCorpse();swing=rollRemaining=stepDistance=0;animation={};effects.clear();combatImpacts.clear();arrows.clear();fireballs.clear();explosions.clear();pierceFlashes.clear();
 facing=direction==1?V{-1,0}:V{1,0};animation.face(facing.x,facing.y);
 sound(direction>0?Cue::StairsUp:Cue::StairsDown,player);
 say(std::string("Piętro ")+std::to_string(towerFloor+1)+" / 5 — "+TowerFloors[towerFloor].name);return true;
}
void ensureTowerPosition(){
 if(!inTower()||walkable(player))return;
 // Old saves may place the hero where an inward-shifted flight now stands.
 V before=player;
 for(int ring=1;ring<=50;ring++)for(int angle=0;angle<64;angle++){
  float a=angle*6.28318530718f/64;V point=before+V{std::cos(a),std::sin(a)}*(ring*.05f);
  if(walkable(point)){player=point;cancelBow();rollRemaining=swing=0;animation={};animation.face(facing.x,facing.y);return;}
 }
 player=TowerArrival;cancelBow();rollRemaining=swing=0;animation={};animation.face(facing.x,facing.y);
}
bool towerObjectReachable(int index)const{
 const auto& objects=towerFurnishings(towerFloor);
 return towerUseAllowed()&&index>=0&&index<int(objects.size())&&towerInteractive(objects[index].type)&&distance(player,objects[index].pos)<=TowerUseRange;
}
bool restAtTower(int index){
 if(!towerObjectReachable(index)||towerFurnishings(towerFloor)[index].type!=4)return false;
 hp=float(maxHp());mana=float(maxMana());manaRegenTime=0;effects.push_back({player,"ODNOWA",1.2f,2});
 sound(Cue::TowerRenewal,towerFurnishings(towerFloor)[index].pos);say("Źródło odnowiło zdrowie i manę.");return true;
}
bool toggleTowerRune(int index){
 if(!towerObjectReachable(index)||towerFloor!=3||towerFurnishings(towerFloor)[index].type!=9||index>2)return false;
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
  if(slot.kind==payment&&slot.count<=amount&&plan.spendFirst<0)plan.spendFirst=i;
  if(slot.kind==product.kind&&slot.tier==product.tier&&stackable(product.kind))plan.room+=99-slot.count;
 }
 return plan;
}
bool planBagExchange(Kind payment,std::int64_t amount,Item product,std::vector<Item>& result)const{
 const auto plan=exchangeSpace(payment,amount,product);
 if(product.count>plan.capacity())return false;
 result=bag;
 // Keep normal bag order whenever the product fits without freeing a slot.
 if(product.count>plan.room){
  amount-=result[plan.spendFirst].count;
  result[plan.spendFirst]={};
 }
 for(auto& slot:result)if(amount>0&&slot.kind==payment&&!slot.empty()){
  const int used=int(std::min<std::int64_t>(amount,slot.count));
  slot.count-=used;amount-=used;if(slot.empty())slot={};
 }
 if(amount)return false;
 if(stackable(product.kind))for(auto& slot:result)if(slot.kind==product.kind&&slot.tier==product.tier&&!slot.empty()){
  const int added=std::min(product.count,99-slot.count);
  slot.count+=added;product.count-=added;if(!product.count)return true;
 }
 for(auto& slot:result)if(slot.empty()){slot=product;return true;}
 return false;
}
bool brewTowerPotion(int index,Kind output){
 if(!towerObjectReachable(index)||towerFloor!=2||towerFurnishings(towerFloor)[index].type!=7||(output!=Kind::Health&&output!=Kind::Mana))return false;
 Kind ingredient=output==Kind::Health?Kind::Mushroom:Kind::ForestEssence;
 if(bagCount(ingredient)<3){say(output==Kind::Health?"Potrzebujesz 3 borowików.":"Potrzebujesz 3 esencji lasu.");return false;}
 std::vector<Item> result;
 if(!planBagExchange(ingredient,3,item(output),result)){say("Zwolnij pole lub miejsce w stosie mikstur.");return false;}
 bag=result;sound(Cue::Pickup,player);effects.push_back({towerFurnishings(towerFloor)[index].pos,"MIKSTURA GOTOWA",1.2f,2});say("Mikstura gotowa — znajdziesz ją w plecaku.");return true;
}
