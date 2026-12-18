// Included in Game. Only lives on the stack for one update. The clocks in
// Game already describe the end of the step when we test swept contacts.
struct IncomingHit {
 float elapsed,amount;
 V at;
 float hurtTime;
 V away;
 DamageType type;
 DamageSource source;
 float multiplier=1.f; // Charges scale the hit after armor.
};
struct CombatStep {
 double attack,fury,defense,skin;
 bool held;
 float guardReady,interrupted;
 std::vector<IncomingHit> contacts;
 void interrupt(float elapsed){interrupted=std::min(interrupted,elapsed);}
 // A simultaneous hit still sees the guard or roll already in progress.
 // Use the same tolerance as windups, independent of enemy iteration order.
 bool beforeInterruption(float elapsed)const{return elapsed<=interrupted+.00001f;}
};
struct ImpactTime {
 const CombatStep* step;
 float elapsed;
 bool active(double remaining)const{return effectTimeLeft(remaining-elapsed)>0;}
};
// Active rushes have a committed velocity. combatWindow ends the segment
// at a stop or collision, so the projectile and the body share a time axis.
static V rushTravel(const Enemy& e,float elapsed){
 if(e.boarRush<=0||elapsed<=0)return {};
 return e.boarDirection*(chargeProfile(e.type).speed*std::min(e.boarRush,elapsed));
}
static V targetAt(const Enemy& e,ImpactTime when){return e.pos+rushTravel(e,when.step?when.elapsed:0.f);}
struct ShotStep {float travel,span,rushSpan;V delta;};
template<class Shot>
static ShotStep shotStep(const Shot& shot,float dt,bool movingTargets){
 const float travel=projectileTravel(shot.remaining,shot.velocity,dt);
 const float speed=length(shot.velocity),span=speed>0?std::min(dt,travel/speed):0.f;
 return {travel,span,movingTargets?span:0.f,normalized(shot.velocity)*travel};
}
// Swept attacks interpolate the hero's travel over one simulation step.
// Stop at a change of motion so that, for example, the last metres of a
// roll are not averaged together with a walk in the opposite direction.
float combatWindow(float remaining,V input,bool running)const{
 float end=remaining;
 auto cut=[&](float at){if(at>.00001f&&at+.00001f<end)end=at;};
 cut(rollRemaining);
 // A tap queues the release until the minimum draw. The rest of that
 // frame already belongs to the flying arrow and its cooldown.
 if(bowReleaseQueued)cut(BowMinDrawTime-bowDrawTime);
 cut(std::max({sandPrisonRemaining,marshRootsRemaining-MarshRootsFade,
               heroKnockbackRemaining,heroKnockdownRemaining}));
 for(const auto& b:boulders)cut(b.duration-b.age);
 // A lethal blow cannot erase a hit the opponent had already landed.
 // Only split a contested step at an actual attack or control boundary.
 const bool contested=swing>0||!arrows.empty()||!fireballs.empty()||rain.waveDamage>0||
                      (shieldHeld&&!boulders.empty());
 bool rushing=false;
 if(contested)for(const auto& f:fissures)if(!f.struck)cut(f.delay-f.age);
 if(contested||inDesert()||inVolcano()||inMarsh()||developerSession)for(const auto& e:enemies)if(e.alive){
  // Newly launched shots enter the sweep in the next substep. Keep their
  // release time and aim independent of frame duration, even without a counterattack.
  if(contested||(e.windup>0&&usesCinders(e)))cut(e.windup);
  if(!contested&&e.type==SandCobraType&&e.abilityAge>=0&&!(e.abilityMask&1))
   cut(e.abilityProfile().windup-e.abilityAge);
  if(contested){
   cut(e.boarWindup);cut(e.boarRush);
   rushing|=e.boarRush>0;
   if(e.type==CopperOwl&&e.owlFlight==ridge::Flight::Dive)cut(ridge::duration(e.owlFlight)-e.owlClock);
   if(e.abilityAge>=0){
    const float impact=e.abilityProfile().windup-e.abilityAge;
    cut(impact);
    if(e.activeAbility()==EnemyAbility::EmberBreath){cut(impact+.35f);cut(impact+.70f);}
   }
  }
  if(e.type==DesertBossType&&(inDesert()||testSummon(e.id))&&e.sandPrisonCd<end&&canSeePlayer(e))
   cut(float(e.sandPrisonCd));
  if(e.keeperRootsCasting&&!e.abilityMask&&e.abilityAge>=0)
   cut(MarshRoots.windup-e.abilityAge);
 }
 // A caster's outstanding bolts disappear on death. When both sides
 // attack, give a bolt that is already arriving its turn first. This
 // predicts a boundary only: the actual sweep still checks terrain.
 if(contested&&end>0&&(rushing||!cinders.empty()||!venomGlobs.empty())){
  V motion{};
  if(!heroImmobilized()&&!knockedBack()){
   if(rolling())motion=rollDirection*(RollSpeed*end);
   else if(length(input)>.001f)motion=normalized(input)*walkDistance(end,end,canSprintNow(),running);
   if(length(motion)>0)motion=travelEnd(player,motion)-player;
  }
  const float span=end;
  if(rushing)for(const auto& e:enemies)if(e.alive&&e.boarRush>0){
   const V delta=e.boarDirection*(chargeProfile(e.type).speed*span);
   const float wall=chargeObstacleTime(e,delta);
   if(wall<=1)cut(wall*span+.00002f);
   if(!e.boarHit){
    const float t=segmentCircle(e.pos-player,delta-motion,{},e.radius()+HeroBodyRadius);
    if(t<=1&&t<=wall)cut(t*span+.00002f);
   }
  }
  auto approaching=[&](const auto& shot){
   const float t=segmentCircle(shot.pos-player,shot.velocity*span-motion,{},.42f);
   if(t<=1&&t*span*length(shot.velocity)<=shot.remaining)
    cut(t*span+.00002f); // Cross the contact despite rounded world positions.
  };
  for(const auto& shot:cinders)approaching(shot);
  for(const auto& shot:venomGlobs)approaching(shot);
 }
 // A projectile can outlive a weapon change or overlap another spell.
 // Resolve the first contact before re-testing the surviving targets.
 const auto shots=arrows.size()+fireballs.size();
 if(shots>1||(shots&&(swing>0||rain.waveDamage>0))){
  const float span=end;
  for(const auto& arrow:arrows){
   const auto path=shotStep(arrow,span,true);
   for(const auto& e:enemies)if(e.alive){
    const float t=arrowContact(arrow,path,e);
    if(t<=1)cut(t*path.span+.00002f);
   }
  }
  for(const auto& ball:fireballs){
   const auto path=shotStep(ball,span,true);
   const float t=spellContact(ball,path);
   if(t<=1||path.travel>=ball.remaining)cut(std::min(1.f,t)*path.span+.00002f);
  }
 }
 if(swing>0&&rain.waveDamage>0){
  const auto style=activePowerMelee();
  const auto strikes=strikeTimes(style);
  for(float at:{strikes.first,strikes.second})
   if(at>0)cut((swing-(meleeDuration-at))/powerAttackRate(style));
 }
 return end;
}
bool canEvadeAt(ImpactTime when)const{
 // A binding applied at the end of the step cannot undo an earlier dodge.
 if(when.step&&when.step->interrupted<1.f)return when.step->beforeInterruption(when.elapsed);
 return !heroImmobilized();
}
CombatStep beginCombatStep()const{
 const float ready=std::max({swing/powerAttackRate(activePowerMelee()),rollRemaining,
                            heroKnockbackRemaining,heroKnockdownRemaining,
                            sandPrisonRemaining,marshRootsRemaining-MarshRootsFade});
 return {attackSeconds,enchantmentTime(Spell::Fury),defenseSeconds,enchantmentTime(Spell::StoneSkin),
         shieldHeld&&!bowDrawing&&shieldDurability(equipment[2])>0,ready,1.f,{}};
}
bool furyActive(ImpactTime when)const{
 return when.step?when.active(when.step->fury):enchantmentTime(Spell::Fury)>0;
}
bool guardAt(ImpactTime when)const{
 if(!when.step)return guarding();
 return when.step->held&&shieldDurability(equipment[2])>0&&
        when.elapsed+.000001f>=when.step->guardReady&&when.step->beforeInterruption(when.elapsed);
}
void applyEnemyHit(const CombatStep* step,const IncomingHit& hit){
 const ImpactTime when{step,hit.elapsed};
 takeMonsterDamage(incomingDamage(hit.amount,hit.type,when)*hit.multiplier,hit.at,hit.hurtTime,
                   hit.away,hit.type,hit.source,when);
}
void enemyContact(CombatStep* step,const IncomingHit& hit){
 if(!step||!step->held){applyEnemyHit(step,hit);return;}
 // Projectiles, swings and charges are detected in separate passes. In a
 // guard the first contact can break the shield and change armor for the
 // next one. Keep equal-time contacts stable and avoid sorting empty frames.
 auto& hits=step->contacts;
 auto next=std::upper_bound(hits.begin(),hits.end(),hit.elapsed,
                            [](float at,const IncomingHit& other){return at<other.elapsed;});
 hits.insert(next,hit);
}
