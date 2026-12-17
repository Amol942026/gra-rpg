#pragma once

// Included inside Game. The existing saved swing clock carries the windup
// across saves. Crossing the impact time resolves the thrust exactly once.
bool spearActive()const{return meleeDuration==SpearDuration&&swing>0&&
                               archetype(equipment[0].kind)==Kind::Spear;}
void cancelTimedWeaponAttack(){
 if(spearActive()||meleeDuration==AxeAttackDuration||meleeDuration==DaggerAttackDuration||activePowerMelee()!=PowerStyle::Count)swing=0;
}
Cue spearSound(bool impact)const{
 return Cue(int(Cue::SpearThrust)+2*(int(spearModel(equipment[0].kind))-FirstSpear)+int(impact));
}
void faceThrust(){
 if(length(facing)<.001f)facing={0,-1};
 animation.face(facing.x,facing.y);
 animation.targetAngle=std::atan2((facing.x+facing.y)*.5f,facing.x-facing.y);
}
bool startSpear(){
 faceThrust();
 animation.stopSprint();animation.swordStow=0;
 attackCd=SpearCooldown;meleeDuration=swing=SpearDuration;swingStrong=false;
 sound(spearSound(false),player);
 return true;
}
bool startAxeOrDagger(Kind weapon){
 const bool axe=weapon==Kind::Axe;
 if(!axe)faceThrust();
 animation.swordStow=0;
 attackCd=.46f;
 meleeDuration=swing=axe?AxeAttackDuration:DaggerAttackDuration;
 swingStrong=false;
 sound(Cue::Swing,player);
 return true;
}
SpearContact spearContact(bool charged,const AnimationState& pose)const{
 const auto kind=equipment[0].kind;
 if(!spearVariant(kind))return {{},0};
 const auto tip=spear_motion::impactTip(pose,kind,charged);
 const float angle=pose.facingInitialized?pose.facingAngle:int(pose.direction)*AnimationPi/4;
 const auto forward=actorFacing(angle);
 // The flat screen delta uses the same facing and depth squash as Rig.
 // Invert the isometric basis to test the tip against world colliders.
 const float x=tip.x*forward.y+tip.y*forward.x;
 const float y=(tip.y*forward.y-tip.x*forward.x)*ActorGroundSquash;
 return {{x/80+y/40,-x/80+y/40},tip.z};
}
SpearContact spearContact(bool charged)const{return spearContact(charged,animation);}
float weaponContactBlock(V origin,V delta,float padding)const{
 float block=solidContact(origin,delta,padding);
 const V end=origin+delta;
 if(end.x<MapWalkMin||end.x>MapWalkMax)block=std::min(block,(std::clamp(end.x,MapWalkMin,MapWalkMax)-origin.x)/delta.x);
 if(end.y<MapWalkMin||end.y>MapWalkMax)block=std::min(block,(std::clamp(end.y,MapWalkMin,MapWalkMax)-origin.y)/delta.y);
 return block;
}
float weaponContactBlock(V delta,float padding)const{return weaponContactBlock(player,delta,padding);}
struct MeleeStep {float previous,dt;V start;AnimationState pose;const CombatStep* combat=nullptr;};
struct MeleeContact {V origin;AnimationState pose;ImpactTime when;};
void hitWeapon(Enemy& enemy,float amount,bool critical,V direction,ImpactTime when){
 hit(enemy,amount,DamageType::Physical,critical,direction,HitSource::Ordinary,Kind::None,when);
}
bool crossesStrike(const MeleeStep& step,float at)const{
 const float mark=meleeDuration-at+.00001f;
 return step.previous>mark&&swing<=mark;
}
// Strike times are in clip seconds. Sample the swept movement at impact,
// including the turn and gait that determine where the spear tip lands.
MeleeContact meleeContact(const MeleeStep& step,float at)const{
 const float elapsed=(step.previous-(meleeDuration-at))/powerAttackRate(activePowerMelee());
 const float fraction=step.dt>0?std::clamp(elapsed/step.dt,0.f,1.f):1.f;
 const ImpactTime when{step.combat,step.dt*fraction};
 if(fraction>=1.f)return {player,animation,when};
 const V travel=(player-step.start)*fraction;
 auto pose=step.pose;
 if(archetype(equipment[0].kind)==Kind::Spear)
  pose.advance(travel.x,travel.y,step.dt*fraction,animation.sprinting,false,false);
 return {step.start+travel,pose,when};
}
std::pair<float,float> strikeTimes(PowerStyle style)const{
 if(style!=PowerStyle::Count)return {powerAttack(style).contact,powerAttack(style).second};
 const Kind weapon=archetype(equipment[0].kind);
 if(weapon==Kind::Spear&&meleeDuration==SpearDuration)return {SpearImpactFrame/60.f,0};
 if(weapon==Kind::Axe&&meleeDuration==AxeAttackDuration)return {AxeImpactFrame/60.f,0};
 if(weapon==Kind::Dagger&&meleeDuration==DaggerAttackDuration)return {DaggerImpactFrame/60.f,swingStrong?SkillDaggerSecond:0.f};
 return {};
}
void updateTimedWeaponAttack(const MeleeStep& step){
 if(step.previous<=0||heroImmobilized()||knockedBack()||rolling()||inTower())return;
 const auto strikes=strikeTimes(PowerStyle::Count);
 if(!strikes.first)return;
 const Kind weapon=archetype(equipment[0].kind);
 const bool spear=weapon==Kind::Spear,axe=weapon==Kind::Axe;
 const bool impact=crossesStrike(step,strikes.first);
 const bool second=strikes.second>0&&crossesStrike(step,strikes.second);
 if(!impact&&!second)return;
 const auto [origin,pose,when]=meleeContact(step,second?strikes.second:strikes.first);
 if(swingStrong){
  const Skill skill=skillForSlot(0);
  const float rankBonus=.1f*std::max(0,skillRank(skill)-1);
  const V axis=normalized(facing);
  const bool critical=rollCritical();
  const float amount=float(damage())*((axe?1.65f:spear?1.40f:.90f)+rankBonus);
  if(axe){
   for(auto& enemy:enemies)if(enemy.alive&&!enemy.highOwl()){
    const V offset=targetAt(enemy,when)-origin;
    const float reach=length(offset);
    if(reach<=SkillAxeReach&&offset.x*axis.x+offset.y*axis.y>=reach*.32f&&weaponContactBlock(origin,offset,MeleeCoverPadding)>1)
     hitWeapon(enemy,amount,critical,offset,when);
   }
   return;
  }
  const V ray=spear?spearContact(false,pose).ray:axis*SkillDaggerReach;
  const float padding=spear?0.f:SpearTipRadius;
  const float block=weaponContactBlock(origin,ray,padding);
  Enemy* first=nullptr;float closest=block;
  for(auto& enemy:enemies)if(enemy.alive&&!enemy.highOwl()){
   const float t=segmentCircle(origin,ray,targetAt(enemy,when),enemy.radius()+padding);
   if(t>1||t>=block)continue;
   if(spear)hitWeapon(enemy,amount,critical,ray,when);
   else if(t<closest){closest=t;first=&enemy;}
  }
  if(first)hitWeapon(*first,amount,critical,ray,when);
  if(spear)sound(spearSound(true),origin+ray*std::min(1.f,block));
  if(second)sound(Cue::Swing,origin);
  return;
 }
 if(axe){hitMeleeArea(origin,float(damage()),false,when);return;}
 const V delta=spear?spearContact(false,pose).ray:normalized(facing)*MeleeRange;
 const float padding=spear?0.f:SpearTipRadius;
 const float block=weaponContactBlock(origin,delta,padding);
 Enemy* first=nullptr;float contact=block;
 for(auto& enemy:enemies)if(enemy.alive&&!enemy.highOwl()){
  const float t=segmentCircle(origin,delta,targetAt(enemy,when),enemy.radius()+padding);
  if(t<contact){contact=t;first=&enemy;}
 }
 if(contact>1.f)return;
 if(spear)sound(spearSound(true),origin+delta*std::clamp(contact,0.f,1.f));
 if(first)hitWeapon(*first,float(damage()),rollCritical(),delta,when);
}
