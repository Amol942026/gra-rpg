#pragma once
// Included inside Game. Each lock, light setting and inhabitant survives a return to the tower.
void addHighlandBeasts(std::vector<Enemy>& residents,const std::vector<Prop>& scenery){
 struct Habitat { int type; V home; };
 static constexpr Habitat habitats[]={
  {FrostLynx,{31,103}},{ShardHedgehog,{39,100}},{FrostLynx,{49,85}},{ShardHedgehog,{56,78}},
  {FrostLynx,{78,62}},{ShardHedgehog,{83,54}},{ShardHedgehog,{100,79}},{FrostLynx,{98,38}}
 };
 for(int i=0;i<int(std::size(habitats));++i){
  const int id=5100+i;
  if(std::any_of(residents.begin(),residents.end(),[&](const Enemy& e){return e.id==id;}))continue;
  const auto [type,home]=habitats[i];
  const auto& info=enemyInfo(type);
  const auto fits=[&](V at){
   // A first visit should put the traveler outside every patrol's sight.
   // Keep the entire patrol clear even when old scenery shifts the home.
   if(distance(at,ridge::Arrival)<=EnemySightRange+PatrolRadius)return false;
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
 if(!inRidge()||!portalReachable(ridge::Portal))return false;
 enterMageTower();dawnQuest=DawnQuest::AtTower;sound(Cue::TeleportArrival,player);return true;
}
int ridgeMirrorAt(V p,float range)const{
 if(inRidge())for(int i=0;i<3;i++)if(distance(p,ridge::Mirrors[i])<=range)return i;
 return -1;
}
float ridgeMirrorAngle(int index)const{
 const float target=index==0?((ridgeLight.steps||ridgeMelt[0]>0)?.34f:1.04f):
                    index==1?(ridgeLight.fork==1?.24f:ridgeLight.fork==2?1.18f:.79f):
                    ridgeLight.arena*1.57079633f+.23f;
 const float f=std::clamp((time-ridgeMirrorTurnAt[index])/.5f,0.f,1.f);
 if(f>=1)return target;
 return ridgeMirrorFrom[index]+std::remainder(target-ridgeMirrorFrom[index],6.28318531f)*f*f*(3-2*f);
}
const Enemy* ridgeShardSource()const{
 if(!inRidge()||!owlFreed||dawnFragments()>=5||!canUseFieldObject())return nullptr;
 for(const auto& e:enemies)if(e.type==CopperOwl&&!testSummon(e.id)&&
   e.loot[QuestLootSlot].kind==Kind::DawnShard&&corpseReachable(e))return &e;
 return nullptr;
}
bool pickRidgeShard(){
 const auto* body=ridgeShardSource();
 return body&&openCorpse(body->id)&&quickTransfer({Place::Corpse,QuestLootSlot,body->id});
}
int reachableRidgeMirror()const{return canUseFieldObject()?ridgeMirrorAt(player,2.9f):-1;}
void advanceSolarIce(float dt){
 bool* released[]={&ridgeLight.steps,&ridgeLight.gate,&ridgeLight.vault};
 for(int i=0;i<3;i++)if(ridgeMelt[i]>0){
  ridgeMelt[i]=std::max(0.f,ridgeMelt[i]-dt);
  if(ridgeMelt[i]>.00001f)continue;
  ridgeMelt[i]=0;*released[i]=true;
  say(i==0?"Kamienne schody na przełęcz są już wolne.":i==1?
       "Lód ustąpił. Brama obserwatorium jest otwarta.":"Przejście do Skarbca Kartografów jest otwarte.");
 }
}
// Both targets on the terrace share one beam. Until its current ice
// has melted neither direction can start another operation.
int thawingBarrier(int mirror)const{
 if(mirror==0&&ridgeMelt[0]>0)return 0;
 if(mirror==1){
  if(ridgeMelt[1]>0)return 1;
  if(ridgeMelt[2]>0)return 2;
 }
 return -1;
}
bool useRidgeMirror(int index,bool alternate=false){
 if(index<0||index>=3||reachableRidgeMirror()!=index)return false;
 if(thawingBarrier(index)>=0){
  say("Poczekaj, aż promień roztopi lód.");return true;
 }
 ridgeMirrorFrom[index]=ridgeMirrorAngle(index);ridgeMirrorTurnAt[index]=time;
 if(index<2){
  const int barrier=index==1&&alternate?2:index;
  const bool open[]={ridgeLight.steps,ridgeLight.gate,ridgeLight.vault};
  if(index==1)ridgeLight.fork=barrier;
  if(!open[barrier]){
   ridgeMelt[barrier]=ridge::MeltDuration;
   say("Lód topnieje w świetle zwierciadła.");
  }else say("To przejście jest już otwarte.");
 }else{
  ridgeLight.arena=(ridgeLight.arena+(alternate?3:1))%4;
  say("Smuga światła przesunęła się po śniegu. Zwab w nią Sowę podczas nalotu.");
 }
 sound(Cue::Ui,ridge::Mirrors[index]);return true;
}
// The guardian flies above scenery. A closed quest seal still separates the two sides.
static constexpr float OwlSealMargin=.06f;
bool owlFlightLane(V from,V to)const{
 return !inRidge()||ridgeLight.sealContact(from,to-from,OwlSealMargin)>1;
}
// A summoned owl has no roost. Pick the landing once, while the fall can
// still carry it to dry land. A closed seal must not take the loot away.
V summonedOwlLanding(V at,V anchor)const{
 if(walkable(at))return at;
 auto dry=[&](V p){return walkable(p)&&owlFlightLane(p,anchor);};
 if(repairFooting(at,dry))return at;
 // A flight over a wide gap can be farther from land than the local search.
 const V toward=anchor-at;
 const int steps=int(std::ceil(length(toward)*8.f));
 for(int i=1;i<steps;i++){
  const V p=at+toward*(float(i)/steps);
  if(dry(p))return p;
 }
 repairFooting(anchor,[&](V p){return walkable(p);});
 return anchor;
}
// Predict the same lateral step for the flight and projectile passes.
// The launch side is deterministic across saves.
struct BankStep {V travel{};bool engaged=false;};
BankStep owlBankStep(const Enemy& owl,V hero,float dt,V motion={})const{
 const V toward=hero-owl.pos;
 const float range=length(toward);
 if(range>ridge::OwlLeash||!owlFlightLane(owl.pos,hero))return {};
 const float duration=ridge::duration(owl.owlFlight);
 const bool rising=owl.owlFlight==ridge::Flight::Rise;
 const float side=(owl.id&1)?1.f:-1.f;
 // Integrate in the hero's frame. A tangent evaluated only at the end of
 // a long frame used to push the orbit outwards, changing the dive line.
 auto velocity=[&](V offset,float elapsed){
  const float t=(owl.owlClock+owl.owlClockCarry+elapsed)/duration;
  const float r=length(offset);
  const V launch{.707107f,.707107f*side};
  const V radial=r>ImpactEdge?offset*(1.f/r):launch;
  const V tangent={-radial.y*side,radial.x*side};
  const float bank=rising?.48f+.70f*ridge::stairBlend(0,.65f,t):
                          1.18f-.96f*ridge::stairBlend(.32f,1.f,t);
  const float radius=rising?4.7f:4.7f-1.6f*ridge::stairBlend(.08f,.96f,t);
  // When the runner passes directly under the owl, a tiny change of
  // position can reverse the radial direction. Leave on the launch
  // side first and steer into the orbit once there is room to bank.
  const float bend=ridge::stairBlend(.04f,.6f,r);
  const V outward=radial*bend+launch*(1-bend);
  return outward*std::clamp((radius-r)*2.8f,-5.65f,4.5f)+tangent*(3.7f*bank*bend);
 };
 const int steps=std::max(1,int(std::ceil(dt*120)));
 const float h=dt/steps;
 // hero is the end of the stride. Bank around the hero's actual
 // moving position rather than orbiting that endpoint for the full tick.
 const V stride=motion*(1.f/steps);
 V offset=owl.pos-hero+motion;
 for(int i=0;i<steps;++i){
  const float middle=(i+.5f)*h;
  const V a=velocity(offset,i*h)*h-stride;
  const V b=velocity(offset+a*.5f,middle)*h-stride;
  const V c=velocity(offset+b*.5f,middle)*h-stride;
  const V d=velocity(offset+c,(i+1)*h)*h-stride;
  offset=offset+(a+(b+c)*2.f+d)*(1.f/6);
 }
 const V travel=offset+toward;
 // The last banking step can round a corner after the sight test.
 // Only commit to a dive from a position with a clear line to the hero.
 const bool committing=!rising&&owl.owlClock+owl.owlClockCarry+dt+ContactEpsilon>=duration;
 if(owlFlightLane(owl.pos,owl.pos+travel)&&(!committing||owlFlightLane(owl.pos+travel,hero)))return {travel,true};
 return {normalized(toward)*std::min(3.5f*dt,std::max(0.f,range-2.65f)),true};
}
// The light is a strip with round ends. Test the whole dive segment so
// even a grazing pass between two samples interrupts the attack.
float owlBeamContact(const Enemy& owl,V travel)const{
 if(!inRidge()||testSummon(owl.id))return 2;
 constexpr float radius=.85f;
 const V start=owl.pos,lamp=ridge::Mirrors[2],end=ridgeLight.beamEnd();
 const V axis=normalized(end-lamp),normal{-axis.y,axis.x};
 const float side=ridge::dot(start-lamp,normal),across=ridge::dot(travel,normal);
 float first=std::min(segmentCircle(start,travel,lamp,radius),segmentCircle(start,travel,end,radius));
 if(std::abs(side)<=radius||side*across<0){
  const float entry=std::abs(side)<=radius?0.f:(std::copysign(radius,side)-side)/across;
  if(entry<first&&entry<=1){
   const float along=ridge::dot(start-lamp+travel*entry,axis);
   if(along>=0&&along<=length(end-lamp))first=entry;
  }
 }
 return first;
}
// The funnel follows with inertia. Fast sidesteps can dodge it, and it
// brakes as it reaches a stationary target instead of orbiting that target.
struct StormStep {V target,velocity;float contact=-1;V center{};};
StormStep stormStep(const Enemy& owl,V hero,V travel,float dt,float protectedFor)const{
 const V origin=owl.owlTarget;
 StormStep step{origin,owl.owlStormVelocity};
 if(dt<=0)return step;
 const float readyIn=std::max(owl.owlStormHit,protectedFor);
 const int count=std::max(1,int(std::ceil(dt*120)));
 const float h=dt/count,blend=-std::expm1(-8.f*h);
 const V stride=travel*(1.f/count);
 // Lead a steady walk, without projecting the full velocity of a short roll.
 const float speed=length(travel)/dt;
 const V lead=travel*((ridge::StormLead/dt)*(speed>BootsSpeed?BootsSpeed/speed:1.f));
 V offset{};
 for(int i=0;i<count;++i){
  const V from=origin+offset,at=hero+stride*i;
  const bool clear=owlFlightLane(from,at+stride);
  const V aim=at-from+(stride-step.velocity*h)*.5f+lead;
  const float pace=ridge::stormPace(float(owl.owlClock+owl.owlClockCarry+(i+.5f)*h));
  const V desired=clear?normalized(aim)*std::min(pace,length(aim)*5.f):V{};
  // Integrate the same exponential acceleration used for steering. Applying
  // the final speed to the whole frame could grant an extra tick of damage.
  const V change=desired-step.velocity;
  V delta=step.velocity*h+change*(h-blend*.125f);
  step.velocity=step.velocity+change*blend;
  if(!owlFlightLane(from,from+delta)){delta={};step.velocity={};}
  offset=offset+delta;
  // Start the relative sweep when the pulse and the roll both allow damage.
  if(!clear||step.contact>=0||readyIn>(i+1)*h+.000001f)continue;
  const float start=std::clamp((readyIn-i*h)/h,0.f,1.f);
  const V relative=stride-delta;
  const float t=segmentCircle(at-from+relative*start,relative*(1-start),{},ridge::StormRadius);
  if(t<=1){
   const float local=start+t*(1-start);
   step.contact=std::min(dt,h*(i+local));step.center=from+delta*local;
  }
 }
 step.target=origin+offset;
 return step;
}
void steerOwlStorm(Enemy& owl,float dt,float protectedFor,CombatStep* combat=nullptr,float offset=0,
                   V motion={},float frameTime=0){
 // Only the active part of the frame counts on take-off and landing.
 const V hero=frameTime>0?player-motion*((frameTime-offset)/frameTime):player;
 const V travel=frameTime>0?motion*(dt/frameTime):V{};
 const auto step=stormStep(owl,hero,travel,dt,protectedFor);
 owl.owlTarget=step.target;owl.owlStormVelocity=step.velocity;
 owl.owlStormHit=std::max(0.f,owl.owlStormHit-dt);
 if(step.contact>=0){
  const float t=step.contact/dt;
  const V at=hero+travel*t,center=step.center;
  const V away=distance(center,at)>.02f?at-center:at-owl.pos;
  enemyContact(combat,{offset+step.contact,ridge::StormDamage,at,.2f,away,DamageType::Magic,DamageSource::Boss});
  // Count from contact, including a ready hit at the start of the step.
  // Unrelated projectiles can split this frame without changing the cadence.
  owl.owlStormHit=std::max(0.f,ridge::StormHitInterval-(dt-step.contact));
 }
}
// Fly around the ends of closed seals. The open air is continuous except
// for up to three rectangles. Work back from the landing site using just
// their slightly offset corners, so a loaded return needs no cached path.
V owlReturnLeg(V from,V goal)const{
 if(owlFlightLane(from,goal))return goal;
 constexpr int capacity=2+4*int(std::size(ridge::Barriers));
 std::array<V,capacity> points={from,goal};
 const bool open[]={ridgeLight.steps,ridgeLight.gate,ridgeLight.vault};
 int count=2;
 for(int i=0;i<int(std::size(open));++i)if(!open[i]){
  const auto& b=ridge::Barriers[i];const auto& span=ridge::iceSpan(i);
  const V side{-b.forward.y,b.forward.x};
  constexpr float pad=OwlSealMargin+.02f;
  for(float t:{span.lo-.25f-pad,span.hi+.25f+pad})
   for(float sign:{-1.f,1.f})points[count++]=b.center+side*t+b.forward*(sign*(.85f+pad));
 }
 std::array<float,capacity> cost;cost.fill(1e9f);cost[1]=0;
 std::array<bool,capacity> done{};
 V waypoint=from;
 for(;;){
  int current=0;
  for(int j=1;j<count;j++)if(!done[j]&&cost[j]<cost[current])current=j;
  if(current==0)return waypoint;
  done[current]=true;
  for(int j=0;j<count;j++)if(!done[j]){
   const float d=cost[current]+distance(points[current],points[j]);
   if(d<cost[j]&&owlFlightLane(points[j],points[current])){
    cost[j]=d;
    if(j==0)waypoint=points[current];
   }
  }
 }
}
// Breaking off an attack above a chasm must not snap the owl onto the
// nearest ledge. Keep the return airborne until it can resume its patrol.
bool returnOwl(Enemy& owl,float dt){
 auto canLand=[&](V at){
  for(const auto& other:enemies)
   if(other.id!=owl.id&&other.alive&&!other.owlOverhead()&&distance(other.pos,at)<owl.radius()+other.radius()+.003f)return false;
  return enemyPositionClear(at,owl.radius(),0);
 };
 if(!owl.owlReturning()&&(owl.behavior!=EnemyBehavior::Chase||canLand(owl.pos)))return false;
 owl.behavior=EnemyBehavior::Return;
 owl.patrolGoalActive=false;owl.patrolWait=owl.patrolBlocked=0;
 V landing=owl.home;
 // A patroller may have walked under the bird. Approach a free spot
 // instead of landing on that body and letting separation fling both away.
 if(distance(owl.pos,landing)<=PatrolRadius&&!canLand(landing)){
  if(canLand(owl.pos)&&owlFlightLane(owl.pos,landing))landing=owl.pos;
  else repairFooting(landing,[&](V p){return owlFlightLane(p,owl.home)&&canLand(p);});
 }
 const V waypoint=owlReturnLeg(owl.pos,landing);
 const V toward=waypoint-owl.pos;
 const float step=ridge::OwlCruiseSpeed*dt;
 if(length(toward)>step)owl.pos=owl.pos+normalized(toward)*step;
 else{
  owl.pos=waypoint;
  if(distance(waypoint,landing)<.0001f&&canLand(waypoint)){
   owl.behavior=EnemyBehavior::Idle;owl.patrolWait=patrolPause(owl);
  }
 }
 return true;
}
static constexpr float OwlCruiseGap=1.65f;
bool owlEngaged(const Enemy& owl,V hero)const{
 const float limit=owl.behavior==EnemyBehavior::Chase?ridge::OwlLeash:ridge::OwlSight;
 return distance(owl.pos,hero)<=limit&&owlFlightLane(owl.pos,hero);
}
// An owl ready at the start of this interval spends the interval climbing.
// Waiting for its end would shift the whistle and the talon strike by a frame.
// Turn into the committed line of flight before the plunge. The rig reads
// a ground-plane yaw through actorFacing, including its projection squash.
static void aimOwlTalons(Enemy& owl,V travel,float remaining=0,float dt=0){
 if(length(travel)<.0001f)return;
 auto& pose=owl.animation;
 const float yaw=std::atan2(travel.x+travel.y,travel.x-travel.y);
 const auto f=actorFacing(pose.facingAngle);
 const float old=std::atan2(f.y,f.x);
 // Ease out with the time left in the overhead arc. The last part tracks
 // the committed point exactly, even if the hero has rolled behind her.
 const float keep=remaining>0&&pose.facingInitialized?remaining/(remaining+dt):0.f;
 const float now=yaw+std::remainder(old-yaw,2*AnimationPi)*keep*keep;
 pose.targetAngle=pose.facingAngle=std::atan2(std::sin(now)*ActorGroundSquash,std::cos(now));
 pose.facingInitialized=true;
 pose.direction=directionAtScreenAngle(pose.facingAngle);
 pose.turnLean=0;
}
static bool owlStriking(const Enemy& owl){
 return owl.owlFlight==ridge::Flight::Dive||
  (owl.owlFlight==ridge::Flight::Watch&&owl.owlWhistled&&owl.owlCooldown>ridge::OwlCooldown-ridge::OwlRecovery);
}
// Combine the stream with a body's own motion before terrain and crowd sweeps.
// The wind cancels motion into the fan, but lets the target escape sideways.
static V owlWindStep(V stride,V away,float d,float seconds){
 const float remaining=std::max(0.f,ridge::GustReach-d);
 const float push=std::min(remaining,seconds*(3.25f+4.4f*std::max(0.f,1-d/5)));
 const float resisted=std::max(0.f,-ridge::dot(stride,away))*std::min(1.f,remaining*.5f);
 return stride+away*(push+resisted);
}
void blowEnemies(const Enemy& owl,float dt,std::vector<V>& desired,StrideStart* starts){
 const V axis=normalized(player-owl.pos);
 if(dt<=0||length(axis)<.5f)return;
 for(size_t i=0;i<enemies.size();++i){
  auto& e=enemies[i];
  if(!e.alive||e.owlOverhead()||&e==&owl)continue;
  const V offset=e.pos-owl.pos;
  const float d=ridge::dot(axis,offset);
  if(d<=0||d>=ridge::GustReach)continue;
  const float side=std::abs(axis.x*offset.y-axis.y*offset.x);
  const float width=1.05f+.3f*d/ridge::GustReach;
  if(side>=width+e.radius()||!owlFlightLane(owl.pos,e.pos))continue;
  if(e.boarRush>0||e.boarWindup>0)finishCharge(e);
  starts[i].windDriven=true;
  const V velocity=desired[i]+e.recoil;
  desired[i]=owlWindStep(velocity*dt,axis,d,dt)*(1/dt)-e.recoil;
 }
}
// A dash along a bank can slide. Sweep the actual travelled segment against
// stationary bodies before they take their turn, including during a roll.
void stopAtWindContact(V from){
 const V delta=player-from;
 const float span=length(delta);
 if(span<=0)return;
 float first=2;
 for(const auto& e:enemies)if(e.alive&&!e.owlOverhead()){
  const V toward=e.pos-from;
  const float gap=HeroBodyRadius+e.radius();
  if(outsideCircleBounds(toward,span+gap)||ridge::dot(toward,delta)<=0)continue;
  // segmentCircle ignores very short steps. Even that last fraction can
  // invalidate the safe starting pose of a creature pinned at a cliff.
  const float hit=segmentCircle(from,delta,e.pos,gap);
  if(hit>1&&distance(player,e.pos)<gap){first=0;break;}
  first=std::min(first,hit);
 }
 if(first>1)return;
 const V part=delta*std::max(0.f,first-.00004f/span);
 player=walkable(from+part)&&heroGroundContact(from,part,true)>1&&
        footprintContact(from,part,HeroBodyRadius,true).fraction>1?from+part:from;
 travelRemainder={};
}
bool canFanWings(const Enemy& owl,V hero)const{
 if(distance(owl.pos,hero)<HeroBodyRadius+owl.radius())return false;
 for(const auto& e:enemies)if(&e!=&owl&&e.alive&&!e.owlOverhead()&&
     distance(owl.pos,e.pos)<owl.radius()+e.radius())return false;
 return distance(owl.pos,hero)<ridge::GustReach-1&&owlFlightLane(owl.pos,hero)&&
        enemyPositionClear(owl.pos,owl.radius(),0);
}
bool beginOwlFlight(Enemy& owl,V hero)const{
 using ridge::Flight;
 if(owl.owlFlight!=Flight::Watch||owl.flash>0||
    (owl.owlWhistled&&owl.owlCooldown>ridge::OwlCooldown-ridge::OwlRecovery+.00001f))return false;
 const float d=distance(owl.pos,hero);
 const bool storm=owl.owlStormCd<=ContactEpsilon&&d<=ridge::OwlSight;
 const bool gust=!storm&&owl.owlGustCd<=ContactEpsilon&&canFanWings(owl,hero);
 if(!storm&&!gust&&(owl.owlCooldown>0||d>ridge::OwlStrikeRange+.00001f))return false;
 if(!owlFlightLane(owl.pos,hero))return false;
 owl.behavior=EnemyBehavior::Chase;owl.patrolGoalActive=false;
 faceEnemyTowards(owl,hero-owl.pos);
 owl.owlFrom=owl.pos;owl.owlTarget=storm?owl.pos:hero;owl.owlWhistled=false;
 owl.owlFlight=storm?Flight::StormRise:gust?Flight::Gust:Flight::Rise;
 if(gust)aimOwlTalons(owl,hero-owl.pos);
 owl.owlClock=owl.owlClockCarry=0;
 return true;
}
bool updateRidgeOwl(Enemy& owl,float dt,bool wasRolling,float rollAge=0,V motion={},bool wasKnockedBack=false,CombatStep* combat=nullptr,V walkVelocity={},StrideStart* swept=nullptr){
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
 if(owl.owlFlight==Flight::Gust){
  aimOwlTalons(owl,toward);
  owl.owlTarget=player;
  const int pulse=int(owl.owlClock+.000001f);
  if(owl.owlClock==0||(int(owl.owlClock+dt+.000001f)>pulse&&pulse<4))sound(Cue::OwlVortex,owl.pos);
  advanceClock();
  if(owl.owlClock+.000001f>=ridge::GustDuration){
   phase(Flight::Watch);owl.owlGustCd=ridge::GustCooldown;owl.owlCooldown=.6;
  }
  return true;
 }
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
   if(active>0){
    const float offset=frameTime-dt;
    steerOwlStorm(owl,active,protectedFor-offset,combat,offset,motion,frameTime);
   }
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
 const bool engaged=owlEngaged(owl,player);
 const bool tracking=owl.owlFlight==Flight::Watch?owlEngaged(owl,player-motion):engaged;
 if(tracking){tickActionTimer(owl.owlStormCd,dt);tickActionTimer(owl.owlGustCd,dt);}
 if(owl.owlFlight==Flight::Watch){
  const double cooling=owl.owlCooldown;
  tickActionTimer(owl.owlCooldown,dt);
  // A hit holds the owl for the entire last interval of its recoil.
  // Expiring the timer before this check would give it a free stride.
  if(owl.flash>0){tickActionTimer(owl.flash,dt);return true;}
  if(owl.owlWhistled&&cooling>ridge::OwlCooldown-ridge::OwlRecovery+.00001f)return true;
  if(!tracking||!engaged)return returnOwl(owl,dt);
  owl.behavior=EnemyBehavior::Chase;owl.patrolGoalActive=false;faceEnemyTowards(owl,toward);
  // Finish the pursuit that consumed the last of the cooldown. A hero
  // first seen at this boundary cannot attract movement retroactively.
  const float standoff=cooling>0?OwlCruiseGap:ridge::OwlStrikeRange;
  if(dt>0&&range>standoff){
   V step=closingStride(toward,motion,dt,dt,ridge::OwlCruiseSpeed,standoff,owl.strideRemainder);
   if(!owlFlightLane(owl.pos,owl.pos+step))step=normalized(toward)*std::min(ridge::OwlCruiseSpeed*dt,range-standoff);
   const V next=owl.pos+step;
   owl.strideRemainder=step-(next-owl.pos);
   owl.pos=next;
  }
  // A low pass can be interrupted by a shot before the takeoff at its end.
  if(swept)swept->takeoffPending=true;
  else beginOwlFlight(owl,player);
  return true;
 }
 const auto current=owl.owlFlight;
 const float remaining=ridge::duration(current)-owl.owlClock;
 const bool touchingDown=current==Flight::Exposed&&owl.owlClock<ridge::StaggerLanding;
 const V diveEnd=current==Flight::Dive?owl.diveAt(dt):owl.pos;
 const bool banking=current==Flight::Rise||current==Flight::Above;
 const BankStep bank=banking?owlBankStep(owl,player,dt,motion):BankStep{};
 advanceClock();
 // combatWindow does not split off the last ContactEpsilon of a phase.
 // Close it here as well, or a few microseconds can cost a whole frame.
 const float t=remaining<=dt+ContactEpsilon?1.f:owl.owlClock/ridge::duration(current);
 // The beam cancels damage in mid-air. Only dislodge snow once the
 // staggered bird actually lands, at the intercept rather than the hero.
 if(touchingDown&&owl.owlClock>=ridge::StaggerLanding&&walkable(owl.pos)){
  const V approach=owl.owlTarget-owl.owlFrom;
  talonImpacts.push_back({owl.pos,length(approach)>.001f?normalized(approach):V{1,1}*.70710678f,
                          TalonImpact::Duration,true});
 }
 if(banking){
  if(!bank.engaged){phase(Flight::Watch);owl.owlWhistled=false;return returnOwl(owl,dt);}
  owl.pos=owl.pos+bank.travel;
  // Commit on the whistle. A steady runner is intercepted, but a change of
  // direction or a roll after this cue can lead the talons into empty ground.
  if(!owl.owlWhistled){
   const bool locking=current==Flight::Above&&owl.owlClock+ContactEpsilon>=ridge::OwlWhistleTime&&length(walkVelocity)>0;
   V velocity{};
   if(dt>0&&!wasRolling&&!wasKnockedBack)velocity=locking?walkVelocity:motion*(1.f/dt);
   const float leadTime=current==Flight::Rise?0.f:(ridge::Dive+ridge::High*(1-t))*ridge::stairBlend(0,ridge::OwlWhistlePhase,t);
   V lead=velocity*leadTime;
   // At close range the runner's tangent overshoots a sidestep as the bird
   // banks. Ease off the lateral lead before the whistle, never after it.
   if(current==Flight::Above&&length(lead)>.02f){
    const V ahead=normalized(player-owl.pos),run=normalized(lead);
    const float sideways=std::abs(ahead.x*run.y-ahead.y*run.x);
    const float walk=1-ridge::stairBlend(BootsSpeed,BootsSpeed*RunMultiplier,length(velocity));
    lead=lead*(1-.095f*ridge::stairBlend(.7f,1.f,sideways)*walk);
   }
   if(length(lead)>3.15f)lead=normalized(lead)*3.15f;
   owl.owlTarget=player;
   if(locking&&length(lead)>.02f){
    // Project the runner's actual slide along a curved rim or a support.
    // Extrapolating one tangent could put all eight samples outside land.
    const V at=travelEnd(player,lead);
    if(walkable(at)&&owlFlightLane(owl.pos,at))owl.owlTarget=at;
   }else if(length(lead)>.02f){
    for(int k=1;k<=8;k++){
     const V at=player+lead*(k*.125f);
     if(!walkable(at)||!owlFlightLane(owl.pos,at))break;
     owl.owlTarget=at;
    }
   }
  }
 }
 if(current==Flight::Above&&owl.owlClock+ContactEpsilon>=ridge::OwlWhistleTime&&!owl.owlWhistled){
  sound(enemyAttackCue(owl.type),owl.owlTarget);owl.owlWhistled=true;
 }
 if(current==Flight::Above)
  aimOwlTalons(owl,owl.owlTarget-owl.pos,std::max(0.f,ridge::High-owl.owlClock),dt);
 if(current==Flight::Dive){
  aimOwlTalons(owl,owl.owlTarget-owl.owlFrom);
  // Older saves can contain a dive already aimed through a closed seal.
  if(!owlFlightLane(owl.pos,owl.owlTarget)){
   phase(Flight::Watch);owl.owlWhistled=false;return returnOwl(owl,dt);
  }
  const V travel=(t>=1?owl.owlTarget:diveEnd)-owl.pos;
  const float contact=owlBeamContact(owl,travel);
  if(contact<=1){
   owl.pos=owl.pos+travel*contact;
   const V lamp=ridge::Mirrors[2];
   if(distance(owl.pos,lamp)<1.9f)owl.pos=lamp+normalized(ridgeLight.beamEnd()-lamp)*2.f;
   sound(Cue::OwlStagger,owl.pos);phase(Flight::Exposed);return true;
  }
  owl.pos=t>=1?owl.owlTarget:diveEnd;
 }
 if(t<1)return true;
 if(current==Flight::Rise){phase(Flight::Above);return true;}
 if(current==Flight::Above){owl.owlFrom=owl.pos;aimOwlTalons(owl,owl.owlTarget-owl.owlFrom);phase(Flight::Dive);return true;}
 if(current==Flight::Dive){
  const V approach=owl.owlTarget-owl.owlFrom;
  // The claws tear the ground even when the player evades the strike.
  // Interceptions by the heliostat and cancelled dives return above.
  talonImpacts.push_back({owl.owlTarget,length(approach)>.001f?normalized(approach):V{1,1}*.70710678f});
  // Resolve the roll and talon contact at the same instant, even if the hero
  // crosses the edge of the strike during the rest of the frame.
  const float impact=std::clamp(remaining,0.f,dt);
  const V at=dt>0?player-motion*(1-impact/dt):player;
  if(!(wasRolling&&rollProtects(rollAge+impact))&&ridge::withinTalons(at,owl.owlTarget,approach,ImpactEdge)&&owlFlightLane(owl.owlTarget,at))
   enemyContact(combat,{impact,float(owl.damage()),at,.25f,normalized(approach),DamageType::Physical,DamageSource::Boss});
  owl.owlCooldown=ridge::OwlCooldown;
 }else{owl.owlCooldown=.85f;owl.owlWhistled=false;}
 phase(Flight::Watch);return true;
}
