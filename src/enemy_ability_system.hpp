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
  if(e.abilityAge>=0&&!e.keeperRootsCasting)e.abilityCd=std::max(e.abilityCd,1.2f);
  e.endAbility();
 }
}
bool enemyAbilityAvailable(const Enemy& e)const{
 return enemyAbilityRealm(e.type,location)||(testSummon(e.id)&&enemyAbility(e.type)!=EnemyAbility::None);
}
bool prepareEnemyAbility(Enemy& e,float dt,bool visible,float range){
 if(!enemyAbilityAvailable(e))return false;
 if(visible||e.abilityAge>=0){
  e.abilityCd=std::max(0.f,e.abilityCd-dt);
  if(e.type==BellKeeper)e.keeperRootsCd=std::max(0.f,e.keeperRootsCd-dt);
 }
 if(e.abilityAge>=0)return true;
 if(dt<=0||!visible||e.windup>0||e.strike>0||e.attack>0)return false;
 const auto inRange=[&](const EnemyAbilityProfile& p){return range>=p.minRange&&range<=p.maxRange;};
 const bool roots=e.type==BellKeeper&&e.keeperRootsCd<=.00001f&&!heroImmobilized()&&
                  !dead()&&inRange(MarshRoots)&&walkable(player);
 const auto& spec=enemyAbilityProfile(e.type);
 if(!roots&&(!inRange(spec)||e.abilityCd>.00001f))return false;
 const V aim=normalized(player-e.pos);if(length(aim)<.5f)return false;
 // Start only from a viable firing position. Once committed, keep the old
 // aim so the player can still step between patches or take cover.
 if(!roots){
  const auto kind=enemyAbility(e.type);
  if(kind==EnemyAbility::LunarPollen&&!insideLunarPollen(e.pos,aim,player))return false;
  if(kind==EnemyAbility::VenomFan){
   if(solidContact(e.pos,player-e.pos,VenomCoverPadding)<=1)return false;
  }else if(!clearEnemySegment(e.pos,player,kind==EnemyAbility::ShardVolley?ShardCoverPadding:AreaCoverPadding))return false;
 }
 e.abilityDirection=aim;
 e.keeperRootsCasting=roots;
 if(roots){e.keeperRootsTarget=player;e.keeperRootsCd=MarshRoots.cooldown;}
 else e.abilityCd=spec.cooldown;
 e.abilityAge=0;e.abilityMask=0;e.abilityCasts++;e.behavior=EnemyBehavior::Chase;e.patrolGoalActive=false;e.patrolBlocked=0;e.recoil={};
 faceEnemyAbility(e);return true;
}
void enemyAbilityDamage(float amount,DamageType type,V at,bool wasRolling,float rollAge,float impactTime,V away={},DamageSource source=DamageSource::Monster,CombatStep* combat=nullptr){
 if(dead())return;
 if(wasRolling&&canEvadeAt({combat,impactTime})&&rollProtects(rollAge+impactTime)){sound(Cue::Dodge,at);effects.push_back({at,"UNIK",.65f,3});return;}
 enemyContact(combat,{impactTime,amount,at,.25f,away,type,source});
}
void advanceEnemyAbility(Enemy& e,float dt,V casterBefore,V heroBefore,bool wasRolling,float rollAge,CombatStep* combat=nullptr){
 if(e.abilityAge<0||!e.alive||dt<=0)return;
 if(!enemyAbilityAvailable(e)){e.endAbility();return;}
 const auto& spec=e.abilityProfile();EnemyAbility kind=e.activeAbility();float before=e.abilityAge,after=before+dt;
 auto point=[&](float event){float t=std::clamp((event-before)/dt,0.f,1.f);return std::pair<V,V>{casterBefore+(e.pos-casterBefore)*t,heroBefore+(player-heroBefore)*t};};
 if(kind==EnemyAbility::MarshRoots&&e.abilityMask==0&&after+.000001f>=spec.windup){
  e.abilityMask=1;
  const V at=point(spec.windup).second;
  const float impact=std::clamp(spec.windup-before,0.f,dt);
  sound(Cue::KeeperRoots,e.keeperRootsTarget);
  if(!dead()&&!heroImmobilized()&&distance(at,e.keeperRootsTarget)<=MarshRootsRadius){
   if(wasRolling&&rollProtects(rollAge+impact)){
    sound(Cue::Dodge,at);effects.push_back({at,"UNIK",.65f,3});
   }else{
    e.abilityMask=3;
    if(combat)combat->interrupt(impact);
    bindMarshRoots();
   }
  }
 }
 if(kind==EnemyAbility::ShardVolley&&!e.abilityMask&&after>=spec.windup&&before<spec.windup+spec.active){
  const float a=std::max(before,spec.windup),b=std::min(after,spec.windup+spec.active);
  const auto [rootA,heroA]=point(a);const auto [rootB,heroB]=point(b);
  if(before<spec.windup)sound(Cue::ShardVolley,rootA);
  const float speed=(ShardReach-ShardOrigin)/spec.active;
  const float radiusA=ShardOrigin+(a-spec.windup)*speed,radiusB=ShardOrigin+(b-spec.windup)*speed;
  float earliest=2;
  for(float angle:ShardAngles){
   const V dir=rotateAbilityDirection(e.abilityDirection,angle);
   const V shardA=rootA+dir*radiusA,shardB=rootB+dir*radiusB;
   const float t=segmentCircle(shardA-heroA,(shardB-shardA)-(heroB-heroA),{},HeroBodyRadius+ShardThickness);
   if(t<earliest&&t<=1&&clearEnemySegment(rootA,shardA+(shardB-shardA)*t,ShardCoverPadding))earliest=t;
  }
  if(earliest<=1){
   e.abilityMask=1;enemyAbilityDamage(e.damage()*spec.damageScale,spec.damageType,heroA+(heroB-heroA)*earliest,
                                      wasRolling,rollAge,(a-before)+(b-a)*earliest,e.abilityDirection,enemyAttackSource(e.type),combat);
  }
 }
 if(kind==EnemyAbility::LunarPollen&&!e.abilityMask&&after+.000001f>=spec.windup){
  e.abilityMask=1;
  const auto [origin,hero]=point(spec.windup);
  sound(Cue::LunarPollen,origin);
  if(insideLunarPollen(origin,e.abilityDirection,hero)&&clearEnemySegment(origin,hero,AreaCoverPadding))
   enemyAbilityDamage(e.damage()*spec.damageScale,spec.damageType,hero,wasRolling,rollAge,
                      std::clamp(spec.windup-before,0.f,dt),e.abilityDirection,enemyAttackSource(e.type),combat);
 }
 if(kind==EnemyAbility::VenomFan&&!(e.abilityMask&1)&&after+.000001f>=spec.windup){
  e.abilityMask|=1;V origin=point(spec.windup).first+e.abilityDirection*.5f;
  if(venomGlobs.size()<=21)for(float angle:{-.28f,0.f,.28f})venomGlobs.push_back({origin,rotateAbilityDirection(e.abilityDirection,angle)*6.f,7.f,e.damage()*spec.damageScale,e.id});
  sound(Cue::VenomCast,e.pos);
 }
 if(kind==EnemyAbility::ObsidianCleave&&!(e.abilityMask&1)&&after+.000001f>=spec.windup){
  e.abilityMask|=1;auto [origin,hero]=point(spec.windup);
  if(insideEnemyCleave(hero-origin,e.abilityDirection)&&clearEnemySegment(origin,hero,AreaCoverPadding))
   enemyAbilityDamage(e.damage()*spec.damageScale,spec.damageType,hero,wasRolling,rollAge,std::clamp(spec.windup-before,0.f,dt),hero-origin,enemyAttackSource(e.type),combat);
  sound(Cue::ObsidianCleave,e.pos);
 }
 if(kind==EnemyAbility::EmberBreath)for(int pulse=0;pulse<3;pulse++){
  float event=spec.windup+pulse*.35f;if((e.abilityMask&(1<<pulse))||after+.000001f<event)continue;e.abilityMask|=1<<pulse;auto [origin,hero]=point(event);
  if(insideEmberBreath(hero-origin,e.abilityDirection)&&clearEnemySegment(origin,hero,AreaCoverPadding))
   enemyAbilityDamage(e.damage()*spec.damageScale/3,spec.damageType,hero,wasRolling,rollAge,std::clamp(event-before,0.f,dt),e.abilityDirection,enemyAttackSource(e.type),combat);
  if(pulse==0)sound(Cue::FireBreath,origin);
 }
 if(kind==EnemyAbility::CopperWave&&!(e.abilityMask&1)&&after>=spec.windup&&before<spec.windup+spec.active){
  float a=std::max(before,spec.windup),b=std::min(after,spec.windup+spec.active),from=(a-before)/dt,to=(b-before)/dt;
  V centerA=casterBefore+(e.pos-casterBefore)*from,centerB=casterBefore+(e.pos-casterBefore)*to,heroA=heroBefore+(player-heroBefore)*from,heroB=heroBefore+(player-heroBefore)*to;
  const float radius=copperWaveRadius((a-spec.windup)/spec.active);
  const float growth=copperWaveRadius((b-spec.windup)/spec.active)-radius;
  float t=expandingWaveContact(heroA-centerA,(heroB-heroA)-(centerB-centerA),radius,growth,.16f+HeroBodyRadius);
  if(t<=1){V at=heroA+(heroB-heroA)*t,origin=centerA+(centerB-centerA)*t;if(clearEnemySegment(origin,at,AreaCoverPadding)){e.abilityMask|=1;enemyAbilityDamage(e.damage()*spec.damageScale,spec.damageType,at,wasRolling,rollAge,(a-before)+(b-a)*t,at-origin,enemyAttackSource(e.type),combat);}}
  if(before<spec.windup)sound(e.type==BellKeeper?Cue::KeeperToll:Cue::CopperWave,e.pos);
 }
 e.abilityAge=after;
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
  // Only test the part of the hero's motion before the fan runs out of range.
  const float speed=length(glob.velocity);
  const float step=speed>0?std::min(dt,glob.remaining/speed):0;
  const V delta=glob.velocity*step,heroTravel=(player-heroBefore)*(step/dt);
  const float obstacle=solidContact(glob.pos,delta,VenomCoverPadding);
  const float contact=dead()?2:segmentCircle(glob.pos-heroBefore,delta-heroTravel,{},.42f);
  const bool hit=contact<=1&&contact<=obstacle;
  if(hit){
   const FanHit next{glob.owner,step*contact,glob.damage,heroBefore+heroTravel*contact,glob.velocity};
   auto fan=findFan(glob.owner);
   if(fan==hits.end())hits.push_back(next);
   else if(next.elapsed<fan->elapsed)*fan=next;
   continue;
  }
  glob.pos=glob.pos+delta;glob.remaining-=speed*step;
  if(obstacle<=1||glob.pos.x<MapWalkMin||glob.pos.y<MapWalkMin||glob.pos.x>MapWalkMax||glob.pos.y>MapWalkMax)glob.remaining=0;
 }
 for(const auto& hit:hits)
  enemyAbilityDamage(hit.damage,DamageType::Magic,hit.at,wasRolling,rollAge,hit.elapsed,hit.velocity,DamageSource::Monster,combat);
 venomGlobs.erase(std::remove_if(venomGlobs.begin(),venomGlobs.end(),[&](const VenomGlob& glob){
  return glob.remaining<=.00001f||findFan(glob.owner)!=hits.end();
 }),venomGlobs.end());
}
