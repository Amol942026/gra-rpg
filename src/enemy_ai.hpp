// Included inside Game. Patrol choices have a separate deterministic sequence,
// so wandering never changes the random loot awarded for a kill.
// One broad phase per route, shared by all the little edges expanded by A*
// and by the return-to-patrol search. Longer sight rays and path smoothing
// still use the full list. The index never outlives the search that built it.
struct RouteObstacles {
 static constexpr float MaxAxis=1.001f;
 CollisionGrid<MapSize> grid;
 SiteCells sites;
 float reach;
 std::vector<const Prop*> items;
 RouteObstacles(const Game& g,float radius,const std::vector<const Prop*>* nearby=nullptr)
     :grid(int(nearby?nearby->size():g.props.size())*3),sites(g.contactSites(radius+MaxAxis+.01f)),reach(radius){
  if(nearby)items=*nearby;
  else{items.reserve(g.props.size());for(const auto& prop:g.props)items.push_back(&prop);}
  for(int i=int(items.size())-1;i>=0;--i){
   const auto& p=*items[i];
   if(p.type==RidgeRefuge&&g.inRidge())continue;
   grid.insert(i,p.pos.x,p.pos.y,propCollisionReach(p)+radius+MaxAxis+.01f);
  }
 }
 template<class Test>bool any(V from,Test blocks)const{
  auto row=grid.at(from.x,from.y);
  for(int i=row.next(0);i<int(items.size());i=row.next(i+1))if(blocks(*items[i]))return true;
  return false;
 }
};
bool clearEnemyTerrain(V from,V to,float padding,bool fromDry=false)const{
 if(inMarsh()){
  if(marsh::crossesWater(from,to,padding))return false;
 }else if((!fromDry&&blockedGround(from,padding))||groundStepBlocked(from,to,padding))return false;
 if(inDesert()&&segmentCircle(from,to-from,DesertOasis,OasisRadius+padding)<=1)return false;
 return true;
}
bool clearEnemySegment(V from,V to,float padding,const std::vector<const Prop*>* nearby=nullptr,
                       const RouteObstacles* obstacles=nullptr,bool fromDry=false)const{
 V delta=to-from;
 const bool local=obstacles&&padding<=obstacles->reach&&
                  std::abs(delta.x)<=RouteObstacles::MaxAxis&&std::abs(delta.y)<=RouteObstacles::MaxAxis;
 if(!clearEnemyTerrain(from,to,padding,fromDry))return false;
 if(!local||obstacles->sites.contains(from)){
  if(shrineContact(from,delta,padding)<=1)return false;
  if(hasFountains())for(V f:fountains())if(segmentCircle(from,delta,f,FountainRadius+padding)<=1)return false;
  for(const auto& c:chests)if(c.location==location&&segmentCircle(from,delta,c.pos,ChestRadius+padding)<=1)return false;
 }
 const V middle=from+delta*.5f;
 const V half{std::abs(delta.x)*.5f+padding+.001f,std::abs(delta.y)*.5f+padding+.001f};
 auto blocks=[&](const Prop& p){
  if(p.type==RidgeRefuge&&inRidge())return false;
  const float r=propCollisionReach(p);
  if(std::abs(middle.x-p.pos.x)>half.x+r||std::abs(middle.y-p.pos.y)>half.y+r)return false;
  return anyPropContact(p,[&](V center,float r){return segmentCircle(from,delta,center,r+padding)<=1;});
 };
 if(local)
  return !obstacles->any(from,blocks);
 if(nearby){for(const auto* p:*nearby)if(blocks(*p))return false;}
 else{
  auto list=sceneryIndex.candidates(middle,std::max(half.x,half.y));
  for(int i=list.next(0);i<int(props.size());i=list.next(i+1))if(blocks(props[i]))return false;
 }
 return true;
}
// A moving patrol and the hero can graze the detection circle without
// crossing it. Do not start a whole chase on coordinate rounding alone.
static float sightRadius(const Enemy& e){
 const bool patrolling=e.type!=CopperOwl&&e.patrolGoalActive&&e.behavior!=EnemyBehavior::Chase;
 return patrolling?EnemySightRange-ImpactEdge:EnemySightRange;
}
bool canSeePlayer(const Enemy& e,V at)const{
 return e.alive&&!dead()&&distance(e.pos,at)<sightRadius(e)&&clearEnemySegment(e.pos,at,0);
}
bool canSeePlayer(const Enemy& e)const{return canSeePlayer(e,player);}
bool usesCinders(const Enemy& e)const{
 return (inVolcano()||testSummon(e.id))&&volcanoRanged(e.type);
}
// Sight can graze an obstacle. A blow needs the same clearance as the hero's
// strike, and a projectile needs room for its whole radius.
bool clearStrikeLane(const Enemy& e,V from,V target,float lungeMargin=0)const{
 if(usesCinders(e))return clearIncomingRay(from,target,CinderSpeed,CinderRadius);
 if(solidContact(target,from-target,MeleeCoverPadding)<=1)return false;
 // Check the approach when choosing a strike position, including the
 // final waypoint of a detour. A clear ray can still clip a broad body.
 if(e.type!=MarshLeech||distance(from,target)<marsh_leech::BiteContact)return true;
 // The leech has to slide its whole body forward before biting.
 // Check the same separation from trunks as the lunge, otherwise it
 // can keep attempting a bite from a tangent it can never leave.
 const V approach=biteApproach(from,target);
 return clearEnemyTerrain(from,from+approach,e.radius()+lungeMargin)&&
        footprintContact(from,approach,e.radius()+std::max(lungeMargin,EnemySeparation),true).fraction>1;
}
static void faceEnemyTowards(Enemy& e,V aim){
 if(length(aim)<=.05f)return;
 e.animation.faceAim(aim.x,aim.y,smoothEnemyTurn(e.type));
}
bool enemyPositionClear(V p,float radius,float clearance=.003f,const RouteObstacles* obstacles=nullptr)const{
 if(shrineBlocks(p,radius+clearance)||blockedGround(p,radius)||(inDesert()&&desertWater(p,radius)))return false;
 if(p.x<MapWalkMin+radius||p.y<MapWalkMin+radius||p.x>MapWalkMax-radius||p.y>MapWalkMax-radius)return false;
 if(hasFountains())for(V f:fountains())if(distance(p,f)<FountainRadius+radius)return false;
 for(const auto& c:chests)if(c.location==location&&distance(p,c.pos)<ChestRadius+radius+clearance)return false;
 if(obstacles)return !obstacles->any(p,[&](const Prop& prop){return propBlocks(prop,p,radius+clearance);});
 auto list=sceneryIndex.candidates(p,radius+clearance);
 for(int i=list.next(0);i<int(props.size());i=list.next(i+1)){
  const auto& prop=props[i];
  if((prop.type!=RidgeRefuge||!inRidge())&&propBlocks(prop,p,radius+clearance))return false;
 }
 return true;
}
// Check the active field when it becomes playable. An old patrol anchor can
// now be inside a chest even if its owner is currently on the other side.
void ensureEnemyFooting(){
 SceneryIndex::Scope field(sceneryIndex,props,!inTower());
 if(inTower())return;
 ensureShrineLanes();
 // A new chest, fountain or ravine may cover a previously legal drop.
 // Only the active field has its full collision map, including the shrines.
 auto clearDrop=[&](V at){return walkable(at);};
 for(auto& drop:ground)if(groundVisible(drop)&&!drop.value.empty())
  repairFooting(drop.pos,clearDrop);
 for(auto& e:enemies)if(e.alive){
  auto clear=[&](V at){return enemyPositionClear(at,e.radius(),0);};
  repairFooting(e.home,clear);
  // A new ravine can displace a whole pack onto the same bank. Reserve
  // the footprints of its neighbours, including those still to be checked.
  // Leave legal positions bit-exact even during an existing close contact.
  const bool moved=!e.owlOverhead()&&!clear(e.pos)&&repairFooting(e.pos,[&](V at){
   if(!clear(at))return false;
   for(const auto& other:enemies)
    if(&other!=&e&&other.alive&&!other.owlOverhead()&&
       distance(at,other.pos)<e.radius()+other.radius()+.0021f)return false;
   return true;
  });
  if(e.behavior==EnemyBehavior::Chase&&e.patrolGoalActive){
   // A saved chase remembers a sighting, not the hero's live position.
   // Keep that memory when the ground beneath either actor has changed.
   const bool shifted=inVolcano()&&caldera_rifts::blocked(e.patrolGoal,HeroBodyRadius)&&
                      repairFooting(e.patrolGoal,[&](V at){return walkable(at);});
   if(moved||shifted){e.detour={};e.patrolBlocked=0;}
  }else if(moved)e.patrolGoalActive=false;
  // A saved patrol leg can cross a new base even if both endpoints are safe.
  if(e.patrolGoalActive&&(e.behavior==EnemyBehavior::Patrol||e.behavior==EnemyBehavior::Return)&&
     shrineContact(e.pos,e.patrolGoal-e.pos,e.radius())<=1){
   e.patrolGoalActive=false;
   e.patrolBlocked=0;
  }
 }else if(e.type==CopperOwl&&testSummon(e.id)&&!e.dying()&&!walkable(e.pos)){
  // Old DEV saves could leave a body in a chasm. During a field switch
  // the player still has coordinates from the previous map.
  e.pos=e.owlTarget=summonedOwlLanding(e.pos,e.home);
 }else if(e.type!=CopperOwl&&!e.dying()&&!enemyPositionClear(e.pos,e.radius(),0)){
  // Preserve legal corpses exactly, including small enemies on a narrow bank.
  // A displaced body needs both room for its footprint and access to its loot.
  repairFooting(e.pos,[&](V at){return enemyPositionClear(at,e.radius(),0)&&walkable(at);});
 }
}
// A queue needs time to drain. Only preserve the last sighting while an
// actual pursuer is in the way, and never extend a lost trail indefinitely.
static constexpr float BridgeQueueBudget=20.f;
void waitInQueue(Enemy& e,float dt,bool visible)const{
 // At the single-file crossing a full pack can wait through several
 // volleys and charge recoveries. Leaving the last-seen area still ends it.
 const float allowance=inBridgeQueue(e)?BridgeQueueBudget:8.f;
 if(visible||e.detour.queueDelay>=allowance)return;
 e.patrolWait+=dt;
 e.detour.queueDelay+=dt;
}
bool onBridgeLane(const Enemy& e)const{
 if(!inRidge())return false;
 if(ridge::bridgeDeck(e.pos)||ridge::bridge(e.pos)<.58f)return true;
 if(!ridge::nearBridgeLanding(e.pos,2)||ridge::bridge(e.patrolGoal)>=ridge::bridge(e.pos))return false;
 // Two pursuers beside the same landing can be heading around a
 // boulder on that bank. Let them yield at the bend as on open land.
 const float bank=ridge::along(e.pos,ridge::BridgeA,ridge::BridgeB);
 return (bank>0&&bank<1)||ridge::along(e.patrolGoal,ridge::BridgeA,ridge::BridgeB)!=bank||
        ridge::bridge(e.patrolGoal)<2.f;
}
// The front pursuer rounding a bend can need the very patch the follower
// occupies. If sliding round it would barely move us or run into the bank,
// yield on the open side for this step, keeping the normal body radius.
V yieldAtBend(const Enemy& e,const Enemy& leader,V normal,V slide,float step)const{
 const V lead=(leader.detour.turns.empty()?leader.patrolGoal:leader.detour.turns.back())-leader.pos;
 if(ridge::dot(lead,normal)>=0)return slide;
 constexpr float lookAhead=.20f;
 auto open=[&](V dir,float span){return clearEnemySegment(e.pos,e.pos+dir*span,e.radius());};
 if(length(slide)>=.25f*step&&open(normalized(slide),lookAhead))return slide;
 V tangent{-normal.y,normal.x};
 if(ridge::dot(tangent,lead)>0)tangent=tangent*-1.f;
 for(float span:{lookAhead,step}){
  for(V out:{normal*-1.f,tangent*2.f-normal,tangent*-2.f-normal,tangent,tangent*-1.f}){
   const V dir=normalized(out);
   // A tiny pocket may fit just a step. Don't step back into the
   // leader's path when the opposite tangent runs out of space.
   if(span<lookAhead&&ridge::dot(dir,lead)>0)continue;
   if(open(dir,span))return dir*step;
  }
 }
 return slide;
}
static constexpr float EnemySeparation=.002f;
static constexpr float BypassLookahead=.75f;
V chaseVelocity(Enemy& enemy,V aim,float speed,float dt,bool visible)const{
 const float remaining=length(aim);
 if(remaining<=.00001f)return {};
 const V forward=aim*(1.f/remaining),side{-forward.y,forward.x};
 // Once off the deck, follow the planned leg between the posts. A second
 // sideways avoidance steer here can turn the leader back into the queue.
 // Body and post contacts still resolve normally in moveEnemies.
 // Let the queue spread as soon as the hindmost part clears
 // the rail. Small creatures can fan out sooner than an ibex.
 const float railExit=enemy.radius()+ridge::BridgePostRadius;
 if(visible&&inRidge()&&ridge::nearBridgeLanding(enemy.pos,2)&&!ridge::bridgeDeck(enemy.pos)){
  const float edge=ridge::bridge(enemy.pos);
  if(edge<=railExit&&ridge::bridge(enemy.patrolGoal)>edge)return forward*speed;
 }
 const bool lane=onBridgeLane(enemy);
 // At a bend there may be no room for the tangent. Keep the queue
 // clearance and let the follower yield on the open side of the bank.
 const bool narrow=lane||!enemyPositionClear(enemy.pos,enemy.radius()+.35f,0.f);
 const bool direct=visible&&enemy.detour.turns.empty()&&!narrow;
 // Ignore neighbours already beyond the target and its contact margin.
 float nearest=remaining+(direct?.35f:0.f),offset=0;
 const Enemy* blocker=nullptr;
 bool contact=false;
 for(const auto& other:enemies){
  if(!other.alive||other.id==enemy.id||other.owlOverhead())continue;
  const V delta=other.pos-enemy.pos;
  const float clearance=enemy.radius()+other.radius();
  if(outsideCircleBounds(delta,clearance+BypassLookahead))continue;
  if(other.behavior==EnemyBehavior::Chase&&!outsideCircleBounds(delta,clearance+.25f))contact=true;
  const float ahead=ridge::dot(delta,forward),lateral=ridge::dot(delta,side);
  if(direct){
   // A knockback can put the hero partly inside the front rank.
   // Check the near edge of a neighbour, even if its centre is past
   // the hero. Only steer if we will touch it before reaching our gap.
   const float span=clearance+.003f;
   const float chord=span*span-lateral*lateral;
   if(ahead<=.0001f||ahead>=nearest||chord<=0||
      ahead-std::sqrt(chord)>remaining-pursuitSpacing(enemy))continue;
  }else if(ahead<=.02f||ahead>=nearest||std::abs(lateral)>=clearance*.88f)continue;
  nearest=ahead;offset=lateral;blocker=&other;
 }
 V direction=forward;
 if(blocker&&!lane){
  // Pass on the open side instead of pushing the first attacker into the hero.
  float sign=std::abs(offset)>.035f?(offset>0?-1.f:1.f):(hash(enemy.id,blocker->id)&1?1.f:-1.f);
  // Beyond the posts a blocked front rank needs to fan out. Keep
  // its chosen side of the exit when two moving neighbours take
  // turns being the closest blocker.
  if(visible&&inRidge()&&ridge::nearBridgeLanding(enemy.pos,2)&&
     ridge::bridge(enemy.pos)>railExit){
   const V exit=distance(enemy.pos,ridge::BridgeA)<distance(enemy.pos,ridge::BridgeB)?ridge::BridgeA:ridge::BridgeB;
   const V path=normalized(enemy.patrolGoal-exit);
   const float lateral=ridge::dot(enemy.pos-exit,{-path.y,path.x});
   if(std::abs(lateral)>.1f&&ridge::dot(enemy.patrolGoal-enemy.pos,path)>0&&ridge::dot(forward,path)>0)
    sign=lateral<0?-1.f:1.f;
  }
  for(float turn:{sign,-sign}){
   V bypass;
   if(direct){
    // Aim along the tangent to the two footprints. The correction
    // fades as the direct line opens, instead of snapping sideways.
    const V toward=blocker->pos-enemy.pos;
    const float span=enemy.radius()+blocker->radius()+.003f;
    const float sine=std::min(1.f,span/length(toward));
    const V axis=normalized(toward);
    bypass=axis*std::sqrt(std::max(0.f,1.f-sine*sine))+V{-axis.y,axis.x}*(turn*sine);
   }else bypass=normalized(forward*.46f+side*turn);
   if(enemyPositionClear(enemy.pos+bypass*.20f,enemy.radius())){direction=bypass;break;}
  }
 }
 // A detour round the front rank costs time even before the two bodies
 // touch. Count that time only once, and only for an active pursuit.
 bool queued=!lane&&blocker&&blocker->behavior==EnemyBehavior::Chase;
 if(!contact){
  if(queued)waitInQueue(enemy,dt,visible);
  return direction*speed;
 }
 // Let the front rank spread out using normal combat separation as soon
 // as it clears the uprights. Otherwise it seals the exit behind itself.
 if(!lane&&visible&&inRidge()&&ridge::nearBridgeLanding(enemy.pos,2)&&ridge::bridge(enemy.pos)>railExit)
  return direction*speed;
 // Keep the tangential step around a crowd. On the centre line of the
 // bridge brake instead, so a follower cannot slide alongside the leader.
 const bool singleFile=lane&&ridge::bridge(enemy.pos)<.58f;
 V bridgeAxis{};
 bool following=false;
 if(lane){
  bridgeAxis=normalized(ridge::BridgeB-ridge::BridgeA);
  const float along=ridge::dot(enemy.patrolGoal-enemy.pos,bridgeAxis);
  // Within striking distance the group needs room to turn and spread out.
  following=std::abs(along)>2.f;
  if(along<0)bridgeAxis=bridgeAxis*-1.f;
 }
 V move=direction*(speed*dt);
 for(const auto& other:enemies){
  if(!other.alive||other.id==enemy.id||other.owlOverhead()||other.behavior!=EnemyBehavior::Chase)continue;
  const V gap=other.pos-enemy.pos;
  const float clearance=enemy.radius()+other.radius();
  if(outsideCircleBounds(gap,clearance+.25f))continue;
  const float d=length(gap);
  if(d<.0001f||d>clearance+.25f)continue;
  // The next turn can point sideways or even back towards a follower.
  // Order the queue by progress along the deck.
  // moveEnemies still resolves actual contacts with the entire group.
  const bool competing=!lane&&other.patrolGoalActive&&!other.plantedAttack()&&!other.chargeBusy();
  if(following){
   const float ahead=ridge::dot(gap,bridgeAxis);
   const bool first=ahead<0||(ahead==0&&enemy.id<other.id);
   // Shoulder to shoulder at the rails, turning both bodies inward
   // at once can reverse both moves. Give the open lane priority at
   // the narrowing bank, then the lead animal. The other waits.
   if(d<clearance+.12f&&ahead*ahead<.5f*d*d){
    // After a U-turn one pursuer may be on the wide bank just outside
    // the rail. The one aligned with the deck can still pass it.
    // A half-tile lookahead parallel to a rail can round a few ulps
    // over its edge. Allow for that only when ordering the queue.
    auto laneOpen=[&](const Enemy& e){
     return ridge::bridgeDeck(e.pos)&&!blockedGround(e.pos+bridgeAxis*.5f,e.radius()-.0001f);
    };
    const bool open=laneOpen(enemy),beside=laneOpen(other);
    if(open||beside){
     if(!open||(beside&&!first)){waitInQueue(enemy,dt,visible);return {};}
     const V tangent=bridgeAxis-gap*(std::max(0.f,ahead)/(d*d));
     const V pass=normalized(tangent)*length(move);
     if(clearEnemySegment(enemy.pos,enemy.pos+pass,enemy.radius())){
      move=pass;
      continue;
     }
    }
   }
   if(first)continue;
  }else if(competing){
   // At a bend both legs can point into the same gap. The follower
   // must brake, but must not veto the leader's step as well. Compare
   // the actual paths around cover, keeping body contact in moveEnemies.
   const float us=pursuitDistance(enemy,enemy.patrolGoal);
   const float them=pursuitDistance(other,enemy.patrolGoal);
   if(us<them||(us==them&&enemy.id<other.id))continue;
  }
  const V normal=gap*(1.f/d);
  if(ridge::dot(normal,forward)>.1f)queued=true;
  const float into=ridge::dot(move,normal);
  // The last waypoint beside another attacker must remain reachable.
  // Keep the extra queue space only at narrow passages.
  const float room=std::max(0.f,d-clearance-(narrow?.015f:EnemySeparation));
  if(into<=room)continue;
  move=singleFile?move*(room/into):move-normal*(into-room);
  if(competing&&room==0)move=yieldAtBend(enemy,other,normal,move,speed*dt);
 }
 if(queued)waitInQueue(enemy,dt,visible);
 return move*(1.f/dt);
}
#include "pursuit.hpp"
// A diagonal opening between two round supports can be narrower than
// even the fine grid. Line up with the gap, then walk along its tangent.
// Check the full body on each leg. No obstacle or actor changes size.
bool planNarrowPass(const Enemy& e,V target,float stop,std::vector<V>& turns,bool extend=false)const{
 const float r=e.radius();
 struct Rim {V center;float radius;};
 std::vector<Rim> rims;
 // Test the corridor ahead, not just the supports already at the feet.
 const V axis=normalized(target-e.pos);
 const float reach=extend?0.f:std::min(LocalRouteRadius,distance(target,e.pos));
 const V half{r+1+reach*std::abs(axis.x),r+1+reach*std::abs(axis.y)};
 auto beside=[&](V at,float pad){
  const float along=std::clamp(ridge::dot(at-e.pos,axis),0.f,reach);
  return distance(at,e.pos+axis*along)<pad+1;
 };
 visitFootprints(e.pos,half,true,[&](V at,float radius){
  if(beside(at,radius+r))rims.push_back({at,radius+r});
  return false;
 });
 for(size_t a=0;a<rims.size();a++)for(size_t b=0;b<a;b++){
  const auto& left=rims[a];const auto& right=rims[b];
  const float gap=distance(left.center,right.center)-left.radius-right.radius;
  if(gap<=0||gap>.375f)continue;
  const V normal=normalized(right.center-left.center);
  const V mid=left.center+normal*(left.radius+.5f*gap);
  if(!beside(mid,0))continue;
  const V foot=e.pos-normal*ridge::dot(e.pos-mid,normal);
  V tangent={-normal.y,normal.x};
  if(ridge::dot(tangent,target-mid)<0)tangent=tangent*-1;
  if(!extend&&ridge::dot(e.pos-mid,tangent)>.1f)continue;
  // A local crossing heads towards the goal. When escaping a pocket
  // on a long return, either side can lead to the rest of the route.
  const float spans[]={.75f,extend?-.75f:1.f,1.25f,.5f};
  for(int i=0;i<(extend?2:4);++i){
   const float span=spans[i];
   const V exit=mid+tangent*span;
   if(distance(exit,e.pos)<.01f||!enemyPositionClear(exit,r,0))continue;
   V first=exit;
   if(!clearEnemySegment(e.pos,exit,r)){
    // A cliff can cut off the projection. Try entering closer to the centre.
    bool aligned=false;
    for(float t:{0.f,.5f,.75f,.875f,1.f}){
     first=mid+(foot-mid)*t;
     if(distance(first,e.pos)>.0001f&&clearEnemySegment(e.pos,first,r)&&clearEnemySegment(first,exit,r)){
      aligned=true;break;
     }
    }
    if(!aligned)continue;
   }
   if(extend){
    Enemy beyond=e;beyond.pos=exit;
    if(!planWideRoute(beyond,target,stop,turns,true))continue;
   }else{
    const float d=distance(exit,target);
    const V end=d>stop?target+(exit-target)*(stop/d):exit;
    if(!enemyPositionClear(end,r,0)||!clearEnemySegment(exit,end,r)||
       !clearEnemySegment(end,target,0)||!clearStrikeLane(e,end,target))continue;
    if(d>stop)turns.push_back(end);
   }
   turns.push_back(exit);
   if(distance(first,exit)>.0001f)turns.push_back(first);
   return true;
  }
 }
 return false;
}
// Direct return is cheap. A blocked return uses a small map-grid search, only
// when selecting the next waypoint, with clearance for the creature's body.
bool homeWaypoint(const Enemy& e,V& goal,std::vector<V>* pending=nullptr)const{
 const float radius=e.radius();
 std::vector<V> scratch;
 auto& turns=pending?*pending:scratch;
 if(enemyPositionClear(e.home,radius,0)&&clearEnemySegment(e.pos,e.home,radius)){
  turns.clear();goal=e.home;return true;
 }
 // Recentring the grid at the first corner can send the next leg right
 // back to the start. Keep a verified route while its next leg stays open.
 auto takeLeg=[&]{
  if(turns.empty())return false;
  goal=turns.back();turns.pop_back();return true;
 };
 if(!turns.empty()){
  if(distance(turns.front(),e.home)<=.26f&&clearEnemySegment(e.pos,turns.back(),radius))return takeLeg();
  turns.clear();
 }
 if(distance(e.pos,e.home)<=EnemySightRange){
  if(planLocalRoute(e,e.home,.25f,turns)&&takeLeg())return true;
  if(distance(e.pos,e.home)<=PatrolRadius)return false;
 }
 constexpr int Cells=MapSize*MapSize;
 const RouteObstacles obstacles(*this,radius);
 auto clearStep=[&](V a,V b){return clearEnemySegment(a,b,radius,nullptr,&obstacles);};
 // One entry is a cell index or a negative sentinel. Leave stack
 // space for the refined path search when this coarse grid has no exit.
 static_assert(Cells-1<=std::numeric_limits<std::int16_t>::max());
 std::array<std::int16_t,Cells> parents,queue;parents.fill(-2);
 std::array<signed char,Cells> usable;usable.fill(-1);
 auto position=[](int cell){return V{float(cell%MapSize),float(cell/MapSize)};};
 auto clear=[&](int cell){if(usable[cell]<0)usable[cell]=enemyPositionClear(position(cell),radius,.003f,&obstacles);return usable[cell]!=0;};
 int start=-1;float nearest=1e9f;int cx=int(std::round(e.pos.x)),cy=int(std::round(e.pos.y));
 for(int y=std::max(1,cy-2);y<=std::min(MapSize-2,cy+2);y++)for(int x=std::max(1,cx-2);x<=std::min(MapSize-2,cx+2);x++){
  int cell=y*MapSize+x;float d=distance(e.pos,position(cell));
  if(d<nearest&&clear(cell)&&clearStep(e.pos,position(cell))){nearest=d;start=cell;}
 }
 // Between close palm trunks a whole-tile grid can contain a single
 // isolated point. Refine only when that grid offers no way out.
 auto fineReturn=[&]{
  if(distance(e.pos,e.home)>PursuitRouteLimit)return false;
  if(!planWideRoute(e,e.home,.25f,turns,true)&&!planNarrowPass(e,e.home,.25f,turns,true))return false;
  return takeLeg();
 };
 if(start<0)return fineReturn();
 int head=0,tail=0,best=start;float bestDistance=distance(position(start),e.home);
 queue[tail++]=start;parents[start]=-1;
 while(head<tail){
  int cell=queue[head++];V p=position(cell);float d=distance(p,e.home);
  if(d<bestDistance){bestDistance=d;best=cell;}
  if(d<.8f&&clearStep(p,e.home)){best=cell;break;}
  for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
   if(dx==0&&dy==0)continue;int x=int(p.x)+dx,y=int(p.y)+dy;
   if(x<1||y<1||x>=MapSize-1||y>=MapSize-1)continue;
   int next=y*MapSize+x;
   if(parents[next]!=-2||!clear(next)||!clearStep(p,position(next)))continue;
   parents[next]=cell;queue[tail++]=next;
  }
 }
 if(best==start&&fineReturn())return true;
 int step=best;while(parents[step]>=0&&parents[step]!=start)step=parents[step];
 goal=distance(e.pos,position(start))>.18f?position(start):position(step);
 return distance(e.pos,goal)>.08f;
}
float patrolPause(Enemy& e){return .65f+(hash(e.id,int(e.patrolSequence++))%1401)*.001f;}
bool choosePatrolGoal(Enemy& e){
 for(int attempt=0;attempt<24;attempt++){
  unsigned h=hash(e.id,int(e.patrolSequence++));float angle=(h%6283)*.001f;
  float radius=.65f+((h>>13)%1001)*.001f*(PatrolRadius-.65f);
  V goal=e.home+V{std::cos(angle),std::sin(angle)}*radius;
  if(distance(goal,e.pos)<.5f||!enemyPositionClear(goal,e.radius())||!clearEnemySegment(e.pos,goal,e.radius()+.001f))continue;
  e.patrolGoal=goal;e.patrolGoalActive=true;e.behavior=EnemyBehavior::Patrol;return true;
 }
 e.patrolWait=.5f;e.behavior=EnemyBehavior::Idle;return false;
}
static constexpr float PatrolStop=.1f;
static V patrolCourse(const Enemy& e,float dt){
 const V delta=e.patrolGoal-e.pos;
 const float speed=enemySpeed(e.type)*(e.behavior==EnemyBehavior::Return?1.f:PatrolSpeedFactor);
 return normalized(delta)*std::min(speed,length(delta)/dt);
}
V patrolVelocity(Enemy& e,float dt){
 if(dt<=0)return {};
 if(e.behavior==EnemyBehavior::Chase){e.behavior=EnemyBehavior::Return;e.patrolGoalActive=false;e.patrolWait=e.patrolBlocked=0;e.detour.turns.clear();}
 if(distance(e.pos,e.home)>PatrolRadius+.1f&&e.behavior!=EnemyBehavior::Return){e.behavior=EnemyBehavior::Return;e.patrolGoalActive=false;e.patrolWait=0;}
 const bool returning=e.behavior==EnemyBehavior::Return;
 if(returning&&distance(e.pos,e.home)<.3f){e.behavior=EnemyBehavior::Idle;e.patrolGoalActive=false;e.patrolWait=patrolPause(e);e.detour.turns.clear();return {};}
 const float frame=dt;
 if(e.patrolGoalActive&&distance(e.pos,e.patrolGoal)<(returning?.005f:PatrolStop)){
  e.patrolGoalActive=false;
  if(!returning){e.behavior=EnemyBehavior::Idle;e.patrolWait=patrolPause(e);}
 }
 if(!e.patrolGoalActive){
  if(e.patrolWait>0){
   const float paused=std::min(e.patrolWait,dt);
   e.patrolWait-=paused;dt-=paused;
   if(dt<=0)return {};
  }
  if(returning){
   if(!homeWaypoint(e,e.patrolGoal,&e.detour.turns)){
    if(distance(e.pos,e.home)<=PatrolRadius)e.behavior=EnemyBehavior::Idle;
    e.patrolWait=.5f;return {};
   }
   e.patrolGoalActive=true;
  }
  else if(!choosePatrolGoal(e))return {};
 }
 // Walk only for the time left after the pause. Limit the last stride
 // to the stopping circle so a long frame cannot shorten the next leg.
 if(!returning){
  const V delta=e.patrolGoal-e.pos;
  const float d=length(delta),budget=enemySpeed(e.type)*PatrolSpeedFactor*dt;
  if(d<=PatrolStop+budget){
   const V axis=normalized(delta);
   const V stop=e.pos+axis*(d-PatrolStop);
   const float walk=terrain_height::surfaceDistance(location,e.pos,stop);
   return axis*(std::min(budget,walk)/frame);
  }
 }
 return patrolCourse(e,dt)*(dt/frame);
}
void finishPatrolStep(Enemy& e,V from,float dt){
 if(e.behavior!=EnemyBehavior::Patrol||distance(e.pos,e.patrolGoal)>PatrolStop+ImpactEdge)return;
 const float elapsed=terrain_height::surfaceDistance(location,from,e.pos)/(enemySpeed(e.type)*PatrolSpeedFactor);
 e.patrolGoalActive=false;e.behavior=EnemyBehavior::Idle;e.patrolBlocked=0;
 e.patrolWait=patrolPause(e)-std::max(0.f,dt-elapsed);
}

