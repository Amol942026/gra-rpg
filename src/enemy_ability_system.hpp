#pragma once
// Included within Game. No random draws: loot and combat-critical RNG streams
// remain independent of ability timing, particles and terrain projection.
static void faceEnemyAbility(Enemy& e){
 const V d=e.abilityDirection;e.animation.faceAim(d.x,d.y,smoothEnemyTurn(e.type));
}
void cancelEnemyAbilities(){
 clearMarshRoots();
 venomGlobs.clear();
 for(auto& e:enemies){
  if(e.abilityAge>=0&&!e.keeperRootsCasting)e.abilityCd=std::max(e.abilityCd,1.2);
  e.endAbility();
 }
}
bool enemyAbilityAvailable(const Enemy& e)const{
 return enemyAbilityRealm(e.type,location)||(testSummon(e.id)&&enemyAbility(e.type)!=EnemyAbility::None);
}
bool canAimEnemyAbility(const Enemy& e,V from,V target)const{
 const auto kind=enemyAbility(e.type);
 if(kind==EnemyAbility::LunarPollen&&!insideLunarPollen(from,normalized(target-from),target,ImpactEdge))return false;
 return clearEnemyAbilityLane(kind,from,target);
}
// Cast, flight and rendering must use one ray. Reconstructing its
// direction from a rounded world endpoint can slip past a tangent post.
bool clearShardRay(V from,V dir,float reach)const{
 return shotObstruction(from,dir,ShardCoverPadding,true,{},reach)>1&&
        clearEnemyTerrain(from,from+dir*reach,ShardCoverPadding);
}
bool clearEnemyAbilityLane(EnemyAbility kind,V from,V target)const{
 if(kind==EnemyAbility::VenomFan)return clearIncomingRay(from,target,VenomSpeed,VenomCoverPadding);
 if(kind==EnemyAbility::ShardVolley)return clearShardRay(from,normalized(target-from),distance(from,target));
 return clearEnemySegment(from,target,AreaCoverPadding);
}
// The target may be standing in a corner where the creature cannot fit
// close enough for melee. Use a valid firing position while the ability
// recharges. prepareEnemyAbility still controls timing, sight and range.
bool approachEnemyAbility(Enemy& e,float dt,V& velocity)const{
 if(!enemyAbilityAvailable(e)||dt<=0)return false;
 const auto& spec=enemyAbilityProfile(e.type);
 const V delta=player-e.pos;
 const float d=length(delta);
 if(d<spec.minRange)return false;
 const float advance=d<=spec.maxRange?0.f:d-(spec.maxRange-.001f);
 const V at=e.pos+normalized(delta)*advance;
 if(!canAimEnemyAbility(e,at,player)||(advance>0&&!clearEnemySegment(e.pos,at,e.radius())))return false;
 e.behavior=EnemyBehavior::Chase;e.patrolGoal=player;e.patrolGoalActive=true;
 e.patrolWait=pursuitMemory(e);
 velocity=advance>.001f?chaseVelocity(e,at-e.pos,std::min(enemySpeed(e.type),advance/dt),dt,true):V{};
 return true;
}
bool startEnemyAbility(Enemy& e,V target,float range,bool bound,StrideStart* pending=nullptr){
 // The last step of a cooldown can round to either side of the trigger radius.
 const auto inRange=[&](const EnemyAbilityProfile& p){return range>=p.minRange-ImpactEdge&&range<=p.maxRange+ImpactEdge;};
 const bool roots=e.type==BellKeeper&&e.keeperRootsCd<=ContactEpsilon&&!bound&&
                  !dead()&&inRange(MarshRoots)&&walkable(target);
 const auto& spec=enemyAbilityProfile(e.type);
 if(!roots&&(!inRange(spec)||e.abilityCd>ContactEpsilon))return false;
 const V aim=normalized(target-e.pos);if(length(aim)<.5f)return false;
 // Start only from a viable firing position. Once committed, keep the old
 // aim so the player can still step between patches or take cover.
 if(!roots&&!canAimEnemyAbility(e,e.pos,target))return false;
 // A projectile already in flight may kill this caster before recovery
 // finishes. Reserve the stance, but commit only after the impact.
 if(pending){pending->aimAfterMove=true;return true;}
 e.abilityDirection=aim;
 e.keeperRootsCasting=roots;
 if(roots){e.keeperRootsTarget=target;e.keeperRootsCd=MarshRoots.cooldown;}
 else e.abilityCd=spec.cooldown;
 e.abilityAge=e.abilityAgeCarry=0;e.abilityMask=0;e.abilityCasts++;e.behavior=EnemyBehavior::Chase;e.patrolGoalActive=false;e.patrolBlocked=0;e.recoil={};
 faceEnemyAbility(e);return true;
}
struct AbilityOpening {V hero;bool recovering,bound,canChase,waitForShots=false;};
bool prepareEnemyAbility(Enemy& e,float dt,bool visible,float range,AbilityOpening opening,StrideStart& stride){
 if(!enemyAbilityAvailable(e))return false;
 const auto tick=[&](){
  tickActionTimer(e.abilityCd,dt);
  if(e.type==BellKeeper)tickActionTimer(e.keeperRootsCd,dt);
 };
 // If the whole slice counts toward the windup, lock the aim before the
 // hero moves. Using the end position would give a long frame extra tracking.
 const auto ready=[&](){return e.abilityCd<=ContactEpsilon||(e.type==BellKeeper&&e.keeperRootsCd<=ContactEpsilon);};
 const bool casting=e.abilityBusy();
 if(ready()&&dt>0&&!opening.recovering&&!casting&&e.windup<=0){
  const V heroFrom=opening.hero;
  const bool still=heroFrom.x==player.x&&heroFrom.y==player.y;
  if((still?visible:canSeePlayer(e,heroFrom))&&
     startEnemyAbility(e,heroFrom,still?range:distance(e.pos,heroFrom),opening.bound)){
   tick();
   return true;
  }
 }
 if(visible||casting)tick();
 if(casting){
  if(dt<=0||e.abilityAge+dt+ContactEpsilon<e.abilityProfile().duration())return true;
  e.endAbility();
 }
 // Finishing recovery, coming into view or stepping into range gives the
 // caster a target now. The prior interval cannot shorten the warning.
 if(dt<=0||!visible||e.windup>0||e.strike>0||e.attack>0)return false;
 if(!casting&&opening.canChase){
  // Let a pursuer finish the stride that consumed the last of its cooldown.
  // Aim from the actual landing, including any slide or crowd displacement.
  stride.aimAfterMove=ready();
  return false;
 }
 if(!startEnemyAbility(e,player,range,heroImmobilized(),opening.waitForShots?&stride:nullptr))return false;
 stride.committedAtEnd=true;
 return true;
}
bool prepareEnemyAbility(Enemy& e,float dt,bool visible,float range){
 StrideStart start{e.pos};
 return prepareEnemyAbility(e,dt,visible,range,{player,e.strike>0||e.attack>0,heroImmobilized(),false},start);
}
void enemyAbilityDamage(float amount,DamageType type,V at,bool wasRolling,float rollAge,float impactTime,V away={},DamageSource source=DamageSource::Monster,CombatStep* combat=nullptr){
 if(dead())return;
 if(wasRolling&&canEvadeAt({combat,impactTime})&&rollProtects(rollAge+impactTime)){sound(Cue::Dodge,at);effects.push_back({at,"UNIK",.65f,3});return;}
 enemyContact(combat,{impactTime,amount,at,.25f,away,type,source});
}
// A travelling wave or shard can strike part-way through its active phase.
// Use one sweep for scheduling competing hits and for applying the hit after
// movement. The caster normally stays planted but can be displaced by a crowd.
struct WaveContact {float elapsed=-1;V at{},away{};};
static bool travellingWave(const Enemy& e){
 const auto kind=e.activeAbility();
 return !e.abilityMask&&(kind==EnemyAbility::ShardVolley||kind==EnemyAbility::CopperWave);
}
WaveContact waveContact(const Enemy& e,float dt,V casterFrom,V casterTo,V heroFrom,V heroTo)const{
 const auto& spec=e.abilityProfile();
 const float before=e.abilityAge,after=before+dt;
 if(dt<=0||after<spec.windup||before>=spec.windup+spec.active)return {};
 const float a=std::max(before,spec.windup),b=std::min(after,spec.windup+spec.active);
 const float from=(a-before)/dt,to=(b-before)/dt;
 const V rootA=casterFrom+(casterTo-casterFrom)*from,rootB=casterFrom+(casterTo-casterFrom)*to;
 const V heroA=heroFrom+(heroTo-heroFrom)*from,heroB=heroFrom+(heroTo-heroFrom)*to;
 if(e.activeAbility()==EnemyAbility::ShardVolley){
  const float speed=(ShardReach-ShardOrigin)/spec.active;
  const float radiusA=ShardOrigin+(a-spec.windup)*speed,radiusB=ShardOrigin+(b-spec.windup)*speed;
  float earliest=2;
  for(float angle:ShardAngles){
   const V dir=rotateAbilityDirection(e.abilityDirection,angle);
   // A shard may just skim the hero or end exactly at the outer edge.
   // Preserve the entry time and use the same contact tolerance as arrows.
   const V start=(rootA-heroA)+dir*radiusA,travel=(rootB-rootA)+dir*(radiusB-radiusA);
   const float t=shotContact(start,travel,HeroBodyRadius+ShardThickness,
                             b>=spec.windup+spec.active,{},1,heroB-heroA);
   if(t<earliest&&t<=1&&clearShardRay(rootA+(rootB-rootA)*t,dir,radiusA+(radiusB-radiusA)*t))earliest=t;
  }
  if(earliest>1)return {};
  return {(a-before)+(b-a)*earliest,heroA+(heroB-heroA)*earliest,e.abilityDirection};
 }
 const float radius=copperWaveRadius((a-spec.windup)/spec.active);
 const float growth=copperWaveRadius((b-spec.windup)/spec.active)-radius;
 const V advance=heroB-heroA,shift=rootB-rootA;
 auto clear=[&](float t){return clearEnemySegment(rootA+shift*t,heroA+advance*t,AreaCoverPadding);};
 auto exposed=[&](float first,float last){
  if(clear(first))return first;
  if(first>=last||(advance.x==0&&advance.y==0&&shift.x==0&&shift.y==0))return 2.f;
  // A post can block just the front of the wave. Find the first
  // exposed point while the band still overlaps the moving hero.
  if(!clear(last)){
   last=(first+last)*.5f;
   if(!clear(last))return 2.f;
  }
  while((last-first)*(b-a)>ContactEpsilon){
   const float mid=(first+last)*.5f;
   if(clear(mid))last=mid;else first=mid;
  }
  return last;
 };
 const float t=expandingWaveContact(heroA-rootA,advance-shift,radius,growth,.16f+HeroBodyRadius,exposed,
                                     ImpactEdge,b>=spec.windup+spec.active);
 if(t>1)return {};
 const V at=heroA+advance*t,origin=rootA+shift*t;
 return {(a-before)+(b-a)*t,at,at-origin};
}
void advanceEnemyAbility(Enemy& e,float dt,V casterBefore,V heroBefore,bool wasRolling,float rollAge,CombatStep* combat=nullptr){
 if(e.abilityAge<0||!e.alive||dt<=0)return;
 if(!enemyAbilityAvailable(e)){e.endAbility();return;}
 const auto& spec=e.abilityProfile();EnemyAbility kind=e.activeAbility();
 const double clock=double(e.abilityAge)+e.abilityAgeCarry+dt;
 const float before=e.abilityAge,after=float(clock);
 auto point=[&](float event){float t=std::clamp((event-before)/dt,0.f,1.f);return std::pair<V,V>{casterBefore+(e.pos-casterBefore)*t,heroBefore+(player-heroBefore)*t};};
 if(kind==EnemyAbility::MarshRoots&&e.abilityMask==0&&after+ContactEpsilon>=spec.windup){
  e.abilityMask=1;
  const V at=point(spec.windup).second;
  const float impact=std::clamp(spec.windup-before,0.f,dt);
  sound(Cue::KeeperRoots,e.keeperRootsTarget);
  if(!dead()&&!heroImmobilized()&&distance(at,e.keeperRootsTarget)<=MarshRootsRadius+ImpactEdge){
   if(wasRolling&&rollProtects(rollAge+impact)){
    sound(Cue::Dodge,at);effects.push_back({at,"UNIK",.65f,3});
   }else{
    e.abilityMask=3;
    if(combat)combat->interrupt(impact);
    bindMarshRoots();
   }
  }
 }
 if(travellingWave(e)){
  if(before<spec.windup&&after>=spec.windup)
   sound(kind==EnemyAbility::ShardVolley?Cue::ShardVolley:e.type==BellKeeper?Cue::KeeperToll:Cue::CopperWave,e.pos);
  const auto contact=waveContact(e,dt,casterBefore,e.pos,heroBefore,player);
  if(contact.elapsed>=0){
   e.abilityMask=1;
   enemyAbilityDamage(e.damage()*spec.damageScale,spec.damageType,contact.at,wasRolling,rollAge,
                      contact.elapsed,contact.away,enemyAttackSource(e.type),combat);
  }
 }
 if(kind==EnemyAbility::LunarPollen&&!e.abilityMask&&after+ContactEpsilon>=spec.windup){
  e.abilityMask=1;
  const auto [origin,hero]=point(spec.windup);
  sound(Cue::LunarPollen,origin);
  if(insideLunarPollen(origin,e.abilityDirection,hero,ImpactEdge)&&clearEnemySegment(origin,hero,AreaCoverPadding))
   enemyAbilityDamage(e.damage()*spec.damageScale,spec.damageType,hero,wasRolling,rollAge,
                      std::clamp(spec.windup-before,0.f,dt),e.abilityDirection,enemyAttackSource(e.type),combat);
 }
 if(kind==EnemyAbility::VenomFan&&!(e.abilityMask&1)&&after+ContactEpsilon>=spec.windup){
  e.abilityMask|=1;
  // Preserve the fraction of a tile lost at the mouth, just as on later
  // flight steps. Rounding the spawn can turn a clear shot into a graze.
  V mouth=point(spec.windup).first;
  FlightRemainder launch;
  launch.translate(mouth,e.abilityDirection*VenomSpeed,.5f/VenomSpeed);
  if(venomGlobs.size()<=21)for(float angle:{-.28f,0.f,.28f})
   venomGlobs.push_back({mouth,rotateAbilityDirection(e.abilityDirection,angle)*VenomSpeed,7.f,e.damage()*spec.damageScale,e.id,launch});
  sound(Cue::VenomCast,e.pos);
 }
 if(kind==EnemyAbility::ObsidianCleave&&!(e.abilityMask&1)&&after+ContactEpsilon>=spec.windup){
  e.abilityMask|=1;auto [origin,hero]=point(spec.windup);
  if(insideEnemyCleave(hero-origin,e.abilityDirection,ImpactEdge)&&clearEnemySegment(origin,hero,AreaCoverPadding))
   enemyAbilityDamage(e.damage()*spec.damageScale,spec.damageType,hero,wasRolling,rollAge,std::clamp(spec.windup-before,0.f,dt),hero-origin,enemyAttackSource(e.type),combat);
  sound(Cue::ObsidianCleave,e.pos);
 }
 if(kind==EnemyAbility::EmberBreath)for(int pulse=0;pulse<3;pulse++){
  float event=spec.windup+pulse*.35f;if((e.abilityMask&(1<<pulse))||after+ContactEpsilon<event)continue;e.abilityMask|=1<<pulse;auto [origin,hero]=point(event);
  if(insideEmberBreath(hero-origin,e.abilityDirection,ImpactEdge)&&clearEnemySegment(origin,hero,AreaCoverPadding))
   enemyAbilityDamage(e.damage()*spec.damageScale/3,spec.damageType,hero,wasRolling,rollAge,std::clamp(event-before,0.f,dt),e.abilityDirection,enemyAttackSource(e.type),combat);
  if(pulse==0)sound(Cue::FireBreath,origin);
 }
 e.abilityAge=after;e.abilityAgeCarry=float(clock-after);
 if(e.abilityAge>=spec.duration())e.endAbility();
}
void updateVenomGlobs(float dt,V heroBefore,bool wasRolling,float rollAge,CombatStep* combat=nullptr){
 if(venomGlobs.empty()||dt<=0)return;
 // The central shot can arrive before either side shot. Resolve a fan
 // once, at its earliest unoccluded contact, even across a guard change.
 struct FanHit {int owner;float elapsed,damage;V at,velocity;};
 std::vector<FanHit> hits;
 auto findFan=[&](int owner){
  return std::find_if(hits.begin(),hits.end(),[&](const FanHit& h){return h.owner==owner;});
 };
 for(auto& glob:venomGlobs){
  const auto [step,speed,obstacle,contact,heroTravel]=incomingFlight(glob,heroBefore,dt,VenomCoverPadding,combat);
  const bool hit=contact<=1&&contact<=obstacle;
  if(hit){
   const FanHit next{glob.owner,step*contact,glob.damage,heroBefore+heroTravel*contact,glob.velocity};
   auto fan=findFan(glob.owner);
   if(fan==hits.end())hits.push_back(next);
   else if(next.elapsed<fan->elapsed)*fan=next;
   continue;
  }
  glob.flight.advanceTime(glob.pos,glob.remaining,glob.velocity,speed,step);
  if(obstacle<=1||glob.pos.x<MapWalkMin||glob.pos.y<MapWalkMin||glob.pos.x>MapWalkMax||glob.pos.y>MapWalkMax)glob.remaining=0;
 }
 for(const auto& hit:hits)
  enemyAbilityDamage(hit.damage,DamageType::Magic,hit.at,wasRolling,rollAge,hit.elapsed,hit.velocity,DamageSource::Monster,combat);
 venomGlobs.erase(std::remove_if(venomGlobs.begin(),venomGlobs.end(),[&](const VenomGlob& glob){
  return glob.remaining<=.00001f||findFan(glob.owner)!=hits.end();
 }),venomGlobs.end());
}
