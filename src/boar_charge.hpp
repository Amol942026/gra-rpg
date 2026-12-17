// Included inside Game. The charge shares ordinary creature collision steps.
static void faceCharge(Enemy& e,V direction){
 if(length(direction)<.001f)return;
 e.animation.faceAim(direction.x,direction.y,e.type!=BoarType);
}
static void finishCharge(Enemy& e){
 const float recovery=chargeProfile(e.type).recovery;
 if(e.type==FrostLynx)e.lynxLandingFrom=.25f+.57f*(1-std::clamp(e.boarRush/LynxPounce.duration,0.f,1.f));
 e.boarWindup=e.boarRush=0;e.boarRecovery=recovery;
 e.attack=std::max(e.attack,recovery);
}
void cancelCharges(){
 for(auto& e:enemies){
  if(e.chargeBusy())e.boarChargeCd=std::max(e.boarChargeCd,BoarChargeFirstDelay);
  e.boarWindup=e.boarRush=e.boarRecovery=0;e.boarDirection=e.boarAim={};e.boarHit=false;
 }
}
bool prepareCharge(Enemy& e,float dt,bool visible,float range){
 if(!e.alive||!chargingSpecies(e.type)||
    !(testSummon(e.id)||enemyInfo(e.type).realm==location))return false;
 const auto& charge=chargeProfile(e.type);
 if(visible||e.chargeBusy())e.boarChargeCd=std::max(0.f,e.boarChargeCd-dt);
 if(e.boarWindup>0){e.boarAim=player;faceCharge(e,e.boarAim-e.pos);return true;}
 if(e.boarRush>0||e.boarRecovery>0)return true;
 if(dt>0&&visible&&range>=charge.minRange&&range<=(e.type==FrostLynx?charge.speed*charge.duration+e.radius():EnemySightRange)&&e.boarChargeCd<=.00001f&&e.attack<=0&&e.windup<=0&&e.strike<=0){
  // Keep approaching until the whole body can reach first contact.
  const V run=normalized(player-e.pos)*std::max(0.f,range-e.radius()-HeroBodyRadius);
  if(chargeObstacleTime(e,run)<=1.f)return false;
  e.boarAim=player;e.boarDirection=normalized(player-e.pos);e.boarHit=false;e.boarWindup=charge.windup;
  e.behavior=EnemyBehavior::Chase;e.patrolGoalActive=false;e.patrolBlocked=0;e.patrolWait=.7f;e.recoil={};
  faceCharge(e,e.boarDirection);return true;
 }
 return false;
}
float chargeObstacleTime(const Enemy& e,V delta)const{
 float first=2;const float radius=e.radius();
 auto contact=[&](V center,float gap){
  V offset=e.pos-center;
  if(std::abs(offset.x)>gap+std::abs(delta.x)||std::abs(offset.y)>gap+std::abs(delta.y))return 2.f;
  // Constraint resolution leaves a body exactly touching nearby scenery.
  // Contact behind or alongside the boar must allow it to move away.
  if(offset.x*offset.x+offset.y*offset.y<=gap*gap+.0002f&&offset.x*delta.x+offset.y*delta.y>=0)return 2.f;
  return segmentCircle(e.pos,delta,center,gap);
 };
 for(const auto& prop:props)if(prop.type!=RidgeRefuge||!inRidge())anyPropContact(prop,[&](V center,float r){
  first=std::min(first,contact(center,radius+r+.002f));return first<=0;
 });
 for(int k=0;k<ShrineCount;k++)if(const auto* shrine=this->shrine(k))first=std::min(first,contact(shrine->pos,radius+ShrineRadius+.002f));
 for(const auto& chest:chests)if(chest.location==location)first=std::min(first,contact(chest.pos,radius+ChestRadius+.002f));
 for(const auto& other:enemies)if(&other!=&e&&other.alive){
  first=std::min(first,contact(other.pos,radius+other.radius()+.002f));
 }
 const float low=MapWalkMin+radius,high=MapWalkMax-radius;
 if(delta.x>0)first=std::min(first,std::max(0.f,(high-e.pos.x)/delta.x));
 if(delta.x<0)first=std::min(first,std::max(0.f,(low-e.pos.x)/delta.x));
 if(delta.y>0)first=std::min(first,std::max(0.f,(high-e.pos.y)/delta.y));
 if(delta.y<0)first=std::min(first,std::max(0.f,(low-e.pos.y)/delta.y));
 if(inDesert())first=std::min(first,contact(DesertOasis,radius+2.45f+.002f));
 if(hasFountains())for(V fountain:fountains())first=std::min(first,contact(fountain,radius+FountainRadius+.002f));
 if(inVolcano()||inRidge()||inMarsh()){
  // A motion substep is short, but refine the bank contact before applying
  // the sweep against the hero. A target across lava stays out of reach.
  const float limit=std::min(1.f,first);
  const int samples=std::max(4,int(std::ceil(length(delta)*limit/.15f)));
  for(int i=1;i<=samples;i++){
   float high=limit*float(i)/samples;
   const auto blocked=[&](float t){return blockedGround(e.pos+delta*t,radius+.002f);};
   if(!blocked(high))continue;
   float low=limit*float(i-1)/samples;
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
  float used=std::min(remaining,e.boarRush);V delta=e.boarDirection*(charge.speed*used);
  float obstacle=chargeObstacleTime(e,delta);float travel=std::min(1.f,obstacle);
  V from=heroFrom+(heroTo-heroFrom)*(elapsed/dt),to=heroFrom+(heroTo-heroFrom)*((elapsed+used)/dt);
  float contact=segmentCircle(e.pos-from,delta-(to-from),{},e.radius()+HeroBodyRadius);
  bool stoppedOnHero=false;
  if(!e.boarHit&&!dead()&&contact<=travel){
   e.boarHit=true;V heroAt=from+(to-from)*contact;
   if(wasRolling&&canEvadeAt({combat,offset+elapsed+used*contact})&&rollProtects(rollAge+elapsed+used*contact)){sound(Cue::Dodge,heroAt);effects.push_back({heroAt,"UNIK",.65f,3});}
   else{
    enemyContact(combat,{offset+elapsed+used*contact,float(e.damage()),heroAt,.25f,e.boarDirection,DamageType::Physical,enemyAttackSource(e.type),charge.multiplier});
    if(e.type!=BoarType){if(e.type==CinderhornType)sound(Cue::CinderhornAttack,e.pos+delta*contact);travel=contact;stoppedOnHero=true;}
   }
  }
  e.pos=e.pos+delta*travel;e.boarRush=std::max(0.f,e.boarRush-used);remaining-=used;elapsed+=used;
  if(obstacle<=1||e.boarRush<.000001f||stoppedOnHero){
   if(obstacle<=1)sound(Cue::Step,e.pos);
   finishCharge(e);
  }
 }
 if(remaining>0&&e.boarRecovery>0){
  e.boarRecovery=std::max(0.f,e.boarRecovery-remaining);
  if(e.boarRecovery<.000001f){e.boarRecovery=0;e.boarDirection=e.boarAim={};e.boarHit=false;}
 }
}
