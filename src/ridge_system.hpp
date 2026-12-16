#pragma once
// Included inside Game. Each lock, light setting and inhabitant survives a return to the tower.
void addHighlandBeasts(std::vector<Enemy>& residents,const std::vector<Prop>& scenery){
 struct Habitat { int type; V home; };
 static constexpr Habitat habitats[]={
  {FrostLynx,{31,108}},{ShardHedgehog,{39,100}},{FrostLynx,{49,85}},{ShardHedgehog,{56,78}},
  {FrostLynx,{78,62}},{ShardHedgehog,{83,54}},{ShardHedgehog,{100,79}},{FrostLynx,{98,38}}
 };
 for(int i=0;i<int(std::size(habitats));++i){
  const int id=5100+i;
  if(std::any_of(residents.begin(),residents.end(),[&](const Enemy& e){return e.id==id;}))continue;
  const auto [type,home]=habitats[i];
  const auto& info=enemyInfo(type);
  const auto fits=[&](V at){
   if(ridge::margin(at)<info.radius+.35f||ridge::Light{}.blocked(at,info.radius))return false;
   for(const auto& prop:scenery)if(distance(at,prop.pos)<info.radius+propRadius(prop.type)+.30f)return false;
   for(const auto& e:residents)if(distance(at,e.home)<info.radius+e.radius()+.55f)return false;
   return true;
  };
  V at=home;bool found=fits(at);
  for(int ring=1;!found&&ring<=12;++ring)for(int j=0;!found&&j<16;++j){
   const float angle=(j+.37f*i)*AnimationPi/8;
   at=home+V{std::cos(angle),std::sin(angle)}*(ring*.50f);found=fits(at);
  }
  if(!found)continue;
  const auto guardian=std::find_if(residents.begin(),residents.end(),[](const Enemy& e){return e.type==CopperOwl;});
  residents.insert(guardian,makeEnemy(id,type,at));
 }
}
static void clearRidgeCrossings(std::vector<Prop>& scenery,const std::vector<Enemy>& residents){
 for(auto& prop:scenery){
  auto overlaps=[&](V at){
   return ridge::sceneryOverBridge(at,prop.type,prop.size)||ridge::sceneryOverSolarIce(at,prop.type,prop.size);
  };
  if(!overlaps(prop.pos))continue;
  const V old=prop.pos;
  const float phase=(hash(int(old.x*10),int(old.y*10))%24)*AnimationPi/12;
  bool placed=false;
  for(int ring=1;ring<=24&&!placed;ring++)for(int i=0;i<24;i++){
   const float angle=phase+i*AnimationPi/12;
   const V candidate=old+V{std::cos(angle),std::sin(angle)}*(ring*.50f);
   if(ridge::landMargin(candidate)<1.35f||ridge::road(candidate)<2.05f||overlaps(candidate))continue;
   if(std::any_of(scenery.begin(),scenery.end(),[&](const Prop& p){return &p!=&prop&&distance(candidate,p.pos)<2.1f+propRadius(p.type);})||
      std::any_of(residents.begin(),residents.end(),[&](const Enemy& e){return distance(candidate,e.home)<2.f;}))continue;
   prop.pos=candidate;placed=true;break;
  }
 }
}
void buildRidge(){
 props.clear();enemies.clear();forage.clear();
 props.push_back({ridge::Portal,13,1});
 props.push_back({ridge::Refuge,RidgeRefuge,1.76f});
 props.push_back({ridge::Dome,RidgeDome,2.50f});
 for(V p:ridge::Mirrors)props.push_back({p,RidgeMirror,.96f});
 props.push_back({ridge::SolarArch,RidgeGate,1.28f});
 props.push_back({ridge::Vault+V{1.8f,-2.8f},RidgeGate,.94f});
 auto resident=[&](V at,int type){
  enemies.push_back(makeEnemy(5000+int(enemies.size()),type,at));
 };
 resident({34,106},SlateIbex);resident({45.7f,89.8f},EclipseMoth);
 resident({52,82},SlateIbex);resident({55,80},SlateIbex);resident({72,62},EclipseMoth);
 resident({82,64},SlateIbex);resident({94,78},EclipseMoth);resident({95,42},EclipseMoth);
 resident(ridge::Arena,CopperOwl);
 addHighlandBeasts(enemies,props);
 props.push_back({ridge::Pass+V{-2.8f,-2.3f},RidgeCairn,1.f});
 props.push_back({ridge::Fork+V{2.8f,1.9f},RidgeMeridian,1.06f});
 props.push_back({ridge::Vault+V{-3,2},RidgeMeridian,.89f});
 for(int y=16;y<124;y+=3)for(int x=13;x<123;x+=3){
  const unsigned seed=hash(x+671,y+317);const V at{x+.2f+float(seed%191)*.012f,y+.2f+float((seed/191)%191)*.012f};
  if(ridge::margin(at)<.85f||ridge::road(at)<2.05f||distance(at,ridge::Arena)<7.8f||
     distance(at,ridge::Vault)<2.8f||distance(at,ridge::Arrival)<2.8f)continue;
  const int roll=(seed>>11)%100;
  const bool lower=at.y>65;
  if(roll>=(lower?66:46))continue;
  const int type=lower&&roll<16?RidgePine:lower&&roll<34?RidgeJuniper:roll<9?RidgeMeridian:
                 roll<(lower?42:19)?RidgeCairn:RidgeSchist;
  const float size=(type==RidgePine?.95f:type==RidgeJuniper?.78f:type==RidgeMeridian?.72f:.54f)+float((seed>>19)%39)*.014f;
  if(std::any_of(props.begin(),props.end(),[&](const Prop& p){return distance(at,p.pos)<(type==p.type?3.5f:2.f)+propRadius(p.type);})||
     std::any_of(enemies.begin(),enemies.end(),[&](const Enemy& e){return distance(at,e.home)<2.f;}))continue;
  props.push_back({at,type,size});
 }
 clearRidgeCrossings(props,enemies);
 ridgeCreated=true;
}
bool canTravelRidge()const{return mageReachable()&&recoveredDawnFragments()>=4&&recoveredDawnPart(3);}
bool travelToRidge(){
 if(!canTravelRidge()||!activateField(WorldLocation::Ridge))return false;
 resetFieldArrival(ridge::Arrival);sound(Cue::TeleportArrival,player);
 say("Grań Zaćmienia. Za schroniskiem prowadzą w górę ślady dawnych astronomów.");return true;
}
bool useRidgePortal(){
 if(!inRidge()||distance(player,ridge::Portal)>2.8f||dead()||storyBlocked()||allocationRequired||rolling()||heroImmobilized())return false;
 enterMageTower();dawnQuest=DawnQuest::AtTower;sound(Cue::TeleportArrival,player);return true;
}
int ridgeMirrorAt(V p,float range)const{
 if(inRidge())for(int i=0;i<3;i++)if(distance(p,ridge::Mirrors[i])<=range)return i;
 return -1;
}
float ridgeMirrorAngle(int index)const{
 const float target=index==0?(ridgeLight.steps?.34f:1.04f):
                    index==1?(ridgeLight.fork==1?.24f:ridgeLight.fork==2?1.18f:.79f):
                    ridgeLight.arena*1.57079633f+.23f;
 const float f=std::clamp((time-ridgeMirrorTurnAt[index])/.5f,0.f,1.f);
 if(f>=1)return target;
 return ridgeMirrorFrom[index]+std::remainder(target-ridgeMirrorFrom[index],6.28318531f)*f*f*(3-2*f);
}
bool pickRidgeShard(){
 if(!inRidge()||!owlFreed||dawnFragments()>=5)return false;
 for(const auto& e:enemies)if(e.type==CopperOwl&&!testSummon(e.id)&&!e.alive&&!e.dying()&&
   distance(player,e.pos)<=2.5f&&e.loot[QuestLootSlot].kind==Kind::DawnShard)
  return openCorpse(e.id)&&quickTransfer({Place::Corpse,QuestLootSlot,e.id});
 return false;
}
bool useRidgeMirror(int index,bool alternate=false){
 if(index<0||index>=3||ridgeMirrorAt(player,2.9f)!=index||dead()||rolling()||heroImmobilized()||allocationRequired||storyBlocked())return false;
 ridgeMirrorFrom[index]=ridgeMirrorAngle(index);ridgeMirrorTurnAt[index]=time;
 if(index==0){
  ridgeLight.steps=true;say("Promień roztopił lód. Kamienne schody prowadzą na przełęcz.");
 }else if(index==1){
  ridgeLight.fork=alternate?2:1;
  if(alternate){ridgeLight.vault=true;say("Lód puścił. Boczne przejście do Skarbca Kartografów jest otwarte.");}
  else{ridgeLight.gate=true;say("Słoneczny rygiel ustąpił. Brama obserwatorium jest otwarta.");}
 }else{
  ridgeLight.arena=(ridgeLight.arena+(alternate?3:1))%4;
  say("Smuga światła przesunęła się po śniegu. Zwab w nią Sowę podczas nalotu.");
 }
 sound(Cue::Ui,ridge::Mirrors[index]);return true;
}
// The guardian flies above scenery. A closed quest seal still separates the two sides.
bool owlFlightLane(V from,V to)const{
 if(!inRidge())return true;
 const bool open[]={ridgeLight.steps,ridgeLight.gate,ridgeLight.vault};
 for(int i=0;i<3;i++)if(!open[i]){
  const auto& b=ridge::Barriers[i];const float a=ridge::dot(from-b.center,b.forward),z=ridge::dot(to-b.center,b.forward);
  if(std::min(a,z)>.85f||std::max(a,z)<-.85f)continue;
  const float t=std::abs(a-z)>.0001f?std::clamp(a/(a-z),0.f,1.f):.5f;
  if(ridge::across(from+(to-from)*t,i,.06f))return false;
 }
 return true;
}
// The funnel follows with inertia. Fast sidesteps can dodge it, and it
// brakes as it reaches a stationary target instead of orbiting that target.
void steerOwlStorm(Enemy& owl,float dt,float protectedFor){
 const V from=owl.owlTarget,toHero=player-from;
 const bool clear=owlFlightLane(from,player);
 const V desired=clear?normalized(toHero)*std::min(ridge::StormSpeed,length(toHero)*5.f):V{};
 owl.owlStormVelocity=owl.owlStormVelocity+(desired-owl.owlStormVelocity)*(1-std::exp(-8.f*dt));
 const V next=from+owl.owlStormVelocity*dt;
 if(owlFlightLane(from,next))owl.owlTarget=next;
 else owl.owlStormVelocity={};
 const float readyIn=std::max(owl.owlStormHit,protectedFor);
 owl.owlStormHit=std::max(0.f,owl.owlStormHit-dt);
 if(clear&&readyIn<=dt+.000001f&&distance(owl.owlTarget,player)<=ridge::StormRadius){
  const V away=distance(owl.owlTarget,player)>.02f?player-owl.owlTarget:player-owl.pos;
  takeMonsterDamage(incomingDamage(ridge::StormDamage,DamageType::Magic),player,.2f,away,DamageType::Magic,DamageSource::Boss);
  // Carry the fraction after a due hit. Entering a ready funnel starts a
  // fresh interval, so missed contacts never accumulate as extra hits.
  const float elapsed=readyIn>0?std::max(0.f,dt-readyIn):0.f;
  owl.owlStormHit=std::max(0.f,ridge::StormHitInterval-elapsed);
 }
}
bool updateRidgeOwl(Enemy& owl,float dt,bool wasRolling,float rollAge=0,V motion={},bool wasKnockedBack=false){
 using ridge::Flight;
 if(dead()||!owl.alive)return false;
 const float protectedFor=wasRolling?std::max(0.f,RollProtection-rollAge):0.f;
 auto phase=[&](Flight next){owl.owlFlight=next;owl.owlClock=owl.owlClockCarry=0;};
 auto advanceClock=[&](){
  const double next=double(owl.owlClock)+owl.owlClockCarry+dt;
  owl.owlClock=float(next);
  owl.owlClockCarry=float(next-owl.owlClock);
 };
 const V toward=player-owl.pos;const float range=length(toward);
 auto follow=[&](float speed,float standoff){
  if(range>standoff)owl.pos=owl.pos+normalized(toward)*std::min(speed*dt,range-standoff);
 };
 if(ridge::stormPhase(owl.owlFlight)){
  const float frameTime=dt;
  // Carry fractional frames across both boundaries of the damaging interval.
  if(owl.owlFlight==Flight::StormRise){
   advanceClock();
   if(owl.owlClock+.000001f<ridge::Lift)return true;
   dt=std::max(0.f,owl.owlClock-ridge::Lift);
   phase(Flight::Storm);
   sound(Cue::OwlStorm,owl.pos);
  }
  if(owl.owlFlight==Flight::Storm){
   const float active=std::clamp(ridge::StormDuration-owl.owlClock,0.f,dt);
   if(active>0)steerOwlStorm(owl,active,protectedFor-(frameTime-dt));
   // One overlapping gust per second. Use the existing clock so a save or a
   // change in frame rate cannot replay the initial cry or duplicate gusts.
   const int gust=int(owl.owlClock+.000001f)+1;
   advanceClock();
   if(gust<ridge::StormDuration&&owl.owlClock+.000001f>=gust)sound(Cue::OwlVortex,owl.owlTarget);
   if(owl.owlClock+.000001f<ridge::StormDuration)return true;
   dt=std::max(0.f,owl.owlClock-ridge::StormDuration);
   phase(Flight::Settle);
   owl.owlStormCd=ridge::StormCooldown;
   owl.owlStormHit=0;
  }
  advanceClock();
  if(owl.owlClock+.000001f>=ridge::duration(Flight::Settle)){
   phase(Flight::Watch);owl.owlCooldown=ridge::OwlCooldown;owl.owlStormVelocity={};
  }
  return true;
 }
 const bool engaged=range<=(owl.behavior==EnemyBehavior::Chase?ridge::OwlLeash:ridge::OwlSight)&&owlFlightLane(owl.pos,player);
 if(engaged)owl.owlStormCd=std::max(0.f,owl.owlStormCd-dt);
 if(owl.owlFlight==Flight::Watch){
  owl.owlCooldown=std::max(0.f,owl.owlCooldown-dt);
  if(owl.flash>0)return true;
  if(owl.owlWhistled&&owl.owlCooldown>ridge::OwlCooldown-ridge::OwlRecovery)return true;
  if(!engaged)return false;
  owl.behavior=EnemyBehavior::Chase;owl.patrolGoalActive=false;faceEnemyTowards(owl,toward);
  if(owl.owlStormCd<=0&&range<=ridge::OwlSight){
   owl.owlFrom=owl.owlTarget=owl.pos;owl.owlWhistled=false;
   phase(Flight::StormRise);return true;
  }
  if(owl.owlCooldown>0||range>ridge::OwlStrikeRange){follow(ridge::OwlCruiseSpeed,1.65f);return true;}
  owl.owlFrom=owl.pos;owl.owlTarget=player;owl.owlWhistled=false;phase(Flight::Rise);return true;
 }
 const auto current=owl.owlFlight;
 const float remaining=ridge::duration(current)-owl.owlClock;
 advanceClock();
 const float t=remaining<=dt+.000001f?1.f:owl.owlClock/ridge::duration(current);
 if(current==Flight::Rise||current==Flight::Above){
  if(range>ridge::OwlLeash||!owlFlightLane(owl.pos,player)){phase(Flight::Watch);owl.owlWhistled=false;return false;}
  // Follow an arc around the live target, preserving the launch side across saves.
  const float side=(owl.id&1)?1.f:-1.f;
  const V radial=range>.03f?toward*(-1.f/range):V{.707107f,.707107f*side};
  const V tangent={-radial.y*side,radial.x*side};
  const float bank=current==Flight::Rise?.48f+.70f*ridge::stairBlend(0,.65f,t):
                   1.18f-.96f*ridge::stairBlend(.32f,1.f,t);
  // First swing out on the climbing wingbeat, then turn in and tuck for the strike.
  const float radius=current==Flight::Rise?4.7f:4.7f-1.6f*ridge::stairBlend(.08f,.96f,t);
  const float radialSpeed=std::clamp((radius-range)*2.8f,-5.65f,4.5f);
  const V next=owl.pos+(radial*radialSpeed+tangent*(3.7f*bank))*dt;
  if(owlFlightLane(owl.pos,next))owl.pos=next;
  else follow(3.5f,2.65f);
  // Lead a steady walk or run; the target stays fixed after the dive begins.
  const V velocity=dt>0&&!wasRolling&&!wasKnockedBack?motion*(1.f/dt):V{};
  V lead=velocity*(ridge::Dive*(current==Flight::Rise?0.f:ridge::stairBlend(0,.70f,t)));
  if(length(lead)>3.15f)lead=normalized(lead)*3.15f;
  owl.owlTarget=player;
  if(length(lead)>.02f){
   for(int k=1;k<=4;k++){
    const V at=player+lead*(k*.25f);if(!walkable(at))break;owl.owlTarget=at;
   }
  }
 }
 if(current==Flight::Above&&t>=.70f&&!owl.owlWhistled){
  sound(enemyAttackCue(owl.type),owl.owlTarget);owl.owlWhistled=true;
 }
 if(current==Flight::Dive){
  const V previous=owl.pos;
  // Use the actual position for the remaining approach. This also resumes an
  // older save made on a linear dive without snapping to a different position.
  const float prior=ridge::diveRemaining((owl.owlClock-dt)/ridge::Dive);
  const float ratio=prior>0?ridge::diveRemaining(t)/prior:0;
  owl.pos=owl.owlTarget+(previous-owl.owlTarget)*ratio;
  if(inRidge()&&!testSummon(owl.id)){
   const V lamp=ridge::Mirrors[2],end=ridgeLight.beamEnd();
   // Sample the travelled segment as well as its endpoints on a slow frame.
   for(int k=0;k<=4;k++)if(ridge::segment(previous+(owl.pos-previous)*(k*.25f),lamp,end)<.85f){
    if(distance(owl.pos,lamp)<1.9f)owl.pos=lamp+normalized(end-lamp)*2.f;
    sound(Cue::OwlStagger,owl.pos);phase(Flight::Exposed);return true;
   }
  }
 }
 if(t<1)return true;
 if(current==Flight::Rise){phase(Flight::Above);return true;}
 if(current==Flight::Above){owl.owlFrom=owl.pos;phase(Flight::Dive);return true;}
 if(current==Flight::Dive){
  const V approach=owl.owlTarget-owl.owlFrom;
  // Resolve the roll and talon contact at the same instant, even if the hero
  // crosses the edge of the strike during the rest of the frame.
  const float impact=std::clamp(remaining,0.f,dt);
  const V at=dt>0?player-motion*(1-impact/dt):player;
  if(protectedFor<=impact+.000001f&&ridge::withinTalons(at,owl.owlTarget,approach))
   takeMonsterDamage(incomingDamage(float(owl.damage()),DamageType::Physical),at,.25f,normalized(approach),DamageType::Physical,DamageSource::Boss);
  owl.owlCooldown=ridge::OwlCooldown;
 }else{owl.owlCooldown=.85f;owl.owlWhistled=false;}
 phase(Flight::Watch);return true;
}
