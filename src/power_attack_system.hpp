#pragma once
// Included inside Game.
bool canHoldAttack()const{
 return !guarding()&&!dead()&&!heroImmobilized()&&!knockedBack()&&!allocationRequired&&!storyBlocked()&&!inTower()&&!rolling()&&attackCd<=0;
}
bool holdingMelee()const{
 return heldAttackWeapon.count>0&&equipment[0].kind==heldAttackWeapon.kind&&equipment[0].tier==heldAttackWeapon.tier;
}
void cancelMeleeHold(){heldAttackWeapon={};heldAttackTime=0;}
bool beginMeleeHold(V aim){
 if(!canHoldAttack()||holdingMelee()||archetype(equipment[0].kind)==Kind::Bow)return false;
 // Keep the unarmed short tap available with its existing fallback attack.
 heldAttackWeapon=equipment[0].empty()?item(Kind::None,0,1):equipment[0];
 heldAttackTime=0;aimMelee(aim);
 return true;
}
PowerStyle activePowerMelee()const{
 auto style=powerStyle(archetype(equipment[0].kind));
 return style!=PowerStyle::Count&&style!=PowerStyle::Bow&&swing>0&&meleeDuration==powerAttack(style).duration?style:PowerStyle::Count;
}
PowerStyle activePowerVisual()const{
 return lastBowPower&&bowReleaseTime>0&&archetype(equipment[0].kind)==Kind::Bow?PowerStyle::Bow:activePowerMelee();
}
float powerVisualAge()const{
 return activePowerVisual()==PowerStyle::Bow?1-bowReleaseTime/powerAttack(PowerStyle::Bow).duration:swingProgress();
}
float powerWindupProgress()const{
 if(!canHoldAttack())return -1;
 if(bowDrawing&&bowDrawTime>=0&&!piercingArrowArmed)return std::min(1.f,bowDrawTime/PowerHoldTime);
 if(holdingMelee()&&powerStyle(archetype(equipment[0].kind))!=PowerStyle::Count)return heldAttackTime/PowerHoldTime;
 return -1;
}
float powerHoldFraction()const{return std::max(0.f,powerWindupProgress());}
float visibleBowCharge()const{
 return bowDrawing?bowCharge():bowReleaseTime>0?lastBowCharge*bowReleaseTime/(lastBowPower?powerAttack(PowerStyle::Bow).duration:.18f):-1;
}
bool releaseMeleeHold(V aim){
 const bool held=holdingMelee();const float timeHeld=heldAttackTime;
 cancelMeleeHold();
 if(!held||!canHoldAttack())return false;
 const auto style=powerStyle(archetype(equipment[0].kind));
 if(timeHeld<PowerHoldTime||style==PowerStyle::Count)return attack(aim);
 const auto& attack=powerAttack(style);
 aimMelee(aim);faceThrust();animation.stopSprint();animation.swordStow=0;
 meleeDuration=swing=attack.duration;beginAttackCooldown(attack.cooldown/powerAttackRate(style));swingStrong=false;
 sound(Cue(int(Cue::PowerSword)+int(style)),player);
 return true;
}
void updatePowerMelee(const MeleeStep& step){
 const auto style=activePowerMelee();
 if(style==PowerStyle::Count||heroImmobilized()||knockedBack()||rolling()||inTower())return;
 const auto& attack=powerAttack(style);
 const bool followUp=attack.second>0&&crossesStrike(step,attack.second);
 if(!followUp&&!crossesStrike(step,attack.contact))return;
 const auto [origin,pose,when]=meleeContact(step,followUp?attack.second:attack.contact);
 const V axis=normalized(facing);
 const float amount=float(damage())*attack.multiplier;
 const bool critical=rollCritical();
 if(style==PowerStyle::Sword||style==PowerStyle::Axe){
  const float travel=weaponContactBlock(origin,axis*1.42f,.10f);
  const V center=origin+axis*(1.42f*std::min(1.f,travel));
  for(auto& enemy:enemies)if(enemy.alive&&!enemy.highOwl()){
   const V position=targetAt(enemy,when),offset=position-origin;
   const float along=offset.x*axis.x+offset.y*axis.y;
   // A post can stop a chop next to the hero. Its impact must stay
   // in front even when the centre moves back towards the feet.
   const bool area=style==PowerStyle::Sword?along>=length(offset)*.26f-ImpactEdge&&length(offset)<=attack.reach+enemy.radius()*.25f+ImpactEdge
                     :along>=-ImpactEdge&&distance(center,position)<=1.18f+enemy.radius()*.35f+ImpactEdge;
   if(area&&weaponContactBlock(origin,offset,MeleeCoverPadding)>1)hitWeapon(enemy,amount,critical,offset,when);
  }
  return;
 }
 const bool spear=style==PowerStyle::Spear;
 const V ray=spear?spearContact(true,pose).ray:axis*attack.reach;
 const float padding=spear?0.f:SpearTipRadius;
 const float block=weaponContactBlock(origin,ray,padding);
 Enemy* first=nullptr;Enemy* second=nullptr;float near=block,far=block;
 for(auto& enemy:enemies)if(enemy.alive&&!enemy.highOwl()){
  const float t=thrustContact(origin,ray,targetAt(enemy,when),enemy.radius()+padding);
  if(t<near){far=near;second=first;near=t;first=&enemy;}
  else if(t<far){far=t;second=&enemy;}
 }
 if(first&&near<=1)hitWeapon(*first,amount,critical,ray,when);
 if(spear&&second&&far<=1)hitWeapon(*second,amount*.62f,critical,ray,when);
}
