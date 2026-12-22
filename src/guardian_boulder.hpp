#pragma once
// Included inside Game. Aimed, committed ballistic throws, independent of loot.
static BoulderSocket guardianSocket(const Enemy& e,float side,float forward,float up){
 const auto& s=e.animation;
 float angle=s.facingInitialized?s.facingAngle:int(s.direction)*3.14159265f/4;
 float fx=std::cos(angle),fy=std::sin(angle)/.52f,n=std::hypot(fx,fy);fx/=n;fy/=n;
 float dx=(side*fy+forward*fx)*GuardianBodyScale;
 float dy=(-side*fx+forward*fy)*.52f*GuardianBodyScale;
 float walk=s.motionInitialized?s.moveBlend:s.moving?1.f:0;
 float bob=(creature_motion::sample(2,s.phase).bob*walk+std::sin(s.idleTime*2.1f)*.25f*(1-walk))*.5f;
 bob+=(guardian_gait::hipHeight(s.phase)-31-bob)*walk;
 const float height=(up+bob)*GuardianBodyScale;
 const V lean=e.hitLean();
 dx+=height*lean.x;dy+=height*lean.y;
 return {e.pos+V{dx/80+dy/40,-dx/80+dy/40},height};
}
static BoulderSocket boulderHand(const Enemy& e,float progress){
 // Central boulder socket shared by both grips, rendering, shadows and release.
 auto pose=guardian_motion::sample(progress);return guardianSocket(e,0,pose.rockForward,pose.rockUp);
}
// The combat sweep needs the same endpoint as the movement pass. Predict
// without consuming the impulse or moving the actual player.
V knockbackEnd(float dt)const{
 // Sand and roots pin the hero while the impulse continues to decay.
 // Only its remaining portion can displace the hero after release.
 const float bound=immobilizedTime();
 if(heroKnockbackRemaining<=bound||dt<=bound)return player;
 const float from=(heroKnockbackRemaining-bound)/BoulderKnockbackDuration;
 const float to=std::max(0.f,heroKnockbackRemaining-dt)/BoulderKnockbackDuration;
 // Exact integral of a linearly slowing impulse; small collision steps also
 // respect chests and map edges without tunnelling through narrow scenery.
 V delta=heroKnockback*(from*from-to*to);
 int steps=std::max(1,int(std::ceil(length(delta)/.04f)));
 // The saved impulse is an authored world-XY displacement, not walking
 // speed. Sample ground height at the destination without shortening the
 // impulse on slopes or making its range depend on simulation frequency.
 V at=player;
 for(int i=0;i<steps;i++)at=travelEnd(at,delta*(1.f/steps),terrain_height::Travel::PlanarImpulse);
 return at;
}
float updateHeroKnockback(float dt){
 if(!knockedBack()||dt<=0)return 0;
 const float lockedTime=std::min(dt,std::max(heroKnockdownRemaining,heroKnockbackRemaining));
 tickActionTimer(heroKnockdownRemaining,dt);
 player=knockbackEnd(dt);
 heroKnockbackRemaining=std::max(0.f,heroKnockbackRemaining-dt);
 if(heroKnockbackRemaining<.00001f)heroKnockbackRemaining=0;
 if(!knockedBack()){heroKnockback={};heroKnockdownFacing=0;}
 return lockedTime;
}
bool updateGuardianThrow(Enemy& e,float dt,bool visible,float distanceToPlayer){
 if(e.type!=StoneGuardianType||!e.alive||(location!=WorldLocation::Forest&&!testSummon(e.id)))return false;
 if(visible)e.boulderCd=std::max(0.,e.boulderCd-dt);
 if(e.boulderWindup>0){
  // Track the live hero through the lift, including displacement from a prior hit.
  // Commit only at release; the airborne projectile never homes.
  e.boulderTarget=player;e.animation.face(player.x-e.pos.x,player.y-e.pos.y);
  e.boulderWindup=std::max(0.f,e.boulderWindup-dt);
  if(e.boulderWindup<.00001f){
   e.boulderWindup=0;e.boulderRecovery=BoulderRecovery;e.boulderCd=BoulderCooldown;
   if(!dead()&&boulders.size()<MaxBoulders){
    auto socket=boulderHand(e,BoulderWindup/(BoulderWindup+BoulderRecovery));
    float flight=std::max(BoulderMinFlight,distance(socket.ground,e.boulderTarget)/BoulderSpeed);
    boulders.push_back({socket.ground,e.boulderTarget,socket.ground,0,flight,socket.height,socket.height,BoulderDamage,e.id});
    e.boulderThrows++;sound(Cue::GuardianThrow,e.pos);
   }
  }
  return true;
 }
 if(e.boulderRecovery>0){tickActionTimer(e.boulderRecovery,dt);return e.boulderRecovery>0;}
 if(dt>0&&visible&&distanceToPlayer>=BoulderMinRange-ImpactEdge&&distanceToPlayer<=BoulderMaxRange+ImpactEdge&&e.boulderCd<=ContactEpsilon&&e.windup<=0&&e.strike<=0
    &&boulders.size()<MaxBoulders&&clearEnemySegment(e.pos,player,BoulderRadius)){
  e.boulderTarget=player;e.boulderWindup=BoulderWindup;e.animation.face(player.x-e.pos.x,player.y-e.pos.y);
  e.behavior=EnemyBehavior::Chase;e.patrolGoalActive=false;e.patrolBlocked=0;e.patrolWait=.7f;
  sound(Cue::StoneAttack,e.pos);return true;
 }
 return false;
}
static V stoneImpulse(V away,V incoming,float proximity){
 if(length(away)<.001f)away=incoming;
 if(length(away)<.001f)away={1,0};
 return normalized(away)*(BoulderKnockbackDistance*(1-.6f*std::clamp(proximity/BoulderKnockbackRadius,0.f,1.f)));
}
static V consumeStonePush(Enemy& e,float dt){
 const float before=e.stonePushLeft/BoulderKnockbackDuration;
 tickActionTimer(e.stonePushLeft,dt);
 const float after=e.stonePushLeft/BoulderKnockbackDuration;
 const auto delta=e.stonePush*(before*before-after*after);
 if(!e.stonePushLeft)e.stonePush={};
 return delta;
}
void pushFromBoulder(const StonePulse& pulse){
 for(auto& e:enemies){
  if(!e.alive||e.id==pulse.owner||e.owlOverhead())continue;
  const V away=e.pos-pulse.center;
  const float proximity=length(away);
  if(proximity>BoulderKnockbackRadius+RollSpeed*ContactEpsilon||!clearEnemySegment(pulse.center,e.pos,0))continue;
  e.stonePush=stoneImpulse(away,pulse.incoming,proximity);
  e.stonePushLeft=BoulderKnockbackDuration;
  e.recoil=e.strideRemainder={};e.detour={};
  // Break the current action without dealing damage or deleting shots in flight.
  e.windup=e.strike=e.boulderWindup=e.eruptionWindup=e.sandCastPulse=0;
  e.varkhorPunch={};e.keeperPunchAim={};
  e.endAbility();
  if(e.chargeBusy()){
   e.boarChargeCd=std::max(e.boarChargeCd,double(BoarChargeFirstDelay));
   e.boarWindup=e.boarRush=0;endChargeRecovery(e);
  }
 }
}
void updateBoulders(float dt,V playerBefore,bool wasRolling=false,float rollElapsed=0,CombatStep* combat=nullptr){
 if(dt<=0||boulders.empty())return;
 for(size_t i=0;i<boulders.size();){
  auto& b=boulders[i];float elapsed=std::min(dt,std::max(0.f,b.duration-b.age));
  float next=std::min(b.duration,b.age+elapsed),progress=std::clamp(next/b.duration,0.f,1.f);
  V end=b.origin+(b.target-b.origin)*progress,delta=end-b.pos;
  // The hero can duck behind cover while the guardian is tracking a
  // throw. Keep the release check and the flying rock on the same solids.
  const float block=solidContact(b.pos,delta,BoulderRadius);
  if(block<=1||next>=b.duration-.00001f){
   const bool blocked=block<=1;V impact=blocked?b.pos+delta*block:b.target;float impactTime=elapsed*(blocked?block:1);
   float amount=b.damage;V incoming=end-b.origin;bool dodged=wasRolling&&rollProtects(rollElapsed+impactTime);
   if(!blocked){
    const StonePulse pulse{impact,incoming,b.owner};
    if(combat)combat->stonePulses.push_back(pulse);
    else pushFromBoulder(pulse);
   }
   boulders.erase(boulders.begin()+i);
   if(boulderImpacts.size()<MaxBoulderImpacts)boulderImpacts.push_back({impact});sound(Cue::GuardianCrash,impact);
   // Interpolate the actual hero movement at landing, independent of FPS.
   V heroAtImpact=playerBefore+(player-playerBefore)*std::clamp(impactTime/dt,0.f,1.f);
   // Sliding around a corner can put the chord between two legal poses inside it.
   if(!walkable(heroAtImpact))heroAtImpact=player;
   const float proximity=distance(heroAtImpact,impact);
   // The pulse includes its rim. A split stride on a slope can round the
   // same landing to either side. Use the existing contact-time tolerance
   // expressed as a distance, for both concentric circles.
   constexpr float edge=RollSpeed*ContactEpsilon;
   if(!blocked&&!dead()&&proximity<=BoulderKnockbackRadius+edge&&clearEnemySegment(impact,heroAtImpact,0)){
    if(dodged){sound(Cue::Dodge,player);effects.push_back({player,"UNIK",.65f,3});}
    else{
     V away=heroAtImpact-impact;
     if(length(away)<.001f)away=incoming;
     if(length(away)<.001f)away={1,0};
     if(combat)combat->interrupt(impactTime);
     if(proximity<=BoulderImpactRadius+edge)
      applyEnemyHit(combat,{impactTime,amount,heroAtImpact,0,away,DamageType::Physical,DamageSource::Boss});
     if(!dead()){
      clearHeroHitReaction();
      heroKnockback=stoneImpulse(away,incoming,proximity);
      heroKnockbackRemaining=BoulderKnockbackDuration;heroKnockdownRemaining=HeroKnockdownDuration;
      // Older saves can still carry an unwrapped heading at the moment of impact.
      const float heading=animation.facingInitialized?animation.facingAngle:int(animation.direction)*AnimationPi/4;
      heroKnockdownFacing=std::remainder(heading,2*AnimationPi);
      player=heroAtImpact;travelRemainder={};
      facing=normalized(away)*-1;animation.face(facing.x,facing.y);animation.targetAngle=std::atan2((facing.x+facing.y)*.5f,facing.x-facing.y);
      cancelBow();rollRemaining=0;swing=0;swingStrong=false;animation.moving=false;animation.stopSprint();stepDistance=0;
      hurt=BoulderKnockbackDuration;updateHeroKnockback(std::max(0.f,dt-impactTime));
     }
    }
   }
  }else{
   // The bottom of the visible stone reaches the ground at impact, rather
   // than its centre sinking through the terrain before the fracture starts.
   b.age=next;b.pos=end;b.height=guardian_break::RestHeight+(1-progress)*(b.startHeight-guardian_break::RestHeight)+std::sin(progress*3.14159265f)*40;i++;
  }
 }
}
