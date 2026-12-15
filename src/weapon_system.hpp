#pragma once
// Included inside Game. The wheel stores shortcuts, never additional items.
Slot weaponSource(int index)const{
 if(index<0||index>=WeaponWheelSize)return {};
 const auto& ref=weaponWheel[index];if(ref.kind==Kind::None)return {};
 auto matches=[&](Item value){return !value.empty()&&gearSlot(value.kind)==0&&value.kind==ref.kind&&value.tier==ref.tier;};
 if(matches(equipment[0]))return {Place::Equip,0};
 for(int i=0;i<int(bag.size());i++)if(matches(bag[i]))return {Place::Bag,i};return {};
}
bool bindWeapon(Slot source,int index){
 if(dead()||allocationRequired||index<0||index>=WeaponWheelSize||(source.place!=Place::Bag&&!(source.place==Place::Equip&&source.index==0)))return false;
 Item* value=get(source);if(!value||value->empty()||gearSlot(value->kind)!=0){say("Przypisz broń z plecaka lub miejsca BROŃ.");return false;}
 for(int i=0;i<WeaponWheelSize;i++)if(i!=index&&weaponWheel[i].kind==value->kind&&weaponWheel[i].tier==value->tier)weaponWheel[i]={};
 weaponWheel[index]={value->kind,value->tier};sound(Cue::Ui,player);say("Broń przypisana do koła.");return true;
}
bool clearWeaponBinding(int index){if(dead()||allocationRequired||index<0||index>=WeaponWheelSize)return false;weaponWheel[index]={};sound(Cue::Ui,player);return true;}
bool selectWeapon(int index){
 if(dead()||allocationRequired)return false;Slot source=weaponSource(index);
 if(source.place==Place::None){say("Tej broni nie masz już w plecaku.");return false;}
 cancelBow();if(source.place==Place::Equip)return true;
 return transfer(source,{Place::Equip,0});
}
// A preference belongs to a kind, so sorting the bag or splitting a stack cannot change it.
Item activeAmmo()const{
 std::array<int,AmmoTypes.size()> counts{};
 for(const auto& stack:bag)if(isAmmo(stack.kind)&&!stack.empty())counts[ammoIndex(stack.kind)]+=stack.count;
 if(int count=counts[ammoIndex(selectedAmmo)])return item(selectedAmmo,0,count);
 for(const auto& ammo:AmmoTypes)if(int count=counts[ammoIndex(ammo.kind)])return item(ammo.kind,0,count);
 return item(Kind::Arrow,0,0);
}
int ammoCount()const{return activeAmmo().count;}
bool selectAmmo(Kind kind){
 if(!isAmmo(kind)||bagCount(kind)<=0||dead()||allocationRequired||storyBlocked())return false;
 if(bowDrawing){say("Zmień strzały po strzale lub anuluj naciąg.");return false;}
 selectedAmmo=kind;
 sound(Cue::Ui,player);
 say(kind==Kind::Arrow?"W kołczanie masz teraz zwykłe strzały.":std::string(ammoType(kind).name)+" w kołczanie.");
 return true;
}
float bowNockProgress()const{
 if(bowDrawing)return std::clamp(1.f+bowDrawTime/BowNockDuration,0.f,1.f);
 return bowReleaseTime>0?1.f:-1.f;
}
float bowCharge()const{return std::clamp(bowDrawTime/BowDrawDuration,0.f,1.f);}
static float bowRange(float charge){return BowMinRange+(BowMaxRange-BowMinRange)*std::clamp(charge,0.f,1.f);}
float arrowDamage(float charge,Kind kind)const{return float(damage()+ammoType(kind).bonus)+12*std::clamp(charge,0.f,1.f);}
float arrowDamage(float charge)const{return arrowDamage(charge,activeAmmo().kind);}
int displayedAttack(int extraStrength=0)const{
 const float raw=archetype(equipment[0].kind)==Kind::Bow?arrowDamage(0):float(damage());
 return int(std::lround((raw+extraStrength*2)*attackMultiplier()));
}
void cancelBow(){bowDrawing=false;bowReleaseQueued=false;bowDrawTime=0;bowReleaseTime=0;bowRisePerTile=0;piercingArrowArmed=false;lastBowPower=false;cancelMeleeHold();}
void aimBow(V aim,const Enemy* target=nullptr){
 if(!bowDrawing||bowReleaseQueued)return;
 bowRisePerTile=target&&target->highOwl()?(30.f+target->owlFlightHeight())/std::max(.45f,length(aim)):0.f;
 if(length(aim)<.001f)return;
 bowAim=normalized(aim);facing=bowAim;animation.face(bowAim.x,bowAim.y);
}
bool beginBow(V aim){
 if(!canHoldAttack()||bowDrawing||archetype(equipment[0].kind)!=Kind::Bow)return false;
 if(piercingArrowArmed&&mana<PiercingArrowCost){say("Przeszywająca strzała wymaga 20 many.");return false;}
 if(ammoCount()<=0){say("Brak strzał w plecaku.");sound(Cue::Reject,player);return false;}
 bowDrawing=true;bowDrawTime=-BowNockDuration;bowReleaseTime=0;
 if(length(aim)<.001f)aim=facing;
 aimBow(length(aim)<.001f?V{0,-1}:aim);return true;
}
bool canReleaseBow()const{
 return canHoldAttack()&&archetype(equipment[0].kind)==Kind::Bow&&ammoCount()>0&&
        (!piercingArrowArmed||(skillRank(Skill::PiercingArrow)>0&&piercingArrowCd<=0&&mana>=PiercingArrowCost));
}
bool releaseBow(bool allowPower=false){
 if(!bowDrawing||bowReleaseQueued)return false;
 if(!canReleaseBow()){cancelBow();return false;}
 if(bowDrawTime<BowMinDrawTime){bowReleaseQueued=true;return true;}
 return shootBow(allowPower);
}
bool shootBow(bool allowPower){
 float charge=bowCharge();V direction=bowAim;bool piercing=piercingArrowArmed;const float elevation=bowRisePerTile;
 const Item ammo=activeAmmo();
 const bool power=allowPower&&!piercing&&bowDrawTime>=PowerHoldTime;cancelBow();
 if(ammo.empty())return false;
 for(auto& value:bag)if(value.kind==ammo.kind&&!value.empty()){if(--value.count<=0)value={};break;}
 if(ammo.count==1)selectedAmmo=Kind::Arrow;
 const auto& heavy=powerAttack(PowerStyle::Bow);
 arrows.push_back({player,direction*(power?24.f:12+8*charge),bowRange(charge)*(power?heavy.reach:1.f),
                   arrowDamage(charge,ammo.kind)*(power?heavy.multiplier:1.f),piercing,piercing?piercingTargets():1,{},rollCritical(),power});
 const float moving=animation.motionInitialized?animation.moveBlend:float(animation.moving);
 const float angle=animation.facingInitialized?animation.facingAngle:int(animation.direction)*AnimationPi/4;
 arrows.back().launch={charge,animation.phase,moving,animation.idleTime,angle,equipment[0].kind};
 arrows.back().ammunition=ammo.kind;
 arrows.back().risePerTile=elevation;
 if(piercing){mana-=PiercingArrowCost;piercingArrowCd=PiercingArrowCooldown;}
 lastBowPiercing=piercing;
 lastBowPower=power;attackCd=power?heavy.cooldown:BowCooldown;lastBowCharge=charge;
 bowReleaseTime=power?heavy.duration:.18f;sound(power?Cue::PowerBow:Cue::BowShot,player);return true;
}
void updateArrows(float dt){
 for(size_t i=0;i<arrows.size();){
  // Work with an owned copy while hit() may award levels or change world state.
  Arrow shot=std::move(arrows[i]);arrows.erase(arrows.begin()+i);
  float initialRemaining=shot.remaining;float travel=std::min(shot.remaining,length(shot.velocity)*std::max(0.f,dt));
  V delta=normalized(shot.velocity)*travel;float block=2;
  block=std::min(block,shrineContact(shot.pos,delta,.06f));
  if(inDesert()||inMarsh())for(V f:fountains())block=std::min(block,segmentCircle(shot.pos,delta,f,FountainRadius+.06f));
  if(!inTower())for(const auto& prop:props)block=std::min(block,segmentCircle(shot.pos,delta,prop.pos,propRadius(prop.type)+.06f));
  V end=shot.pos+delta;
  for(int axis=0;axis<2;axis++){
   float start=axis==0?shot.pos.x:shot.pos.y,finish=axis==0?end.x:end.y;
   if(finish<1||finish>MapSize-2)block=std::min(block,std::clamp(((finish<1?1.f:float(MapSize-2))-start)/(finish-start),0.f,1.f));
  }
  std::vector<std::pair<float,int>> contacts;
  if(!inTower())for(const auto& enemy:enemies)if(enemy.alive&&std::find(shot.hitIds.begin(),shot.hitIds.end(),enemy.id)==shot.hitIds.end()){
   float t=segmentCircle(shot.pos,delta,enemy.pos,enemy.radius()+.09f);
   if(t>1||t>=block)continue;
   if(enemy.highOwl()||shot.risePerTile>0){
    const float top=enemy.type==CopperOwl?65.f+enemy.owlFlightHeight()+43.f:enemyInfo(enemy.type).visualHeight;
    const float bottom=enemy.highOwl()?top-92.f:0.f;
    const float start=shot.heightAt();
    if(start>top||shot.heightAt(travel)<bottom)continue;
    if(start<bottom&&travel>0&&shot.risePerTile>0)t=std::max(t,(bottom-start)/(travel*shot.risePerTile));
    if(t>1||t>=block||shot.heightAt(t*travel)>top||distance(shot.pos+delta*t,enemy.pos)>enemy.radius()+.091f)continue;
   }
   contacts.push_back({t,enemy.id});
  }
  std::sort(contacts.begin(),contacts.end());bool stopped=block<=1;float stop=stopped?block:1.f;
  for(const auto& contact:contacts){
   Enemy* enemy=findEnemy(contact.second);if(!enemy)continue;
   shot.hitIds.push_back(enemy->id);V impact=shot.pos+delta*contact.first;
   if(shot.piercing)pierceFlashes.push_back({impact});
   hit(*enemy,shot.damage,DamageType::Physical,shot.critical,shot.velocity,HitSource::BowArrow,shot.ammunition);
   if(int(shot.hitIds.size())>=shot.maxTargets){stop=contact.first;stopped=true;break;}
   if(inTower()||storyBlocked()){stopped=true;stop=contact.first;break;}
  }
  shot.pos=shot.pos+delta*stop;shot.remaining-=travel*stop;shot.travelled+=travel*stop;
  bool expired=travel>=initialRemaining-.00001f;
  if(!stopped&&!expired&&!inTower()&&!storyBlocked()){arrows.insert(arrows.begin()+i,std::move(shot));i++;}
  if(allocationRequired||storyBlocked()||inTower())return;
 }
}
