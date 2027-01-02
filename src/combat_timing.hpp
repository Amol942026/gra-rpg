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
struct ChargeContact {
 int owner;
 IncomingHit hit;
 V point;
 bool dodged;
};
struct StrideStart {
 V pos;
 bool flightPending=false;
 bool takeoffPending=false;
 bool committedAtEnd=false; // No windup time before this cooldown boundary.
 bool aimAfterMove=false;
 bool checkArrival=false;
 bool sightAfterMove=false;
 bool stopAtBank=false;
 bool reachedBank=false;
 bool windDriven=false;
};
struct TargetStep {
 float duration=0;
 V hero{};
 // Non-null only during the sweep after moveEnemies. Both arrays have
 // the same indices for the whole step, including defeated enemies.
 const StrideStart* starts=nullptr;
 V heroTravel{};
};
V targetStart(const Enemy& e,const TargetStep& step)const{
 return step.starts?step.starts[&e-enemies.data()].pos:e.pos;
}
// A contact within a few float ticks of a frame edge belongs to that edge.
static constexpr float ContactEpsilon=.00001f;
// Convert the timing tolerance to walking distance for inclusive impact boundaries.
// The same last stride can round to either side of the marker.
static constexpr float ImpactEdge=BootsSpeed*ContactEpsilon;
struct CombatStep {
 double attack,fury,defense,skin;
 bool held;
 float guardReady,interrupted;
 std::vector<IncomingHit> contacts;
 TargetStep targets{};
 std::vector<ChargeContact>* pendingCharges=nullptr;
 V travelFrom{},travelTo{};
 void interrupt(float elapsed){interrupted=std::min(interrupted,elapsed);}
 // A simultaneous hit still sees the guard or roll already in progress.
 // Use the same tolerance as windups, independent of enemy iteration order.
 bool beforeInterruption(float elapsed)const{return elapsed<=interrupted+ContactEpsilon;}
};
struct ImpactTime {
 const CombatStep* step;
 float elapsed;
 bool active(double remaining)const{return effectTimeLeft(remaining-elapsed)>0;}
};
static int enemyMoveSteps(float dt){return std::max(1,int(std::ceil(dt*120)));}
// The leech starts a bite outside contact range. A short landing by a
// bank is enough, provided the whole body fits and the mouth can reach.
static V biteApproach(V from,V target){
 const V gap=target-from;
 return normalized(gap)*std::max(0.f,length(gap)-(marsh_leech::BiteContact-.01f));
}
// The last part of a lunge and a low owl pursuit both steer towards
// a moving hero. Integrate the bearing inside the step so a sideways
// retreat cannot grant a head start at the edge of attack range.
static V closingStride(V target,V travel,float dt,float active,float speed,float reach,V stride={}){
 const int slices=(travel.x==0&&travel.y==0)?1:std::max(1,int(std::ceil(active*240)));
 const V advance=travel*(active/(dt*slices));
 const float limit=speed*(active/slices);
 for(int i=slices-1;i>=0;i--){
  const V to=target-advance*float(i)-stride;
  const V from=to-advance,axis=normalized(to-advance*.5f);
  const float gap=length(to)-reach;
  float amount=std::clamp(gap,0.f,limit);
  if(gap<limit&&length(from)>reach&&ridge::dot(advance,axis)<0){
   // A roll towards the attacker closes the gap partway through this
   // slice. Stop at contact, not at the hero's later position.
   amount=limit*std::min(1.f,shotContact(from,advance-axis*limit,reach,false));
  }else if(gap>0&&length(from)<reach){
   // On exit only the part after the boundary is available for pursuit.
   amount=std::min(amount,limit*shotContact(to,advance*-1.f,reach,false));
  }
  if(amount>0)stride=stride+axis*amount;
 }
 return stride;
}
// Attacks and movement share the same last stride, including the space
// left between bodies and the check for cover along the path.
V lungeVelocity(const Enemy& e,V hero,float dt,V travel={})const{
 const auto lunge=meleeLunge(e.type);
 const float active=std::min(e.windup,lunge.duration)-std::max(0.f,e.windup-dt);
 if(active<=0||dt<=0)return {};
 const float reach=e.radius()+HeroBodyRadius+lunge.clearance;
 // A lunge consumes surface distance, while the separation between
 // bodies is horizontal. Solve contact with the projected budget.
 const float budget=lunge.speed*active;
 const V forward=normalized(hero-e.pos-travel*.5f);
 const float flat=length(terrain_height::step(location,e.pos,forward*budget));
 const V stride=closingStride(hero-e.pos,travel,dt,active,flat/active,reach);
 const float wanted=length(stride);
 if(wanted<=0)return {};
 // A post or trunk may block only the last part of the lunge. Sweep
 // a long enough ray even when the remaining step is nearly zero.
 // Leave the same contact margin as constrainEnemy so the body solver
 // cannot slide the attacker farther at higher update rates.
 const V axis=stride*(1.f/wanted);
 const float ray=std::max(.1f,wanted);
 const auto hit=footprintContact(e.pos,axis*ray,e.radius()+EnemySeparation,true);
 const float allowed=hit.fraction<=1?std::clamp(ray*hit.fraction-.00002f,0.f,wanted):wanted;
 if(allowed<=0)return {};
 const V step=axis*allowed;
 const auto velocity=[&](V delta){
  const float needed=surfaceDistance(e.pos,e.pos+delta);
  return axis*(std::min(budget,needed)/dt);
 };
 if(clearEnemySegment(e.pos,e.pos+step,e.radius()))return velocity(step);
 // Water and broken ground can still interrupt the step.
 float a=0,b=allowed;
 while(b-a>.00002f){
  const float t=(a+b)*.5f;
  if(clearEnemySegment(e.pos,e.pos+axis*t,e.radius()))a=t;else b=t;
 }
 return velocity(axis*a);
}
// Attacks that can interrupt a dash use its committed trajectory. For
// walking targets, use the actual stride resolved by terrain and bodies.
V attackTravel(const Enemy& e,float elapsed,TargetStep step)const{
 if(elapsed<=0||step.duration<=0)return {};
 if(step.starts){
  const auto& start=step.starts[&e-enemies.data()];
  if(!start.flightPending)return (e.pos-start.pos)*(elapsed/step.duration);
 }
 if(e.type==CopperOwl){
  if(e.owlFlight==ridge::Flight::Dive)return e.diveAt(elapsed)-e.pos;
  if(e.owlFlight==ridge::Flight::Rise||e.owlFlight==ridge::Flight::Above)
   return owlBankStep(e,step.hero,step.duration,step.heroTravel).travel*(elapsed/step.duration);
 }
 if(e.boarRush>0)return e.boarDirection*(chargeProfile(e.type).speed*std::min(e.boarRush,elapsed));
 if(e.windup<=0||e.windup-step.duration>=meleeLunge(e.type).duration||!canSeePlayer(e,step.hero))return {};
 const V speed=lungeVelocity(e,step.hero,step.duration,step.heroTravel);
 const int steps=enemyMoveSteps(elapsed);
 const V part=speed*(elapsed/steps);
 V at=e.pos;
 for(int i=0;i<steps;i++)at=at+terrain_height::step(location,at,part);
 return at-e.pos;
}
V targetAt(const Enemy& e,ImpactTime when)const{
 if(!when.step)return e.pos;
 const auto& targets=when.step->targets;
 return targetStart(e,targets)+attackTravel(e,when.elapsed,targets);
}
// Contact uses the projectile itself, not the radius of the explosion.
static constexpr float ArrowContactRadius=.09f, SpellContactRadius=.18f;
bool shotsNearEnemy(const Enemy& e,float dt)const{
 const auto nearby=[&](const auto& shot,float radius){
  const float reach=std::min(shot.remaining,length(shot.velocity)*dt);
  return !outsideCircleBounds(e.pos-shot.pos,reach+radius+e.radius()+1.f);
 };
 for(const auto& a:arrows)if(nearby(a,ArrowContactRadius))return true;
 for(const auto& b:fireballs)if(nearby(b,spellDefinition(b.spell).radius))return true;
 return false;
}
// A simultaneous enemy impact must not freeze other targets. combatWindow
// stops at contact, so a fatal counter-hit can still cancel the attacker
// once we know where every moving target actually ended its step.
bool sweepAfterStride(float dt,float blade)const{
 if(dt<=0||inTower())return false;
 const bool wave=rain.waveDamage>0&&!effectTimeLeft(nextRainHit()-dt);
 if(!blade&&!wave&&arrows.empty()&&fireballs.empty())return false;
 for(const auto& e:enemies)if(e.alive){
  // Broad phase only. Include a step of rush, recoil and body separation.
  const float pad=e.radius()+1.f;
  if(blade>0&&!outsideCircleBounds(e.pos-player,blade+pad))return true;
  if(wave&&!outsideCircleBounds(e.pos-rain.center,spellDefinition(Spell::FireRain).radius+pad))return true;
  if(shotsNearEnemy(e,dt))return true;
 }
 return false;
}
// A hero can pass through an enemy's footprint. A forward attack must
// not spend its first hit on a body it is already leaving. Check until
// the shot clears the overlap, including short steps after a save.
static bool leavingBody(V offset,V direction,float radius){
 const float reach=radius+ImpactEdge;
 return offset.x*offset.x+offset.y*offset.y<=reach*reach&&
        offset.x*direction.x+offset.y*direction.y>ImpactEdge*length(direction);
}
// A shot can end exactly at the skin, or skim it between two updates.
// Keep the entry time of real crossings. For a numerical near miss,
// only the closest point of the actual path can qualify as contact.
static float shotContact(V from,V delta,float radius,bool last,V carry={},double seconds=1,V stride={}){
 const float reach=radius+(std::abs(delta.x)+std::abs(delta.y))*seconds;
 if(outsideCircleBounds(from,reach+std::abs(stride.x)+std::abs(stride.y)))return 2;
 const double x=double(from.x)+carry.x,y=double(from.y)+carry.y;
 const double dx=double(delta.x)*seconds-stride.x,dy=double(delta.y)*seconds-stride.y;
 const double c=x*x+y*y-double(radius)*radius;
 if(c<=0)return 0;
 const double a=dx*dx+dy*dy,b=x*dx+y*dy;
 if(b<0){
  const double disc=b*b-a*c;
  if(disc>=0){
   const double hit=c/(std::sqrt(disc)-b);
   if(hit<=1)return float(hit);
  }
  // Still approaching on an intermediate step. Do not move contact
  // ahead of a potential obstruction or another hit in the next step.
  if(!last&&-b>a)return 2;
 }
 const double t=b>=0?0:std::min(1.,-b/a);
 const double px=x+dx*t,py=y+dy*t,limit=radius+ImpactEdge;
 return px*px+py*py<=limit*limit?float(t):2;
}
struct ShotStep {
 float travel,span;
 double seconds;
 float speed;
 TargetStep targets;
 V delta;
 bool last;
};
template<class Shot>
float playerShotContact(const Shot& shot,const ShotStep& path,const Enemy& enemy,V from,V stride,float radius,float padding)const{
 const V carry=shot.flight.offset;
 const float hit=shotContact(from,shot.velocity,radius,path.last,carry,path.seconds,stride);
 if(hit<=1||path.last||!path.targets.starts||enemy.strike<=0||path.speed<=0)return hit;
 // A lunging attacker can finish one coordinate rounding unit short
 // of the shot on the very step its blow lands. Resolve a tie like
 // other contacts, without borrowing travel through cover or past range.
 const V end=from+(carry+path.delta-stride);
 if(outsideCircleBounds(end,radius+ImpactEdge)||length(end)>radius+ImpactEdge)return hit;
 const double span=std::min(path.seconds+ContactEpsilon,(double(shot.remaining)+shot.flight.range)/path.speed);
 if(span<=path.seconds)return hit;
 const float t=shotContact(from,shot.velocity,radius,false,carry,span,stride);
 if(t<=1&&projectileObstruction(shot.pos,shot.velocity,padding,true,carry,span*t)>1)return 1;
 return hit;
}
template<class Shot>
static ShotStep shotStep(const Shot& shot,float dt,TargetStep targets){
 const float travel=projectileTravel(shot.remaining,shot.velocity,dt);
 const bool last=travel>=shot.remaining;
 const float speed=length(shot.velocity);
 // A snapped final fraction may slightly exceed dt. Use the actual range
 // for the ray and keep the target's stride inside the current frame.
 const double seconds=speed>0?(last?(double(travel)+shot.flight.range)/speed:dt):0.;
 return {travel,std::min(dt,float(seconds)),seconds,speed,targets,shot.velocity*float(seconds),last};
}
// Venom and fire use the same moving target. Even a very short last
// slice before a stun must resolve the contact on the proper side of it.
struct IncomingFlight {
 float span,speed,obstacle,contact;
 V heroTravel;
};
template<class Shot>
IncomingFlight incomingFlight(const Shot& shot,V heroBefore,float dt,float padding,const CombatStep* step,
                              float bodyRadius=.42f)const{
 const float speed=length(shot.velocity);
 // Both projectiles already carry the rounding loss from prior frames.
 // Keep it through the relative sweep, including the last fraction of range.
 auto edgeTime=[](float pos,float carry,float v){
  if(v==0)return 1e10;
  return std::max(0.,((v>0?MapWalkMax:MapWalkMin)-double(pos)-carry)/v);
 };
 const double lifetime=speed>0?std::min({(double(shot.remaining)+shot.flight.range)/speed,
         edgeTime(shot.pos.x,shot.flight.offset.x,shot.velocity.x),
         edgeTime(shot.pos.y,shot.flight.offset.y,shot.velocity.y)}):0;
 const double seconds=std::min(double(dt),lifetime);
 const double part=seconds/dt;
 const float span=float(seconds);
 const V heroTravel=(player-heroBefore)*float(part);
 float obstacle=shotObstruction(shot.pos,shot.velocity,padding,seconds>=lifetime,shot.flight.offset,seconds);
 // Intercept with the first solid body. The caster cannot block its own
 // muzzle and a corpse is no longer cover. Include lateral strides.
 const TargetStep targets=step?step->targets:TargetStep{};
 for(const auto& enemy:enemies)if(enemy.alive&&enemy.id!=shot.owner&&!enemy.highOwl()){
  const V from=shot.pos-targetStart(enemy,targets);
  const float r=enemy.radius()+padding;
  if(outsideCircleBounds(from,r+span*speed+2.f))continue;
  const V stride=targets.starts?attackTravel(enemy,span,targets):V{};
  obstacle=std::min(obstacle,shotContact(from,shot.velocity,r,seconds>=lifetime,shot.flight.offset,seconds,stride));
 }
 IncomingFlight path{span,speed,obstacle,2,heroTravel};
 if(dead())return path;
 const V begin=step?step->travelFrom:V{},end=step?step->travelTo:V{};
 const V delta=player-heroBefore;
 const double x=double(shot.pos.x)-heroBefore.x+double(shot.flight.offset.x)-begin.x;
 const double y=double(shot.pos.y)-heroBefore.y+double(shot.flight.offset.y)-begin.y;
 const double dx=shot.velocity.x*seconds-(double(delta.x)+end.x-begin.x)*part;
 const double dy=shot.velocity.y*seconds-(double(delta.y)+end.y-begin.y)*part;
 const double radius=bodyRadius;
 if(std::abs(x)>radius+std::abs(dx)+.0001||std::abs(y)>radius+std::abs(dy)+.0001)return path;
 // The usual terrain sweep discards tiny segments. This one can be
 // arbitrarily short at a combat boundary. Use the stable entry root.
 const double c=x*x+y*y-radius*radius;
 if(c<=0){path.contact=0;return path;}
 const double b=x*dx+y*dy;
 if(b>=0)return path;
 const double a=dx*dx+dy*dy;
 const double disc=b*b-a*c;
 if(disc<0)return path;
 const double hit=c/(std::sqrt(disc)-b);
 if(hit<=1)path.contact=float(hit);
 else if(seconds>0&&obstacle>1&&hit*seconds<=std::min(lifetime,seconds+ContactEpsilon)&&
         shotObstruction(shot.pos,shot.velocity,padding,true,shot.flight.offset,seconds*hit)>1){
  // Round a simultaneous arrival to the step boundary only when the
  // projectile has the range and the last fraction is free of cover.
  path.contact=1;
 }
 return path;
}
// Count only the interval the Dune could see the hero. An ordinary
// windup does not pause this independent cooldown.
bool prisonDue(Enemy& e,float visibleTime)const{
 if(e.type!=DesertBossType||(!inDesert()&&!testSummon(e.id)))return false;
 e.sandPrisonCd-=visibleTime;
 if(e.sandPrisonCd>ContactEpsilon)return false;
 e.sandPrisonCd+=SandPrisonInterval;
 return true;
}
// combatWindow ends exactly when the special becomes available. The
// previous part of the pursuit is still a full stride. Test the final
// angle, distance and line of sight only after movement and separation.
static bool finishApproach(const Enemy& e,float dt,bool recovering,float previousRange){
 if(dt<=0||e.plantedAttack()||e.boarRush>0)return false;
 auto due=[&](double cd,bool locked){
  return (locked||cd>ContactEpsilon)&&cd<=dt+ContactEpsilon;
 };
 // A retreat can put the hero beyond the minimum range during this
 // stride. Finish it before checking whether the attack is possible.
 if(e.type==StoneGuardianType)
  return due(e.boulderCd,false)||(e.boulderCd<=ContactEpsilon&&previousRange<BoulderMinRange);
 if(e.attack>0)return false;
 if(chargingSpecies(e.type)){
  if(due(e.boarChargeCd,recovering))return true;
  return e.boarChargeCd<=ContactEpsilon&&previousRange<EnemySightRange&&
         (previousRange<chargeProfile(e.type).minRange||previousRange>rushRange(e));
 }
 return e.type==VolcanoBossType&&due(e.eruptionCd,recovering);
}
// Turn only the telegraphed direction, using the sideways component
// of the completed stride. No correction after the attack commits.
static V leadAlongArc(V delta,V velocity,float seconds,float limit){
 const float range=length(delta);
 if(range<.01f)return delta;
 const V side{-delta.y,delta.x};
 const float angular=ridge::dot(velocity,side)/(range*range);
 const float angle=std::clamp(angular*seconds,-limit,limit);
 if(angle==0)return delta;
 return delta*std::cos(angle)+side*std::sin(angle);
}
void aimAfterStride(Enemy& e,float dt,V velocity={}){
 if(!e.alive)return;
 const bool seen=canSeePlayer(e);
 const float range=distance(e.pos,player);
 if(chargingSpecies(e.type))prepareCharge(e,dt,seen,range,velocity);
 else if(e.type==StoneGuardianType)updateGuardianThrow(e,dt,seen,range);
 else if(e.type==VolcanoBossType)prepareEruption(e,dt,seen);
 else if(seen)startEnemyAbility(e,player,range,heroImmobilized(),nullptr,velocity);
}
float normalAttackRange(const Enemy& e)const{
 return usesCinders(e)?4.5f:largeMeleeBoss(e.type)?LargeBossWindupRange:enemyInfo(e.type).attackReach;
}
float pursuitSpacing(const Enemy& e)const{
 return usesCinders(e)?3.5f:largeMeleeBoss(e.type)?1.7f:enemyInfo(e.type).attackReach-.2f;
}
// Integrate a turn towards a moving target (RK4). The chord can be
// shorter than a straight stride. Normalizing the result would give
// the pursuer extra reach on a sideways dodge in a long frame.
V pursuitCourse(V at,V gap,V travel,float stride)const{
 if(travel.x==0&&travel.y==0)return normalized(gap);
 // On a slope each bearing has its own horizontal speed. Steering
 // with the full surface speed until the end of the turn made a roll
 // past a charging beast cross its minimum range only in short frames.
 const bool sloped=stride>.0001f&&elevation(at)!=0;
 float vertical=0;
 const auto along=[&](V offset,V target,float weight){
  const V axis=normalized(target-offset);
  if(!sloped)return axis;
  const V p=at+offset;
  constexpr float half=.025f;
  const float grade=(elevation(p+axis*half)-elevation(p-axis*half))/(2*half);
  const float scale=1.f/std::sqrt(1+grade*grade);
  vertical+=weight*scale*grade;
  return axis*scale;
 };
 V mid=gap+travel*.5f;
 if(sloped&&length(travel)>.001f){
  const V start=at+gap;
  mid=gap+terrain_height::step(location,start,normalized(travel)*(.5f*surfaceDistance(start,start+travel)));
 }
 const V a=along({},gap,1);
 const V b=along(a*(stride*.5f),mid,2);
 const V c=along(b*(stride*.5f),mid,2);
 const V d=along(c*stride,gap+travel,1);
 const V chord=(a+(b+c)*2.f+d)*(1.f/6);
 if(!sloped)return chord;
 // Return the surface pace. moveEnemies applies the grade once.
 return normalized(chord)*std::min(1.f,std::sqrt(ridge::dot(chord,chord)+vertical*vertical/36));
}
static float rushRange(const Enemy& e){
 const auto& rush=chargeProfile(e.type);
 return std::min(EnemySightRange,rush.speed*rush.duration+e.radius());
}
// Estimate the instant a pursuer enters range on an open approach. This
// only sets a time boundary. Terrain, other bodies and cover still decide
// whether a windup can actually start after the stride.
template<class Motion>
float approachTime(const Enemy& e,float end,Motion&& heroTravel)const{
 const V gap=player-e.pos;
 // Boots, sprint and the speed shrine together exceed even a roll
 // and the initial speed of a boulder impulse.
 constexpr float topSpeed=BootsSpeed*RunMultiplier*(1+ShrineBonus);
 const bool onPatrol=e.patrolGoalActive&&e.behavior!=EnemyBehavior::Chase;
 const bool searching=e.behavior==EnemyBehavior::Chase&&e.patrolGoalActive&&e.patrolWait>0;
 const float closing=topSpeed+(e.plantedAttack()?0.f:enemySpeed(e.type));
 if(outsideCircleBounds(gap,EnemySightRange+closing*end))return end;
 const float d=length(gap);
 if(d>EnemySightRange+closing*end)return end;
 // During recovery a pursuer waits inside its preferred gap. A roll can
 // cross that gap in either direction. Giving the pursuer the whole frame
 // on exit (or no time on entry) shifts the next attack by a full stride.
 const bool cooling=e.attack>ContactEpsilon||e.plantedAttack();
 // The guardian can pick up a rock during the cooldown of his punch.
 const bool throwReady=e.type==StoneGuardianType&&!e.plantedAttack()&&e.boulderCd<=ContactEpsilon;
 if(cooling&&d+topSpeed*end<EnemySightRange&&(!throwReady||d+topSpeed*end<BoulderMinRange-ImpactEdge)){
  if(e.plantedAttack())return end;
  const float reach=normalAttackRange(e);
  const float hold=inMarsh()&&d>reach+ImpactEdge?reach-ImpactEdge:pursuitSpacing(e);
  if(std::abs(d-hold)>closing*end||std::abs(d-hold)<=ImpactEdge)return end;
  const bool waiting=d<hold;
  const auto crossed=[&](float t){
   const V motion=heroTravel(t);
   if(waiting)return length(gap+motion)>=hold;
   const float stride=enemySpeed(e.type)*t;
   // A pursuer on the last leg of a detour can meet a returning
   // hero before it reaches the planned waypoint.
   const V step=e.detour.turns.empty()?pursuitCourse(e.pos,gap,motion,stride)*stride:detourStride(e,t);
   return length(gap+motion-terrain_height::step(location,e.pos,step))<=hold;
  };
  if(!crossed(end)||!clearStrikeLane(e,e.pos,player)||!canSeePlayer(e))return end;
  return bracketTurn(end,crossed).second;
 }
 float inner=normalAttackRange(e),outer=std::numeric_limits<float>::max();
 if(!cooling&&canReachHeroEdge(e)&&d>=inner){
  // If the centre cannot fit, use the same reach as checkArrival.
  const float edge=blockedMeleeLimit(e.type);
  if(d<=edge+closing*end&&blockedAttackStep(e,d,inner))inner=edge;
 }
 auto threshold=[&](float minimum,float maximum){
  if(d<minimum)outer=std::min(outer,minimum);
  else if(d>=maximum)inner=std::max(inner,maximum);
 };
 if(chargingSpecies(e.type)&&e.boarChargeCd<=ContactEpsilon)threshold(chargeProfile(e.type).minRange,rushRange(e));
 if(e.type==StoneGuardianType&&e.boulderCd<=ContactEpsilon)threshold(BoulderMinRange,BoulderMaxRange);
 if(e.type==VolcanoBossType&&e.eruptionCd<=ContactEpsilon)threshold(0,EnemySightRange);
 if(enemyAbilityAvailable(e)){
  if(e.abilityCd<=ContactEpsilon){
   const auto& spec=enemyAbilityProfile(e.type);
   if(e.type==EclipseMoth){
    // Between the two pollen patches the moth stays in pursuit. It can
    // start a cast on entry into either patch, even on an outward step.
    for(const auto& patch:PollenPatches)
     threshold(std::max(spec.minRange,patch.ahead-patch.radius),std::min(spec.maxRange,patch.ahead+patch.radius));
   }else threshold(spec.minRange,spec.maxRange);
  }
  if(e.type==BellKeeper&&e.keeperRootsCd<=ContactEpsilon&&!heroImmobilized())
   threshold(MarshRoots.minRange,MarshRoots.maxRange);
 }
 // Until the hero comes into sight there is no chase stride.
 const float sight=sightRadius(e);
 const bool firstSight=d>=sight;
 if(firstSight){
  inner=sight;
  // A new patrol can enter sight on its very first step. Let it pick
  // a real goal before predicting the crossing, also after a pause.
  if(!onPatrol&&!searching&&!e.plantedAttack()&&e.patrolWait<end&&end>.0002f)
   end=std::min(end,std::max(e.patrolWait,.0002f));
  // A patroller stops short of its goal. The rest of the frame is
  // a pause, even when the hero comes into sight within that pause.
  if(onPatrol&&e.behavior==EnemyBehavior::Patrol&&!e.plantedAttack()){
   const float pace=enemySpeed(e.type)*PatrolSpeedFactor;
   const V leg=e.patrolGoal-e.pos;
   if(length(leg)<PatrolStop+pace*end){
    const V stop=e.patrolGoal-normalized(leg)*PatrolStop;
    end=std::min(end,std::max(.0002f,terrain_height::surfaceDistance(location,e.pos,stop)/pace));
   }
  }
 }else if(searching||cooling)outer=cooling&&!throwReady?EnemySightRange:std::min(outer,EnemySightRange);
 const float speed=firstSight||e.plantedAttack()?0.f:enemySpeed(e.type);
 if(d<inner||std::min(d-inner,outer-d)>(speed+closing)*end)return end;
 // An alerted enemy can cross the sight boundary while travelling
 // towards the last known target, even if the hero stands still.
 V patrol{};
 if(firstSight&&!e.plantedAttack()){
  if(onPatrol)patrol=patrolCourse(e,end);
  else if(searching&&distance(e.pos,e.patrolGoal)>searchGap(e)+.03f)
   patrol=normalized(e.patrolGoal-e.pos)*enemySpeed(e.type);
 }
 auto separation=[&](float t){
  const V motion=heroTravel(t);
  if(firstSight)return distance(e.pos+terrain_height::step(location,e.pos,patrol*t),player+motion);
  // When the hero steps past the sight radius the pursuit still
  // advances towards the last sighting, not the new destination.
  const V heading=searching&&length(gap+motion)>=EnemySightRange?
    normalized(e.patrolGoal-e.pos):pursuitCourse(e.pos,gap,motion,speed*t);
  const V step=heading*(speed*t);
  const V next=e.pos+terrain_height::step(location,e.pos,step);
  return distance(next,player+motion);
 };
 float last=separation(end);
 // A fast roll can enter and leave the attack circle between two
 // samples. Locate the turning point of the gap, then bracket the
 // first crossing on the inward part of that stride.
 if(d>inner&&last>inner&&last<outer&&end>4*ContactEpsilon){
  const float middle=separation(end*.5f);
  const float curvature=(d-middle)+(last-middle);
  if(2*curvature>std::abs(d-last)){
   const float turn=end*(.5f+.25f*(d-last)/curvature);
   const float nearest=separation(turn);
   if(nearest<inner){end=turn;last=nearest;}
  }
 }
 if(last>inner&&last<outer){
  // Rounded footsteps and the enemy's substeps can put the actual
  // pair just over the sight limit even if the estimate stops short.
  // Leave the uncertain tail to its own visibility check.
  constexpr float margin=.00004f;
  const bool grazing=firstSight?last-inner<margin&&last<d:
                      outer==EnemySightRange&&outer-last<margin&&last>d;
  if(grazing&&end>20*ContactEpsilon&&std::abs(last-d)>margin)
   return end-12*ContactEpsilon;
  return end;
 }
 const float range=last<=inner?inner:outer;
 // A patroller and the hero can enter sight range in the same step
 // in which the hero emerges from cover. Preserve the patrol part.
 if(!firstSight&&!clearEnemySegment(e.pos,player,0))return end;
 // Bracket and refine the crossing, including a change of sprint speed.
 float a=0,b=end,da=d-range,db=last-range;
 for(int k=0;k<5&&b-a>ContactEpsilon&&std::abs(db)>.00001f;k++){
  const float t=a+(b-a)*da/(da-db);
  const float side=separation(t)-range;
  if(std::abs(side)<.00001f||k==4){b=t;break;}
  if(side*da>0){a=t;da=side;}
  else{b=t;db=side;}
 }
 // At first sight the prior part of the frame still belongs to the
 // patrol. End it just outside the radius, then cross the threshold in
 // a short step so neither the pursuit nor its cooldowns run early.
 if(range==sight&&b>12*ContactEpsilon){
  const float before=b-8*ContactEpsilon;
  if((separation(before)>=sight)==firstSight)return before;
 }
 return std::min(end,b+4*ContactEpsilon);
}
V detourStride(const Enemy& e,float dt)const{
 const auto& turns=e.detour.turns;
 const V leg=(onLastLeg(e)?turns.front():turns.back())-e.pos;
 const float d=length(leg),budget=enemySpeed(e.type)*dt;
 return d>budget?leg*(budget/d):leg;
}
// Only the player has advanced when the enemy decides whether to chase.
// A ray between those two different instants can graze past a trunk even
// though the entire step starts and ends in its shadow.
bool hiddenAlongTurn(const Enemy& e,V before,float dt)const{
 if(dt<=0||e.behavior!=EnemyBehavior::Chase||e.detour.turns.empty()||e.plantedAttack()||
    (player.x==before.x&&player.y==before.y)||canSeePlayer(e,before))return false;
 const V end=e.pos+terrain_height::step(location,e.pos,detourStride(e,dt));
 return !clearEnemySegment(end,player,0);
}
// The predicate changes from false to true within the stride. Callers
// either finish the old heading or step just into the open lane.
template<class Test>
static std::pair<float,float> bracketTurn(float end,Test&& changed){
 float lo=0,hi=end;
 while(hi-lo>ContactEpsilon){
  const float t=(lo+hi)*.5f;
  if(changed(t))hi=t;else lo=t;
 }
 return {lo,hi};
}
// Passing a post can open the staging point while the hero stays
// on the deck. Approach the hero until the turn is physically possible.
template<class Motion>
float bridgeTurnTime(const Enemy& e,float end,V motion,Motion& heroTravel)const{
 const bool first=distance(player,ridge::BridgeA)<distance(player,ridge::BridgeB);
 const V landing=first?ridge::BridgeA:ridge::BridgeB;
 const V axis=normalized(ridge::BridgeB-ridge::BridgeA)*(first?1.f:-1.f);
 if(bridgeEntryMargin(player+motion*.5f-landing,axis)<0)return end;
 const V stage=landing-axis*BridgeMergeBack;
 auto visible=[&](V at){
  return ridge::nearBridgeLanding(at,2)&&clearEnemySegment(at,stage,e.radius());
 };
 if(visible(e.pos))return end;
 const V firstDir=normalized(player-e.pos);
 auto reaches=[&](float t){
  const float stride=enemySpeed(e.type)*t;
  const V toward=player-e.pos+heroTravel(t,true)*.5f-firstDir*(stride*.5f);
  return visible(e.pos+terrain_height::step(location,e.pos,normalized(toward)*stride));
 };
 return reaches(end)?std::min(end,bracketTurn(end,reaches).second+3*ContactEpsilon):end;
}
// A stationary observer can see a moving target through a narrow gap
// between two supports even if the beginning, middle and end of the
// stride are all hidden. Find the exit from the current shadow first.
template<class Motion>
float shadowExit(V eye,V motion,float pad,float end,Motion& heroTravel)const{
 const V ray=player-eye;
 const V half{std::abs(ray.x)*.5f+pad+.001f,std::abs(ray.y)*.5f+pad+.001f};
 float exit=0;
 visitFootprints(eye+ray*.5f,half,true,[&](V center,float radius){
  if(exit>=end||segmentCircle(eye,ray,center,radius+pad)>1)return exit>=end;
  if(segmentCircle(eye,ray+motion,center,radius+pad)<=1){exit=end;return true;}
  const auto clears=[&](float t){
   return segmentCircle(eye,ray+heroTravel(t,true),center,radius+pad)>1;
  };
  exit=std::max(exit,bracketTurn(end,clears).second);
  return false;
 });
 if(exit<=0||exit>=end)return end;
 return exit>7*ContactEpsilon?exit-4*ContactEpsilon:std::min(end,exit+3*ContactEpsilon);
}
// Movement past a trunk or pillar changes the sight clock even when
// both actors stay inside the detection circle. Cut just short of
// the edge so the elapsed time belongs to the correct side.
template<class Motion>
float coverTime(const Enemy& e,float end,Motion&& heroTravel)const{
 if(end<=12*ContactEpsilon||outsideCircleBounds(player-e.pos,EnemySightRange)||distance(e.pos,player)>=EnemySightRange)return end;
 V motion=heroTravel(end,true);
 const bool moving=motion.x!=0||motion.y!=0;
 V step{};
 if(!e.plantedAttack()){
  if(e.behavior==EnemyBehavior::Chase&&!e.detour.turns.empty()){
   step=detourStride(e,end);
  }else if(e.behavior==EnemyBehavior::Chase&&e.patrolGoalActive&&e.patrolWait>0&&
           !e.detour.unreachable&&!canSeePlayer(e)){
   const V leg=e.patrolGoal-e.pos;
   const float d=length(leg),speed=enemySpeed(e.type),reach=normalAttackRange(e);
   const float limit=d>reach?reach:searchGap(e)+.03f;
   if(d>limit)step=leg*(speed*end/d);
  }else if(e.patrolGoalActive&&e.behavior!=EnemyBehavior::Chase)step=patrolCourse(e,end)*end;
 }
 const bool walking=step.x!=0||step.y!=0;
 if(!moving&&!walking)return end;
 // A moving target may have left the last waypoint out of reach.
 // Spend only the time it takes to get there, so the next approach
 // can start straight away instead of losing the rest of the frame.
 if(walking&&e.behavior==EnemyBehavior::Chase&&onLastLeg(e)&&distance(e.pos,e.detour.turns.front())>=.00005f){
  const V goal=e.detour.turns.front();
  const float speed=enemySpeed(e.type);
  if(distance(e.pos,goal)<speed*end){
   end=std::min(end,surfaceDistance(e.pos,goal)/speed);
   motion=heroTravel(end,true);
   step=detourStride(e,end);
  }
  // The bite line can open partway along the final leg even with
  // the hero standing still. Turn there, not at the next frame.
  if(distance(e.pos,goal)<speed*(.18f+end)&&distance(goal,player+motion)>normalAttackRange(e)&&
     canSeePlayer(e)){
   auto direct=[&](float t){
    const V at=e.pos+terrain_height::step(location,e.pos,detourStride(e,t));
    const V target=player+heroTravel(t,true),to=target-at;
    const V approach=pursuitApproach(e,at,to,length(to),normalAttackRange(e)-.001f,true);
    return canLeaveLastTurn(e,at,target,approach);
   };
   if(!direct(0)&&direct(end)){
    end=std::min(end,bracketTurn(end,direct).second+3*ContactEpsilon);
    motion=heroTravel(end,true);
    step=detourStride(e,end);
   }
  }
 }
 // A turn is taken only after the next leg clears the obstacle.
 if(walking&&e.behavior==EnemyBehavior::Chase&&e.detour.turns.size()>1&&!onLastLeg(e)&&!onBridgeLane(e)){
  auto rounded=[&](float t){
   const V at=e.pos+terrain_height::step(location,e.pos,detourStride(e,t));
   return canRoundTurn(e,at)||reachedTurn(e,at);
  };
  if(distance(e.pos,e.detour.turns.back())<enemySpeed(e.type)*(.05f+end)+.002f&&
     !canRoundTurn(e,e.pos)&&!reachedTurn(e,e.pos)&&rounded(end)){
   // The hero can pass behind the corner before the pursuer turns.
   // Keep the earlier sight boundary even when both endpoints of
   // the moving pair are still visible at the turn.
   end=std::min(end,bracketTurn(end,rounded).second+3*ContactEpsilon);
   motion=heroTravel(end,true);
   step=detourStride(e,end);
  }
 }
 // Timing of the next search around the obstacle changes which
 // side is open. Finish the current leg up to the replanning limit.
 // A pursuer waiting for a gap has no active leg. A successful
 // retry cannot grant it the part of the stride spent waiting.
 const float refresh=e.detour.unreachable?RouteRetry:RouteRefresh;
 if(moving&&(e.detour.unreachable||(walking&&!e.detour.turns.empty()))&&
    distance(e.detour.target,player)<=refresh&&distance(e.detour.target,player+motion)>refresh&&
    clearEnemySegment(e.pos,player,0)){
  float a=0,b=end;
  while(b-a>ContactEpsilon){
   const float t=(a+b)*.5f;
   if(distance(e.detour.target,player+heroTravel(t,true))<=refresh)a=t;else b=t;
  }
  // Cross in a short step before extrapolating a new route.
  if(a<=8*ContactEpsilon)return std::min(end,b+3*ContactEpsilon);
  const float at=a-3*ContactEpsilon;
  const V pos=player+heroTravel(at,true);
  if(clearEnemySegment(e.pos,pos,0)&&clearEnemySegment(e.pos+step*(at/end),pos,0))return at;
 }
 // A visible target can draw a wide pursuer off the direct line
 // before cover blocks sight or the shot. Preserve both headings.
 if(moving&&!walking&&!e.plantedAttack()&&!e.detour.unreachable){
  const bool bridge=inRidge()&&ridge::nearBridgeLanding(player,2)&&ridge::nearBridgeLanding(e.pos,2+enemySpeed(e.type)*end);
  const float width=usesCinders(e)?std::max(e.radius(),CinderRadius):e.radius();
  const float reach=std::max(length(motion),enemySpeed(e.type)*end);
  if(!bridge&&clearEnemySegment(e.pos,player,width+reach+.001f))return end;
  const float stop=normalAttackRange(e)-.001f;
  if(inMarsh()&&e.attack>0){
   // On a bend the end of the chase chord can land in the water.
   // Finish the dry part using the bearing at contact, before a
   // sidestep on the bank or a fresh route changes that bearing.
   const V gap=player-e.pos;
   const float d=length(gap);
   if(d>pursuitSpacing(e)&&d<normalAttackRange(e)){
    const auto wet=[&](float t){
     const float stride=enemySpeed(e.type)*t;
     const V delta=pursuitCourse(e.pos,gap,heroTravel(t,true),stride)*stride;
     return groundStepBlocked(e.pos,e.pos+delta,e.radius());
    };
    if(wet(end)&&!wet(6*ContactEpsilon)){
     const float edge=bracketTurn(end,wet).first;
     // Sight may close before the pursuer touches water. Finish
     // checking both moving endpoints over the shortened stride.
     if(edge>6*ContactEpsilon){
      end=edge-3*ContactEpsilon;
      motion=heroTravel(end,true);
     }
    }
   }
  }
  auto direct=[&](V target){
   const V delta=target-e.pos;
   const float d=length(delta);
   if(d<normalAttackRange(e))return clearStrikeLane(e,e.pos,target);
   const V approach=pursuitApproach(e,e.pos,delta,d,stop,true);
    // At a bend a recovering attacker can hold the dry bank until
    // even the near edge of the hero is out of reach. Split at that
    // instant so the new route only consumes the rest of the stride.
    if(inMarsh()&&canReachHeroEdge(e)&&e.attack>0&&d<blockedMeleeLimit(e.type)&&
       groundStepBlocked(e.pos,approach,e.radius()))return clearStrikeLane(e,e.pos,target);
   return clearEnemySegment(e.pos,approach,e.radius())&&clearStrikeLane(e,approach,target);
  };
  const bool open=direct(player);
  if(bridge&&open){
   const float at=bridgeTurnTime(e,end,motion,heroTravel);
   if(at<end)return at;
  }
  if(open!=direct(player+motion)){
   const auto [a,b]=bracketTurn(end,[&](float t){return open!=direct(player+heroTravel(t,true));});
   // The tip of a rift can hide the hero before it blocks the
   // approach. Still check visibility over the shortened stride.
   end=a>6*ContactEpsilon?a-3*ContactEpsilon:std::min(end,b+3*ContactEpsilon);
   motion=heroTravel(end,true);
  }
 }
 // Most approaches have no cover nearby. A ray padded by the
 // largest displacement bounds both ends of a moving line of sight.
 // An active ring is wider than a line of sight. Account for the
 // actual acceleration of the hero at the edge of its cover, even
 // when the caster remains in view throughout the stride.
 const bool ring=e.abilityAge>=0&&e.activeAbility()==EnemyAbility::CopperWave&&
                 !e.abilityMask&&e.abilityAge+ContactEpsilon>=e.abilityProfile().windup&&
                 e.abilityAge<e.abilityProfile().windup+e.abilityProfile().active;
 const float pad=ring?AreaCoverPadding:0.f;
 if(clearEnemySegment(e.pos,player,pad+std::max(length(motion),enemySpeed(e.type)*end)+.001f))return end;
 const bool initial=clearEnemySegment(e.pos,player,pad);
 if(!initial&&moving&&!walking&&end>.0002f){
  const float at=shadowExit(e.pos,motion,pad,end,heroTravel);
  if(at<end)return at;
 }
 // A new pursuit around cover can step to either side. Give it a
 // first short stride to choose a path before predicting the crossing.
 if(!walking&&initial&&!e.plantedAttack()&&!e.detour.unreachable&&e.detour.progressTime<=0&&
    end>.002f&&distance(e.pos,player)>normalAttackRange(e)&&
    !clearEnemySegment(e.pos,player+motion,pad+enemySpeed(e.type)*end))
  return .0002f;
 auto origin=[&](float t){return e.pos+terrain_height::step(location,e.pos,step*(t/end));};
 float a=0,b=end;
 bool foot=moving&&initial!=clearEnemySegment(e.pos,player+motion,pad);
 bool body=walking&&initial!=clearEnemySegment(origin(end),player+motion,pad);
 if(!foot&&!body){
  if(initial||end<=.004f)return end;
  // Look through a gap between two adjacent pieces of cover.
  b=end*.5f;
  const V at=player+heroTravel(b,true);
  foot=moving&&clearEnemySegment(e.pos,at,pad);
  body=walking&&clearEnemySegment(origin(b),at,pad);
  if(!foot&&!body)return end;
 }
 while(b-a>2*ContactEpsilon){
  const float t=(a+b)*.5f;
  const V at=player+heroTravel(t,true);
  if((foot&&clearEnemySegment(e.pos,at,pad)!=initial)||(body&&clearEnemySegment(origin(t),at,pad)!=initial))b=t;
  else a=t;
 }
 return a>6*ContactEpsilon?a-3*ContactEpsilon:std::min(end,b+3*ContactEpsilon);
}
// Predict only the start of the chase or ascent. Flight uses the actual
// positions on either side of the crossing, including the last patrol step.
template<class Motion>
float owlWatchTime(const Enemy& owl,float end,Motion&& heroTravel)const{
 const bool visible=owlEngaged(owl,player);
 const float range=distance(owl.pos,player);
 const bool patrol=!visible&&!owl.owlOverhead();
 const float edge=owl.behavior==EnemyBehavior::Chase?ridge::OwlLeash:ridge::OwlSight;
 if(!visible&&range>edge+(ridge::OwlCruiseSpeed+BootsSpeed*RunMultiplier*(1+ShrineBonus))*end)return end;
 // Preserve the last patrol step on the way into view. If the owl
 // has not chosen its course yet, first let it pick a real destination.
 if(patrol&&!owl.patrolGoalActive&&owl.patrolWait<=0&&end>.0002f)return .0002f;
 if(patrol&&owl.patrolWait>ContactEpsilon)end=std::min(end,owl.patrolWait);
 const V velocity=patrol&&owl.patrolGoalActive?patrolCourse(owl,end):V{};
 const bool storm=owl.owlStormCd<=ContactEpsilon;
 const float reach=storm?ridge::OwlSight:owl.owlCooldown>0?OwlCruiseGap:ridge::OwlStrikeRange;
 const bool recovering=owl.owlWhistled&&owl.owlCooldown>ridge::OwlCooldown-ridge::OwlRecovery+.00001f;
 const bool moving=visible&&!recovering&&owl.flash<=0;
 // A rounded hover position can lie a few millionths beyond the
 // cruise gap. Repeating that crossing consumes the prediction
 // budget and delays attacks from other creatures in the same step.
 const bool cruising=!storm&&owl.owlCooldown>0;
 const bool closing=moving&&range>reach+(cruising?ContactEpsilon:0.f);
 // An owl loitering inside its preferred gap stays still until a
 // retreating hero crosses that gap. A shot may arrive before then.
 const bool opening=moving&&cruising&&range<reach-ContactEpsilon;
 auto crossed=[&](float t){
  const V at=player+heroTravel(t,true);
  const V pos=owl.pos+velocity*t;
  const float d=distance(pos,at);
  if((d<=edge&&owlFlightLane(pos,at))!=visible)return true;
  return (opening&&d>=reach)||(closing&&d<=reach+ridge::OwlCruiseSpeed*t);
 };
 if(!crossed(end))return end;
 float lo=0,hi=end;
 while(hi-lo>ContactEpsilon){
  const float mid=(lo+hi)*.5f;
  if(crossed(mid))hi=mid;else lo=mid;
 }
 return std::min(end,hi+2*ContactEpsilon);
}
bool nearStrikeLane(const Enemy& e)const{
 // Include a bend just outside melee range. A short detour around a
 // root can briefly take the attacker out of reach, then back in.
 // A sidestep on the far bank can close the path around a pool well
 // before melee range. The leech needs its full bite lane in DEV too.
 const V gap=player-e.pos;
 if(!outsideCircleBounds(gap,normalAttackRange(e)+1.5f))return true;
 if(outsideCircleBounds(gap,EnemySightRange))return false;
 return inMarsh()||e.type==MarshLeech||
        (inVolcano()&&caldera_rifts::possible(player,e.pos,e.radius()+.5f));
}
bool crossingFireLane(const Enemy& e,V input)const{
 const bool chasing=e.behavior==EnemyBehavior::Chase;
 if((!chasing&&outsideCircleBounds(player-e.pos,EnemySightRange))||
    e.plantedAttack()||e.type==CopperOwl)return false;
 const bool bolt=usesCinders(e);
 const bool special=enemyAbilityAvailable(e);
 const bool close=!bolt&&distance(e.pos,player)<normalAttackRange(e)+.45f;
 // A turn around an obstacle can also open a full-body charge lane.
 // Resolve the launch on that turn, before the next long stride.
 const bool charge=chargingSpecies(e.type)&&!e.chargeBusy()&&e.attack<=ContactEpsilon&&
                   e.boarChargeCd<=ContactEpsilon&&chasing&&!e.detour.turns.empty()&&
                   distance(e.pos,player)>=chargeProfile(e.type).minRange-.5f;
 if(!bolt&&!special&&!close&&!charge)return false;
 if(e.detour.unreachable&&input.x==0&&input.y==0&&!rolling()&&!knockedBack())return false;
 // The detour can go out of sight and turn back into range. A long
 // stride at any bend shifts the last firing position on that route.
 if(chasing&&!e.detour.turns.empty())return true;
 if(outsideCircleBounds(player-e.pos,EnemySightRange)||(!chasing&&!canSeePlayer(e)))return false;
 if((bolt||close)&&!clearStrikeLane(e,e.pos,player))return true;
 if(!special)return false;
 return !clearEnemyAbilityLane(enemyAbility(e.type),e.pos,player);
}
// A chase can continue to the last visible spot even when the hero has
// already left the area checked by coverTime. Stop at attack reach and
// then at the search boundary. Overshooting shifts the turn and next cast.
float investigationTime(const Enemy& e,float end)const{
 if(!e.patrolGoalActive||e.patrolWait<=0||e.detour.unreachable||!e.detour.turns.empty()||
    e.plantedAttack()||e.chargeBusy())return end;
 const V leg=e.patrolGoal-e.pos;
 const float d=length(leg),speed=enemySpeed(e.type),reach=normalAttackRange(e);
 // searchGap checks the ground and other bodies. Skip it unless the
 // pursuer could actually reach the larger of the two allowed gaps.
 if(d>reach+speed*end||(d<=reach&&d>std::max(.25f,e.radius())+.03f+speed*end))return end;
 const float limit=d>reach?reach:searchGap(e)+.03f;
 if(d<=limit||d>=limit+speed*end||canSeePlayer(e))return end;
 const V stop=e.pos+leg*((d-limit)/d);
 return std::min(end,surfaceDistance(e.pos,stop)/speed+3*ContactEpsilon);
}
// Swept attacks interpolate the hero's travel over one simulation step.
// Stop at a change of motion so that, for example, the last metres of a
// roll are not averaged together with a walk in the opposite direction.
float combatWindow(float remaining,V input,bool running,int& approaches)const{
 float end=remaining;
 auto cut=[&](float at){if(at>ContactEpsilon&&at+ContactEpsilon<end)end=at;};
 cut(rollRemaining);
 if(speedSeconds>0&&(input.x!=0||input.y!=0))cut(float(speedSeconds));
 // A thrust slows the hero through the end of recovery. A held shield
 // can start rising and stop a sprint only after that recovery.
 if(swing>0&&(spearActive()||shieldHeld))cut(swing/powerAttackRate(activePowerMelee()));
 // A tap queues the release until the minimum draw. The rest of that
 // frame already belongs to the flying arrow and its cooldown.
 if(bowReleaseQueued)cut(BowMinDrawTime-bowDrawTime);
 // A shot can expire (or explode) just before another enemy releases a
 // strike. Finish that part of the pursuit before resolving the release.
 const auto expiry=[&](const auto& shot){
  const float speed=length(shot.velocity);
  if(speed>0)cut(shot.remaining/speed);
 };
 for(const auto& shot:arrows)expiry(shot);
 for(const auto& shot:fireballs)expiry(shot);
 // A pulse has its own instant, even with no other missile in flight.
 if(rain.waveDamage>0)cut(float(nextRainHit()));
 // The impulse can resume before the get-up animation unlocks walking.
 cut(immobilizedTime());
 cut(std::max(heroKnockbackRemaining,heroKnockdownRemaining));
 for(const auto& b:boulders)cut(b.duration-b.age);
 // A sprint changes pace and a collision may cut a stride short. Stop
 // at fixed contacts even when there is no competing projectile. Only
 // predict moving intersections when the order can cancel an attack.
 const bool contested=swing>0||bowReleaseQueued||!arrows.empty()||!fireballs.empty()||
                      rain.waveDamage>0||!boulders.empty();
 bool rushing=false,storm=false,wave=false,owlChase=false;
 for(const auto& f:fissures)if(!f.struck)cut(f.delay-f.age);
 const bool travelling=input.x!=0||input.y!=0||rolling()||knockedBack();
 // All pursuers predict the same hero stride until the next event
 // shortens this interval. Keep both contact positions so a change
 // of target does not repeat the slide along a bank or a bridge rail.
 float lastSpan=-1;
 V groundDelta{},fullDelta{};
 auto heroTravel=[&](float span,bool feet=false){
  if(!travelling)return V{};
  if(knockedBack())return knockbackEnd(span)-player;
  if(heroImmobilized())return V{};
  if(span!=lastSpan){
   V motion{};
   if(rolling())motion=rollDirection*(RollSpeed*span);
   else if(length(input)>.001f)motion=normalized(input)*walkDistance(span,span,canSprintNow(),running);
   if(length(motion)>0){
    V tail=travelRemainder;
    groundDelta=travelEnd(player,motion,terrain_height::Travel::Surface,&tail)-player;
    fullDelta=groundDelta+(tail-travelRemainder);
   }else groundDelta=fullDelta=motion;
   lastSpan=span;
  }
  return feet?groundDelta:fullDelta;
 };
 if(!inTower())for(const auto& e:enemies)if(e.alive){
  // Cooldowns advance only while the enemy sees the hero. Finish that
  // interval before starting the windup, even in a long render frame.
  const auto readyAt=[&](float at){
   if(at>ContactEpsilon&&at+ContactEpsilon<end&&canSeePlayer(e))end=at;
  };
  if(e.windup<=0){
   const float recovery=std::max(float(e.attack),e.strike);
   // Start the next ordinary windup when recovery ends. Rounding that
   // instant up to a frame on every swing can move a hit past a dodge.
   if(e.type!=CopperOwl)readyAt(recovery);
   // Melee recovery plants the feet for less time than it locks
   // the next attack. A pursuit can resume at the earlier boundary.
   cut(e.strike);
   if(chargingSpecies(e.type)&&!e.chargeBusy())readyAt(std::max(recovery,float(e.boarChargeCd)));
   if(enemyAbility(e.type)!=EnemyAbility::None&&!e.abilityBusy()){
    readyAt(std::max(recovery,float(e.abilityCd)));
    if(e.type==BellKeeper)readyAt(std::max(recovery,float(e.keeperRootsCd)));
   }
   if(e.type==StoneGuardianType&&e.boulderWindup<=0)readyAt(std::max({e.strike,e.boulderRecovery,float(e.boulderCd)}));
   if(e.type==VolcanoBossType&&e.eruptionWindup<=0)readyAt(float(std::max(e.attack,e.eruptionCd)));
  }
  // Finish tracking at release. The remainder of the frame belongs
  // to the flight, even when the player is only walking past the throw.
  if(e.boulderWindup>0)cut(e.boulderWindup);
  cut(e.eruptionWindup);
  // A creature can begin a close-range attack the moment it regains
  // its footing, including when a rush stopped partway through a frame.
  cut(e.boulderRecovery);cut(e.boarRecovery);
  // Newly launched shots enter the sweep in the next substep. Keep their
  // release time and aim independent of frame duration, even without a counterattack.
  if(e.windup>0){
   const float lunge=meleeLunge(e.type).duration;
   if(lunge>0)cut(e.windup-lunge);
   cut(e.windup);
  }
  if(e.type==CopperOwl){
   using ridge::Flight;
   if(e.owlFlight==Flight::Watch){
    cut(e.owlCooldown);
    // A pursuing owl charges the storm out to its leash, even if it
    // will only cast it on re-entering the smaller sight radius.
    if(e.owlStormCd>ContactEpsilon&&e.owlStormCd+ContactEpsilon<end&&owlEngaged(e,player))cut(e.owlStormCd);
    if(e.owlGustCd>ContactEpsilon&&e.owlGustCd+ContactEpsilon<end&&owlEngaged(e,player))cut(e.owlGustCd);
    if(e.owlWhistled)cut(e.owlCooldown-(ridge::OwlCooldown-ridge::OwlRecovery));
    cut(e.flash);
    if(e.flash<=0&&owlEngaged(e,player)){
     owlChase=true;
     // A shot arrests the low pass at the point of contact. Keep its
     // chord short on a turn so recoil starts on the curved trajectory.
     if((input.x!=0||input.y!=0||rolling()||knockedBack())&&shotsNearEnemy(e,end))cut(1.f/180);
    }
   }else cut(ridge::duration(e.owlFlight)-e.owlClock);
   // The whistle locks the dive target. A long frame must not give
   // the owl extra tracking time against a sprinting hero.
   if(e.owlFlight==Flight::Above&&!e.owlWhistled)
    cut(ridge::OwlWhistleTime-e.owlClock);
   if(e.owlFlight==Flight::Dive){
    // Position is nonlinear in time. Stop this step at the actual entry
    // into the light, before projecting any missile through the next pose.
    const V delta=e.diveAt(end)-e.pos;
    const float t=owlBeamContact(e,delta);
    if(t<=1){
     const float entry=ridge::dot(delta,delta)*t;
     float lo=0,hi=end;
     while(hi-lo>.000001f){
      const float mid=(lo+hi)*.5f;
      if(ridge::dot(e.diveAt(mid)-e.pos,delta)<entry)lo=mid;else hi=mid;
     }
     cut(hi+.00002f);
    }
   }
  }
  if(e.abilityAge>=0){
   const auto& spec=e.abilityProfile();
   const float impact=spec.windup-e.abilityAge;
   cut(impact);
   cut(spec.duration()-e.abilityAge);
   if(impact<=end&&impact+spec.active>0&&travellingWave(e))wave=true;
   if(e.activeAbility()==EnemyAbility::EmberBreath){cut(impact+.35f);cut(impact+.70f);}
  }
  // A stride can slow down abruptly as it leaves a landing. Interpolating
  // one long chord puts the target behind its feet even before the slope.
  if(inRidge()&&end>1.f/480&&(!arrows.empty()||!fireballs.empty())&&
     ridge::nearLanding(e.pos,enemySpeed(e.type)*end)&&shotsNearEnemy(e,end))
   cut(1.f/480);
  // A hit from cover redirects a patrol or a search for the last
  // sighting. End the old stride on impact. The actual sweep still
  // handles walls and misses.
  if(end>ContactEpsilon&&e.type!=CopperOwl&&
     (!arrows.empty()||!fireballs.empty())&&shotsNearEnemy(e,end)&&!canSeePlayer(e)){
   const bool searching=e.behavior==EnemyBehavior::Chase;
   // The next search leg may not have been planned yet.
   if(searching&&e.detour.turns.empty()&&!e.plantedAttack())cut(1.f/480);
   const auto alert=[&](const auto& shot,float padding){
    const auto path=shotStep(shot,end,{});
    V stride{};
    if(path.span>0&&e.patrolGoalActive&&!e.plantedAttack()&&!e.chargeBusy()){
     if(!searching)stride=terrain_height::step(location,e.pos,patrolCourse(e,path.span)*path.span);
     else if(!e.detour.turns.empty())stride=terrain_height::step(location,e.pos,detourStride(e,path.span));
    }
    const float t=shotContact(shot.pos-e.pos,shot.velocity,e.radius()+padding,path.last,
                              shot.flight.offset,path.seconds,stride);
    if(t>0&&t<=1)cut(t*path.span+2*ContactEpsilon);
   };
   for(const auto& shot:arrows)alert(shot,ArrowContactRadius);
   for(const auto& shot:fireballs)alert(shot,SpellContactRadius);
  }
  // Sight may open before the attack itself clears a trunk. The last
  // sidestep matters even if it happens during the attacker's recovery.
  if(end>1.f/480&&crossingFireLane(e,input))cut(1.f/480);
  // Two approaching bodies can cross the avoidance threshold within
  // one long frame, especially when one of them is charging. Limit
  // only the time during which they can steer around one another.
  constexpr float crowdStep=1.f/240;
  if(end>crowdStep&&e.behavior==EnemyBehavior::Chase&&!e.owlOverhead()&&!e.plantedAttack()){
   for(const auto& other:enemies)if(other.alive&&other.id!=e.id&&!other.owlOverhead()){
    const float speed=other.boarRush>0?chargeProfile(other.type).speed:enemySpeed(other.type);
    const float near=e.radius()+other.radius()+BypassLookahead+end*(enemySpeed(e.type)+speed);
    if(!outsideCircleBounds(other.pos-e.pos,near)){cut(crowdStep);break;}
   }
  }
  // A sprint changes the pursuit angle next to a prop. Close to the
  // sight limit the hero can also leave the old position behind before
  // the enemy takes its own stride. Refine only those two crossings.
  if(end>1.f/480&&travelling&&!outsideCircleBounds(player-e.pos,EnemySightRange)&&
     !e.plantedAttack()&&!e.chargeBusy()&&e.detour.turns.empty()&&enemyAbilityAvailable(e)){
   const float d=distance(e.pos,player);
   if(d<EnemySightRange&&d>normalAttackRange(e)){
    const float travel=BootsSpeed*RunMultiplier*(1+ShrineBonus)*end;
    if(d+travel>=EnemySightRange&&distance(e.pos,player+heroTravel(end,true))>=EnemySightRange)cut(1.f/480);
    const bool changing=running?animation.runBlend<1:animation.runBlend>0;
    if(changing&&end>1.f/120&&!clearEnemySegment(e.pos,player,e.radius()+travel))cut(1.f/120);
   }
  }
  cut(e.boarWindup);cut(e.boarRush);
  rushing|=e.boarRush>0;
  if(e.type==CopperOwl&&e.owlFlight==ridge::Flight::Storm)storm=true;
  if(contested&&e.type==CopperOwl){
   // The animation crosses the ground-attack ceiling once during each
   // ascent or descent. Split there, so contact uses the correct pose.
   const bool high=e.highOwl();
   if(high!=e.highOwl(end)){
    float lo=0,hi=end;
    while(hi-lo>.000001f){
     const float mid=(lo+hi)*.5f;
     if(e.highOwl(mid)==high)lo=mid;else hi=mid;
    }
    cut(std::max(.00002f,hi+.000001f));
   }
  }
  if(e.type==DesertBossType&&(inDesert()||testSummon(e.id))){
   // The cast holds the Dune in place independently of melee recovery.
   cut(e.sandCastPulse);
   if(e.sandPrisonCd<end&&canSeePlayer(e))
    cut(std::max(2*ContactEpsilon,float(e.sandPrisonCd)));
  }
 }
 // Entering the taper changes pursuit to a point between the posts.
 // Give each heading only its own part of the stride.
 if(inRidge()&&ridge::nearBridgeLanding(player,0)&&end>4*ContactEpsilon&&travelling){
  const V axis=normalized(ridge::BridgeB-ridge::BridgeA);
  for(int side:{1,-1}){
   const V from=player-(side==1?ridge::BridgeA:ridge::BridgeB),dir=axis*float(side);
   const float margin=bridgeEntryMargin(from,dir);
   if(std::abs(margin)>BootsSpeed*RunMultiplier*(1+ShrineBonus)*end+.0001f)continue;
   auto crossed=[&](float t){return (margin>=0)!=(bridgeEntryMargin(from+heroTravel(t,true),dir)>=0);};
   if(!crossed(end))continue;
   const auto [lo,hi]=bracketTurn(end,crossed);
   cut((lo+hi)*.5f);
  }
 }
 const float beforeApproach=end;
 // A riverbank or a cliff can stop a retreat before the pursuer
 // catches up. Keep the end of the run and its blocked remainder
 // separate, even when both positions end up back in sight.
 if(approaches<4&&end>.0002f&&!rolling()&&!knockedBack()&&!heroImmobilized()&&
    !inTower()&&(input.x!=0||input.y!=0)){
  const V direction=normalized(input);
  const bool sprint=canSprintNow();
  auto contactAt=[&](float t){
   const V stride=direction*walkDistance(t,t,sprint,running);
   return heroGroundContact(player,terrain_height::playerStep(location,player,stride));
  };
  const float contact=contactAt(end);
  if(contact<1&&(inRidge()||inMarsh())){
   cut(std::max(.0015f,end*contact));
  }else if(contact<=1&&contactAt(.0001f)>1){
   float a=0,b=end;
   while(b-a>.00002f){
    const float mid=(a+b)*.5f;
    if(contactAt(mid)<=1)b=mid;else a=mid;
   }
   cut(b);
  }
 }
 if(end>.0015f&&(rolling()||approaches>=4)&&!knockedBack()&&!heroImmobilized()&&(inRidge()||inMarsh())){
  const V stride=rolling()?rollDirection*(RollSpeed*end):normalized(input)*walkDistance(end,end,canSprintNow(),running);
  if(length(stride)>.012f){
   const float k=heroGroundContact(player,terrain_height::playerStep(location,player,stride));
   cut(std::max(.0015f,end*k));
  }
 }
 // Bound speculative cuts if a crowd prevents the predicted stride.
 // Cover may require two more boundaries for re-entry through a gap.
 if(end>ContactEpsilon&&!inTower()&&approaches<6){
  // Windup and recovery plant the feet, but the last sighting can
  // still move. Only the actual rush has a separate swept path.
  for(const auto& e:enemies)if(e.alive&&e.boarRush<=0){
   if(e.type==CopperOwl){
    if(e.owlFlight==ridge::Flight::Watch)cut(owlWatchTime(e,end,heroTravel));
    continue;
   }
   if(e.behavior==EnemyBehavior::Chase&&approaches<4)cut(investigationTime(e,end));
   // A narrow gap can separate a melee target from the attacker even
   // inside the attack radius. Preserve the final hidden part of the step.
   // The attack plants the feet, not the last sighting. A target
   // dodging behind cover during recovery still leaves a pursuit goal.
   const bool watching=e.behavior==EnemyBehavior::Chase&&
       (rolling()||knockedBack()||input.x!=0||input.y!=0);
   const bool nearby=(!e.plantedAttack()||watching)&&nearStrikeLane(e);
   // A retreat can leave sight during recovery, outside the strike lane.
   // Split at that boundary so the memory tracks the last visible feet.
   if(!nearby&&!watching&&(e.attack>ContactEpsilon||e.plantedAttack())&&e.type!=DesertBossType&&
      e.type!=StoneGuardianType&&e.type!=VolcanoBossType&&!chargingSpecies(e.type)&&
      enemyAbility(e.type)==EnemyAbility::None)continue;
   // A roll or retreat may leave reach during this very first step.
   // Commit against the opening feet before integrating the escape.
   // At rest keep the full warning on the first presented frame.
   if(travelling&&!approaches&&end>.0001f&&e.attack<=ContactEpsilon&&!e.plantedAttack()&&
      !outsideCircleBounds(player-e.pos,normalAttackRange(e))&&distance(player,e.pos)<normalAttackRange(e)&&
      canSeePlayer(e)&&clearStrikeLane(e,e.pos,player)&&length(heroTravel(end))>0)cut(.0001f);
   if(approaches<4&&e.patrolBlocked==0&&!e.detour.unreachable)cut(approachTime(e,end,heroTravel));
   if(nearby||e.type==DesertBossType||e.type==VolcanoBossType||e.type==StoneGuardianType||
      chargingSpecies(e.type)||enemyAbility(e.type)!=EnemyAbility::None)
    cut(coverTime(e,end,heroTravel));
  }
 }
 // An earlier contact or change of course can supersede an attempted
 // split. Only count the approach when this step reaches its boundary.
 const float approachEnd=end;
 // Predict a time boundary only. The actual sweeps still check terrain.
 if(end>0&&(rushing||storm||wave||owlChase||!cinders.empty()||!venomGlobs.empty()||!shardBolts.empty())){
  V motion=heroTravel(end);
  // A rush, shard or expanding ring sweeps a moving target. Even with
  // no counterattack, following a chord through a turn or a stop can
  // put the target on the wrong side of that sweep.
  if(rushing||storm||wave||owlChase){
   while(end>4*ContactEpsilon&&(motion.x!=0||motion.y!=0)){
    const V middle=heroTravel(end*.5f);
    if(distance(middle,motion*.5f)<=.00025f)break;
    end*=.5f;motion=middle;
   }
  }
  const float span=end;
  if(contested&&wave)for(const auto& e:enemies)if(e.alive&&e.abilityAge>=0&&travellingWave(e)){
   const auto contact=waveContact(e,span,e.pos,e.pos,player,player+motion);
   if(contact.elapsed>=0)cut(contact.elapsed+.00002f);
  }
  // An arrow can end the storm, but an earlier fatal pulse must also
  // stop a queued shot before the string is released.
  if(contested&&storm)for(const auto& e:enemies)if(e.alive&&e.type==CopperOwl&&e.owlFlight==ridge::Flight::Storm){
   const float protection=rolling()?std::max(0.f,RollProtection-(RollDuration-rollRemaining)):0.f;
   const auto path=stormStep(e,player,motion,span,protection);
   if(path.contact>=0)cut(path.contact+.00002f);
  }
  if(contested&&rushing)for(const auto& e:enemies)if(e.alive&&e.boarRush>0){
   const V delta=e.boarDirection*(chargeProfile(e.type).speed*span);
   const bool last=e.boarRush-span<.000001f;
   const float wall=chargeObstacleTime(e,delta,last);
   if(wall<=1)cut(wall*span+.00002f);
   if(!e.boarHit){
    const float t=shotContact(e.pos-player,delta-motion,e.radius()+HeroBodyRadius,last,e.strideRemainder);
    if(t<=1&&t<=wall)cut(t*span+.00002f);
   }
  }
  auto approaching=[&](const auto& shot,float radius=.42f){
   const float speed=length(shot.velocity);
   if(speed<=0||shot.remaining<=0)return;
   const V from=shot.pos-player+shot.flight.offset-travelRemainder;
   float hi=std::min(end,shot.remaining/speed);
   if(outsideCircleBounds(from,radius+speed*hi+length(motion)))return;
   V travel=hi==span?motion:heroTravel(hi);
   float t=segmentCircle(from,shot.velocity*hi-travel,{},radius);
   // A straight chord may invent or skip a glancing hit while the hero
   // changes speed or stops at a wall. Shorten only the ambiguous slice.
   while(t!=0&&hi>4*ContactEpsilon&&(travel.x!=0||travel.y!=0)){
    const V middle=heroTravel(hi*.5f);
    const float bend=distance(middle,travel*.5f);
    // A very small acceleration can still reverse a grazing result.
    // Refine only when the chord can cross the edge of the hit circle.
    if(bend<=.000012f)break;
    const V chord=shot.velocity*hi-travel;
    if(t>1&&segmentCircle(from,chord,{},radius+2*bend)>1)break;
    if(t<=1&&bend<=.00025f&&segmentCircle(from,chord,{},radius-2*bend)<=1)break;
    hi*=.5f;cut(hi);
    travel=middle;
    t=segmentCircle(from,shot.velocity*hi-travel,{},radius);
   }
   if(!contested||t>1)return;
   // During a sprint transition the average speed to contact differs
   // from the average over the whole frame. Refine only a nearby hit
   // that is racing a counterattack or an interruption.
   if(t==0||(travel.x==0&&travel.y==0))hi*=t;
   else{
    float lo=0;
    while(hi-lo>ContactEpsilon){
     const float mid=(lo+hi)*.5f;
     if(segmentCircle(from,shot.velocity*mid-heroTravel(mid),{},radius)<=1)hi=mid;else lo=mid;
    }
   }
   cut(hi+2*ContactEpsilon);
  };
  for(const auto& shot:cinders)approaching(shot);
  for(const auto& shot:venomGlobs)approaching(shot);
  for(const auto& shot:shardBolts)approaching(shot,HeroBodyRadius+ShardThickness+ImpactEdge);
 }
 // Player projectiles are ordered after movement, when both ends of a
 // stride are known. Only a scheduled weapon contact needs a boundary.
 if(swing>0){
  const auto style=activePowerMelee();
  const auto strikes=strikeTimes(style);
  for(float at:{strikes.first,strikes.second})
   if(at>0)cut((swing-(meleeDuration-at))/powerAttackRate(style));
 }
 if(end==approachEnd&&end<beforeApproach&&approaches<6)++approaches;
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
                            immobilizedTime()});
 return {attackSeconds,enchantmentTime(Spell::Fury),defenseSeconds,enchantmentTime(Spell::StoneSkin),
         shieldHeld&&!bowDrawing&&shieldDurability(equipment[2])>0,ready,1.f,{}};
}
bool furyActive(ImpactTime when)const{
 return when.step?when.active(when.step->fury):enchantmentTime(Spell::Fury)>0;
}
bool guardAt(ImpactTime when)const{
 if(!when.step)return guarding();
 return when.step->held&&shieldDurability(equipment[2])>0&&
        when.elapsed+ContactEpsilon>=when.step->guardReady&&when.step->beforeInterruption(when.elapsed);
}
void applyEnemyHit(const CombatStep* step,const IncomingHit& hit){
 const ImpactTime when{step,hit.elapsed};
 takeMonsterDamage(incomingDamage(hit.amount,hit.type,when)*hit.multiplier,hit.at,hit.hurtTime,
                   hit.away,hit.type,hit.source,when);
}
void enemyContact(CombatStep* step,const IncomingHit& hit){
 if(!step){applyEnemyHit(nullptr,hit);return;}
 // Swings, volleys and charges are detected in separate passes. Their
 // order determines the fatal hit and recoil even without a shield.
 // Keep equal-time contacts stable, including the last block before a break.
 auto& hits=step->contacts;
 auto next=std::upper_bound(hits.begin(),hits.end(),hit.elapsed,
                            [](float at,const IncomingHit& other){return at<other.elapsed;});
 hits.insert(next,hit);
}
