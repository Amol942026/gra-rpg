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
    // Keep the stone in the animated grip. Time its flight from the
    // reach of the extended arms along the aim line, so a last turn
    // or hit reaction cannot change the dodge or recovery window.
    constexpr float reach=guardian_motion::Release.rockForward*GuardianBodyScale*1.41421356f/80.f;
    const float flight=std::max(BoulderMinFlight,(distanceToPlayer-reach)/BoulderSpeed);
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
   const int owner=b.owner;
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
     // On a direct hit use the planted thrower's axis. The animated
     // hand may still be turning as the stone leaves it, which used
     // to deflect an identical knockback differently in a long frame.
     if(length(away)<.001f&&owner>=0){
      for(const auto& e:enemies)if(e.id==owner&&e.type==StoneGuardianType&&e.boulderRecovery>0){
       away=impact-e.pos;
       break;
      }
     }
     if(length(away)<.001f)away=incoming;
     if(length(away)<.001f)away={1,0};
     if(combat)combat->interrupt(impactTime);
     if(proximity<=BoulderImpactRadius+edge)
      applyEnemyHit(combat,{impactTime,amount,heroAtImpact,0,away,DamageType::Physical,DamageSource::Boss});
     if(!dead()){
      clearHeroHitReaction();
      heroKnockback=normalized(away)*(BoulderKnockbackDistance*(1-.6f*std::clamp(proximity/BoulderKnockbackRadius,0.f,1.f)));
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
