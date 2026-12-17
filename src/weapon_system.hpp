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
static float bowRange(float charge,bool power=false){
 const float range=BowMinRange+(BowMaxRange-BowMinRange)*std::clamp(charge,0.f,1.f);
 return power?range*powerAttack(PowerStyle::Bow).reach:range;
}
struct BowShot {float charge,range;bool power;};
BowShot bowShot(bool allowPower)const{
 // A tap queues the minimum pull. A piercing arrow never gets the power bonus.
 const float charge=std::max(bowCharge(),BowMinDrawTime/BowDrawDuration);
 const bool power=allowPower&&!piercingArrowArmed&&bowDrawTime>=PowerHoldTime;
 return {charge,bowRange(charge,power),power};
}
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
 const auto [charge,range,power]=bowShot(allowPower);
 const V direction=bowAim;const bool piercing=piercingArrowArmed;const float elevation=bowRisePerTile;
 const Item ammo=activeAmmo();
 cancelBow();
 if(ammo.empty())return false;
 for(auto& value:bag)if(value.kind==ammo.kind&&!value.empty()){if(--value.count<=0)value={};break;}
 if(ammo.count==1)selectedAmmo=Kind::Arrow;
 const auto& heavy=powerAttack(PowerStyle::Bow);
 arrows.push_back({player,direction*(power?24.f:12+8*charge),range,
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
float arrowObstruction(V origin,V delta)const{
 float block=solidContact(origin,delta,.06f);
 const V end=origin+delta;
 for(int axis=0;axis<2;axis++){
  const float start=axis==0?origin.x:origin.y,finish=axis==0?end.x:end.y;
  if(finish<1||finish>MapSize-2){
   if(start==finish)return 0.f;
   block=std::min(block,std::clamp(((finish<1?1.f:float(MapSize-2))-start)/(finish-start),0.f,1.f));
  }
 }
 return block;
}
static float arrowContact(const Arrow& shot,const ShotStep& path,const Enemy& enemy){
 if(std::find(shot.hitIds.begin(),shot.hitIds.end(),enemy.id)!=shot.hitIds.end())return 2;
 const V relative=path.delta-rushTravel(enemy,path.rushSpan);
 float t=segmentCircle(shot.pos,relative,enemy.pos,enemy.radius()+.09f);
 if(t>1||(!enemy.highOwl()&&shot.risePerTile<=0))return t;
 const float top=enemy.type==CopperOwl?65.f+enemy.owlFlightHeight()+43.f:enemyInfo(enemy.type).visualHeight;
 const float bottom=enemy.highOwl()?top-92.f:0.f;
 const float start=shot.heightAt();
 if(start>top||shot.heightAt(path.travel)<bottom)return 2;
 if(start<bottom&&path.travel>0&&shot.risePerTile>0)t=std::max(t,(bottom-start)/(path.travel*shot.risePerTile));
 if(t>1||shot.heightAt(t*path.travel)>top||distance(shot.pos+relative*t,enemy.pos)>enemy.radius()+.091f)return 2;
 return t;
}
void updateArrows(float dt,const CombatStep* combat=nullptr){
 for(size_t i=0;i<arrows.size();){
  // Work with an owned copy while hit() may award levels or change world state.
  Arrow shot=std::move(arrows[i]);arrows.erase(arrows.begin()+i);
  const auto path=shotStep(shot,dt,combat!=nullptr);
  const float travel=path.travel,span=path.span;
  const bool expired=travel>=shot.remaining;
  const V delta=path.delta;
  const float block=arrowObstruction(shot.pos,delta);
  std::vector<std::pair<float,int>> contacts;
  if(!inTower())for(const auto& enemy:enemies)if(enemy.alive){
   const float t=arrowContact(shot,path,enemy);
   if(t<=1&&t<block)contacts.push_back({t,enemy.id});
  }
  std::sort(contacts.begin(),contacts.end());bool stopped=block<=1;float stop=stopped?block:1.f;
  for(const auto& contact:contacts){
   Enemy* enemy=findEnemy(contact.second);if(!enemy)continue;
   shot.hitIds.push_back(enemy->id);V impact=shot.pos+delta*contact.first;
   if(shot.piercing)pierceFlashes.push_back({impact});
   const float elapsed=span*contact.first;
   hit(*enemy,shot.damage,DamageType::Physical,shot.critical,shot.velocity,HitSource::BowArrow,shot.ammunition,{combat,elapsed});
   if(int(shot.hitIds.size())>=shot.maxTargets){stop=contact.first;stopped=true;break;}
   if(inTower()||storyBlocked()){stopped=true;stop=contact.first;break;}
  }
  shot.pos=shot.pos+delta*stop;shot.remaining-=travel*stop;shot.travelled+=travel*stop;
  if(!stopped&&!expired&&!inTower()&&!storyBlocked()){arrows.insert(arrows.begin()+i,std::move(shot));i++;}
  if(allocationRequired||storyBlocked()||inTower())return;
 }
}
