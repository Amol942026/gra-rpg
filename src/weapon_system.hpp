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
static float arrowSpeed(float charge,bool power){return power?24.f:12+8*charge;}
BowShot bowShot(bool allowPower)const{
 // A tap queues the minimum pull. A piercing arrow never gets the power bonus.
 const float charge=std::max(bowCharge(),BowMinDrawTime/BowDrawDuration);
 const bool power=allowPower&&!piercingArrowArmed&&bowDrawTime>=PowerHoldTime;
 return {charge,bowRange(charge,power),power};
}
float arrowDamage(float charge,Kind kind,int extraStrength=0)const{return float(damage(extraStrength)+ammoType(kind).bonus)+12*std::clamp(charge,0.f,1.f);}
float arrowDamage(float charge)const{return arrowDamage(charge,activeAmmo().kind);}
// Once the power shot is ready, the remaining draw trades time for ammunition.
static float powerShotMultiplier(float charge){
 const float extra=std::clamp((charge*BowDrawDuration-PowerHoldTime)/(BowDrawDuration-PowerHoldTime),0.f,1.f);
 const float full=powerAttack(PowerStyle::Bow).multiplier;
 return BowPowerThresholdMultiplier+(full-BowPowerThresholdMultiplier)*extra;
}
int displayedAttack(int extraStrength=0)const{
 const float raw=archetype(equipment[0].kind)==Kind::Bow?
  arrowDamage(0,activeAmmo().kind,extraStrength):float(damage(extraStrength));
 return int(std::lround(raw*attackMultiplier()));
}
void cancelBow(){bowDrawing=false;bowReleaseQueued=false;bowDrawTime=0;bowReleaseTime=0;bowRisePerTile=0;piercingArrowArmed=false;lastBowPower=false;cancelMeleeHold();}
void aimBow(V aim,const Enemy* target=nullptr){
 if(!bowDrawing||bowReleaseQueued)return;
 bowRisePerTile=target&&target->highOwl()?(30.f+target->owlFlightHeight())/std::max(.45f,length(aim)):0.f;
 if(length(aim)<.001f)return;
 bowAim=normalized(aim);facing=bowAim;animation.face(bowAim.x,bowAim.y);
}
bool beginBow(V aim,const Enemy* target=nullptr){
 if(!canHoldAttack()||bowDrawing||archetype(equipment[0].kind)!=Kind::Bow)return false;
 if(piercingArrowArmed&&mana<PiercingArrowCost){say("Przeszywająca strzała wymaga 20 many.");return false;}
 if(ammoCount()<=0){say("Brak strzał w plecaku.");sound(Cue::Reject,player);return false;}
 bowDrawing=true;bowDrawTime=-BowNockDuration;bowReleaseTime=0;
 if(length(aim)<.001f)aim=facing;
 aimBow(length(aim)<.001f?V{0,-1}:aim,target);return true;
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
 arrows.push_back({player,direction*arrowSpeed(charge,power),range,
                   arrowDamage(charge,ammo.kind)*(power?powerShotMultiplier(charge):1.f),piercing,piercing?piercingTargets():1,{},rollCritical(),power});
 const float moving=animation.motionInitialized?animation.moveBlend:float(animation.moving);
 const float angle=animation.facingInitialized?animation.facingAngle:int(animation.direction)*AnimationPi/4;
 arrows.back().launch={charge,animation.phase,moving,animation.idleTime,angle,equipment[0].kind};
 arrows.back().ammunition=ammo.kind;
 arrows.back().risePerTile=elevation;
 if(piercing){mana-=PiercingArrowCost;piercingArrowCd=PiercingArrowCooldown;}
 lastBowPiercing=piercing;
 lastBowPower=power;beginAttackCooldown(power?heavy.cooldown:BowCooldown);lastBowCharge=charge;
 bowReleaseTime=power?heavy.duration:.18f;sound(power?Cue::PowerBow:Cue::BowShot,player);return true;
}
float projectileObstruction(V origin,V velocity,float padding,bool last=true,V carry={},double seconds=1)const{
 float block=shotObstruction(origin,velocity,padding,last,carry,seconds);
 const V end=origin+(carry+velocity*float(seconds));
 for(int axis=0;axis<2;axis++){
  const float start=axis==0?origin.x:origin.y,finish=axis==0?end.x:end.y;
  if(finish<1||finish>MapSize-2){
   if(start==finish)return 0.f;
   block=std::min(block,std::clamp(((finish<1?1.f:float(MapSize-2))-start)/(finish-start),0.f,1.f));
  }
 }
 return block;
}
float arrowObstruction(V origin,V delta,bool last=true)const{return projectileObstruction(origin,delta,.06f,last);}
// The guide and the actual shot must round the launch velocity alike.
float bowGuideLength(BowShot plan)const{
 const V velocity=bowAim*arrowSpeed(plan.charge,plan.power);
 const float speed=length(velocity);
 if(speed<=0)return 0;
 const float stop=projectileObstruction(player,velocity,.06f,true,{},double(plan.range)/speed);
 return plan.range*std::min(1.f,stop);
}
// A rising arrow and a descending owl must overlap in height and on the
// ground at the same instant. Clip against the flight keyframes first,
// then sweep the part of the path inside that vertical interval.
float owlArrowContact(const Arrow& shot,const ShotStep& path,const Enemy& owl)const{
 const bool high=owl.highOwl();
 if(high&&shot.risePerTile<=0)return 2;
 const float radius=owl.radius()+ArrowContactRadius;
 const V offset=shot.pos-targetStart(owl,path.targets)+shot.flight.offset;
 const V travel=attackTravel(owl,path.span,path.targets);
 if(length(offset)>radius+path.travel+length(travel)+ImpactEdge)return 2;
 const float period=owl.owlFlight==ridge::Flight::Storm?copper_owl_motion::StormSeconds:ridge::duration(owl.owlFlight);
 const float key=period/60;
 const auto relative=[&](float t){
  const V shift=owl.owlFlight==ridge::Flight::Dive?owl.diveAt(path.span*t)-owl.pos:travel*t;
  return offset+path.delta*t-shift;
 };
 const auto height=[&](float t){return shot.heightAt(t*path.travel)-owl.owlFlightHeight(t*path.span);};
 float a=0,b=std::min(1.f,(key-std::fmod(owl.owlClock,key))/path.span);
 float ha=height(a);
 for(;;){
  const float hb=height(b);
  float first=a,last=b;
  auto clip=[&](float left,float right){
   if(left<0&&right<0)return false;
   if(left<0)first=std::max(first,a+(b-a)*left/(left-right));
   if(right<0)last=std::min(last,a+(b-a)*left/(left-right));
   return first<=last;
  };
  // combatWindow already splits at the high-flight threshold.
  if((!high||clip(ha-16.f,hb-16.f))&&clip(108.f-ha,108.f-hb)){
   const V start=relative(first);
   const float hit=shotContact(start,relative(last)-start,radius,last<b||path.last);
   if(hit<=1)return first+(last-first)*hit;
  }
  if(b>=1)return 2;
  a=b;ha=hb;b=std::min(1.f,b+key/path.span);
 }
}
float arrowContact(const Arrow& shot,const ShotStep& path,const Enemy& enemy)const{
 if(std::find(shot.hitIds.begin(),shot.hitIds.end(),enemy.id)!=shot.hitIds.end())return 2;
 const V origin=targetStart(enemy,path.targets);
 const float radius=enemy.radius()+ArrowContactRadius;
 if(enemy.type==CopperOwl&&path.targets.duration>0&&path.span>0)return owlArrowContact(shot,path,enemy);
 const V stride=attackTravel(enemy,path.span,path.targets);
 float t=playerShotContact(shot,path,enemy,shot.pos-origin,stride,radius,.06f);
 if(t>1||(!enemy.highOwl()&&shot.risePerTile<=0))return t;
 const float top=enemy.type==CopperOwl?65.f+enemy.owlFlightHeight()+43.f:enemyInfo(enemy.type).visualHeight;
 const float bottom=enemy.highOwl()?top-92.f:0.f;
 const float start=shot.heightAt();
 if(start>top||shot.heightAt(path.travel)<bottom)return 2;
 if(start<bottom&&path.travel>0&&shot.risePerTile>0)t=std::max(t,(bottom-start)/(path.travel*shot.risePerTile));
 if(t>1||shot.heightAt(t*path.travel)>top||distance(shot.pos+(shot.flight.offset+(path.delta-stride)*t),origin)>enemy.radius()+.091f)return 2;
 return t;
}
