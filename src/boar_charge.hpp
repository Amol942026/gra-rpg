// Included inside Game. The charge shares ordinary creature collision steps.
static void faceCharge(Enemy& e,V direction){
 if(length(direction)<.001f)return;
 e.animation.faceAim(direction.x,direction.y,e.type!=BoarType);
}
static void finishCharge(Enemy& e){
 const float recovery=chargeProfile(e.type).recovery;
 if(e.type==FrostLynx)e.lynxLandingFrom=.25f+.57f*(1-std::clamp(e.boarRush/LynxPounce.duration,0.f,1.f));
 e.boarWindup=e.boarRush=0;e.boarRecovery=recovery;
}
static void endChargeRecovery(Enemy& e){
 e.boarRecovery=0;e.boarDirection=e.boarAim={};e.boarHit=false;
}
void cancelCharges(){
 for(auto& e:enemies){
  if(e.chargeBusy())e.boarChargeCd=std::max(e.boarChargeCd,double(BoarChargeFirstDelay));
  // The recovery itself locks attacks. Carry the remaining lock across
  // a field change only when the charge animation is being cancelled.
  e.attack=std::max(e.attack,double(e.boarRecovery));
  e.boarWindup=e.boarRush=0;endChargeRecovery(e);
 }
}
bool prepareCharge(Enemy& e,float dt,bool visible,float range){
 if(!e.alive||!chargingSpecies(e.type)||
    !(testSummon(e.id)||enemyInfo(e.type).realm==location))return false;
 const auto& charge=chargeProfile(e.type);
 if(visible||e.chargeBusy())e.boarChargeCd=std::max(0.,e.boarChargeCd-dt);
 if(e.boarWindup>0){e.boarAim=player;faceCharge(e,e.boarAim-e.pos);return true;}
 if(e.boarRush>0)return true;
 if(e.boarRecovery>0){
  if(e.boarRecovery>dt+ContactEpsilon)return true;
  endChargeRecovery(e);
  return false;
 }
 // Short rushes need a closer approach. Leave the hero's radius as a
 // margin so a stationary target is inside the sweep before it ends.
 const float reach=rushRange(e);
 if(dt>0&&visible&&range>=charge.minRange-ImpactEdge&&range<=reach+ImpactEdge&&e.boarChargeCd<=ContactEpsilon&&e.attack<=0&&e.windup<=0&&e.strike<=0){
  // Keep approaching until the whole body can reach first contact.
  const V run=normalized(player-e.pos)*std::max(0.f,range-e.radius()-HeroBodyRadius);
  if(chargeObstacleTime(e,run)<=1.f)return false;
  e.boarAim=player;e.boarDirection=normalized(player-e.pos);e.boarHit=false;e.boarWindup=charge.windup;
  e.behavior=EnemyBehavior::Chase;e.patrolGoalActive=false;e.patrolBlocked=0;e.patrolWait=.7f;e.recoil={};
  faceCharge(e,e.boarDirection);return true;
 }
 return false;
}
float chargeObstacleTime(const Enemy& e,V delta,bool last=true)const{
 float first=2;const float radius=e.radius();
 auto contact=[&](V center,float gap){
  V offset=e.pos-center;
  if(std::abs(offset.x)>gap+std::abs(delta.x)+ImpactEdge||std::abs(offset.y)>gap+std::abs(delta.y)+ImpactEdge)return 2.f;
  // Constraint resolution leaves a body exactly touching nearby scenery.
  // Contact behind or alongside the boar must allow it to move away.
  // Keep the subpixel carry at the start of the sweep. Adding it to
  // delta tilts the ray and can skip its closest point between two ticks.
  const V start=offset+e.strideRemainder;
  if(start.x*start.x+start.y*start.y<=gap*gap+.0002f&&start.x*delta.x+start.y*delta.y>=0)return 2.f;
  return shotContact(offset,delta,gap,last,e.strideRemainder);
 };
 for(const auto& prop:props)if(prop.type!=RidgeRefuge||!inRidge())anyPropContact(prop,[&](V center,float r){
  first=std::min(first,contact(center,radius+r+.002f));return first<=0;
 });
 for(int k=0;k<ShrineCount;k++)if(const auto* shrine=this->shrine(k))first=std::min(first,contact(shrine->pos,radius+ShrineRadius+.002f));
 for(const auto& chest:chests)if(chest.location==location)first=std::min(first,contact(chest.pos,radius+ChestRadius+.002f));
 // Use the same ground bodies as ordinary pursuit and crowd separation.
 for(const auto& other:enemies)if(&other!=&e&&other.alive&&!other.owlOverhead()){
  first=std::min(first,contact(other.pos,radius+other.radius()+.002f));
 }
 const float low=MapWalkMin+radius,high=MapWalkMax-radius;
 if(delta.x>0)first=std::min(first,std::max(0.f,(high-e.pos.x-e.strideRemainder.x)/delta.x));
 if(delta.x<0)first=std::min(first,std::max(0.f,(low-e.pos.x-e.strideRemainder.x)/delta.x));
 if(delta.y>0)first=std::min(first,std::max(0.f,(high-e.pos.y-e.strideRemainder.y)/delta.y));
 if(delta.y<0)first=std::min(first,std::max(0.f,(low-e.pos.y-e.strideRemainder.y)/delta.y));
 if(inDesert())first=std::min(first,contact(DesertOasis,radius+OasisRadius+.002f));
 if(hasFountains())for(V fountain:fountains())first=std::min(first,contact(fountain,radius+FountainRadius+.002f));
 // Check posts on the same path used to decide whether to start a rush.
 // The ground samples below can miss a single tangent on a curved support.
 if(inRidge()&&!ridgeLight.structureBlocked(e.pos,radius+.002f)){
  auto post=[&](V,V,V center,float gap){return contact(center,gap);};
  first=std::min(first,ridgeStructureContact(ridgeLight,e.pos,delta,radius+.002f,post));
 }
 if(inVolcano()||inRidge()||inMarsh()){
  // A motion substep is short, but refine the bank contact before applying
  // the sweep against the hero. A target across lava stays out of reach.
  const float limit=std::min(1.f,first);
  const int samples=std::max(4,int(std::ceil(length(delta)*limit/.15f)));
  // Near a bank an actor may already be inside the safety margin.
  // Allow it to run out of that margin while still sweeping its body.
  const float pad=blockedGround(e.pos,radius+.002f)?radius:radius+.002f;
  const auto blocked=[&](float t){return blockedGround(e.pos+(delta*t+e.strideRemainder),pad);};
  for(int i=1;i<=samples;i++){
   float high=limit*float(i)/samples;
   float low=limit*float(i-1)/samples;
   if(!blocked(high)){
    const float t=groundInterior(e.pos+delta*low,delta*(high-low),pad);
    if(t>1)continue;
    high=low+(high-low)*t;
   }
   for(int n=0;n<8;n++){
    const float mid=(low+high)*.5f;
    if(blocked(mid))high=mid;
    else low=mid;
   }
   first=std::min(first,low);break;
  }
 }
 return first;
}
void resolveChargeContact(const Enemy& e,const ChargeContact& contact,CombatStep* combat){
 if(contact.dodged){
  sound(Cue::Dodge,contact.hit.at);effects.push_back({contact.hit.at,"UNIK",.65f,3});
 }else{
  enemyContact(combat,contact.hit);
  if(e.type==CinderhornType)sound(Cue::CinderhornAttack,contact.point);
 }
}
void advanceCharge(Enemy& e,float dt,V heroFrom,V heroTo,bool wasRolling,float rollAge,CombatStep* combat=nullptr,float offset=0){
 if(dt<=0)return;
 const auto& charge=chargeProfile(e.type);
 float remaining=dt,elapsed=0;
 if(e.boarWindup>0){
  float used=std::min(remaining,e.boarWindup);e.boarWindup=std::max(0.f,e.boarWindup-used);remaining-=used;elapsed+=used;
  if(e.boarWindup<.000001f){
   e.boarWindup=0;e.boarAim=heroFrom+(heroTo-heroFrom)*(elapsed/dt);e.boarDirection=normalized(e.boarAim-e.pos);
   e.boarChargeCd=charge.cooldown;e.boarHit=false;
   if(length(e.boarDirection)<.5f||dead()){finishCharge(e);}
   else{
    e.boarRush=charge.duration;e.boarCharges++;faceCharge(e,e.boarDirection);
    if(e.type==BoarType)e.animation.facingAngle=e.animation.targetAngle;
    if(e.type==CinderhornType)e.animation.phase=0;
    const Cue rush=e.type==CinderhornType?Cue::CinderhornCharge:e.type==SlateIbex?Cue::IbexRush:
                   e.type==FrostLynx?Cue::LynxPounce:Cue::BoarRush;
    sound(rush,e.pos);
   }
  }
 }
 if(remaining>0&&e.boarRush>0){
  const float used=std::min(remaining,e.boarRush);
  // Rushes also span many short body steps. Carry only the rounding of
  // the previous step, never motion blocked by scenery or another actor.
  const V delta=e.boarDirection*(charge.speed*used);
  const bool last=e.boarRush-used<.000001f;
  const float obstacle=chargeObstacleTime(e,delta,last);
  float travel=std::min(1.f,obstacle);
  V from=heroFrom+(heroTo-heroFrom)*(elapsed/dt),to=heroFrom+(heroTo-heroFrom)*((elapsed+used)/dt);
  const float contact=shotContact(e.pos-from,delta-(to-from),e.radius()+HeroBodyRadius,last,e.strideRemainder);
  bool stoppedOnHero=false;
  if(!e.boarHit&&!dead()&&contact<=travel){
   e.boarHit=true;V heroAt=from+(to-from)*contact;
   const float at=elapsed+used*contact;
   const bool dodge=wasRolling&&canEvadeAt({combat,offset+at})&&rollProtects(rollAge+at);
   const ChargeContact result{e.id,{offset+at,float(e.damage()),heroAt,.25f,e.boarDirection,DamageType::Physical,
                              enemyAttackSource(e.type),charge.multiplier},e.pos+delta*contact,dodge};
   if(combat&&combat->pendingCharges)combat->pendingCharges->push_back(result);
   else resolveChargeContact(e,result,combat);
   if(!dodge&&e.type!=BoarType){travel=contact;stoppedOnHero=true;}
  }
  const V before=e.pos;
  const V stride=delta*travel+e.strideRemainder;
  e.pos=before+stride;
  e.strideRemainder=travel>=1?stride-(e.pos-before):V{};
  e.boarRush=std::max(0.f,e.boarRush-used);remaining-=used;elapsed+=used;
  if(obstacle<=1||last||stoppedOnHero){
   if(obstacle<=1)sound(Cue::Step,e.pos);
   // Contact can stop the run in the middle of this collision step.
   // The rest of the step already belongs to recovery.
   remaining+=used*(1-travel);
   finishCharge(e);
  }
 }
 if(remaining>0&&e.boarRecovery>0){
  e.boarRecovery=std::max(0.f,e.boarRecovery-remaining);
  if(e.boarRecovery<.000001f)endChargeRecovery(e);
 }
}
