#pragma once
// Included inside Game. Sight is a ray, walking needs room for the entire
// creature. Stop the route at a point from which the target can be attacked.
static constexpr float LocalRouteRadius=9.f;
static constexpr float PursuitRouteLimit=48.f;
static constexpr float LargeBossWindupRange=1.9f;
static bool largeMeleeBoss(int type){return type==DesertBossType||type==VolcanoBossType;}
static float blockedMeleeLimit(int type){
 // In the corner even the closest legal centre of the dune is 1.45*sqrt(2)
 // tiles away. The real impact radius is still the absolute upper bound.
 return largeMeleeBoss(type)?LargeBossMeleeReach:enemyInfo(type).attackReach+HeroBodyRadius;
}
bool searchRoute(const Enemy& e,V goal,float stop,const std::vector<const Prop*>& nearby,std::vector<V>& turns,
                 float step,int half,int budget,const std::vector<const Enemy*>& blockers={},bool alternateFinish=false,bool forAbility=false)const{
 const int width=half*2+1,cells=width*width;
 const float radius=e.radius();
 const RouteObstacles obstacles(*this,radius,&nearby);
 // Anchor routes past rifts, and the leech's full-body approach to a
 // bite, in the world. A small change in the starting feet must not
 // move a shortcut across the bank. Charge the real first leg.
 const bool fixedApproach=(inMarsh()&&e.type==MarshLeech)||
                          (inVolcano()&&caldera_rifts::possible(e.pos,goal,radius+step));
 const V base=step>=.375f&&!fixedApproach?e.pos:V{std::round(e.pos.x/step)*step,std::round(e.pos.y/step)*step};
 // Keep the closest lattice point as a candidate. Replacing it by
 // the feet removed the next forward step on one side of a cell's
 // midpoint and the backward step on the other.
 const int origin=fixedApproach?cells:cells/2;
 auto point=[&](int i){return i==origin?e.pos:base+V{float(i%width-half),float(i/width-half)}*step;};
 // A temporary detour around the front rank must not send a pursuer
 // back into the single-file queue when both it and the hero are
 // already on the same bank. Search for room on that bank instead.
 bool stayOnBank=false;
 if(!blockers.empty()&&inRidge()&&ridge::nearBridgeLanding(e.pos,2)){
  const float at=ridge::along(e.pos,ridge::BridgeA,ridge::BridgeB);
  stayOnBank=(at==0||at==1)&&ridge::along(goal,ridge::BridgeA,ridge::BridgeB)==at;
 }
 auto clear=[&](V a,V b){
  if(stayOnBank&&ridge::bridgeDeck(b))return false;
  for(const auto* other:blockers)
   if(segmentCircle(a,b-a,other->pos,radius+other->radius())<=1)return false;
  // Except for the initial feet, each start was already checked
  // as the destination of an edge with this radius in this search.
  const bool first=a.x==e.pos.x&&a.y==e.pos.y;
  if(first){
   // A narrow tongue of water can fit between the first two path samples.
   const V stepStart=a+normalized(b-a)*std::min(length(b-a),enemySpeed(e.type)/120.f);
   if(blockedGround(stepStart,radius))return false;
  }
  return b.x>=MapWalkMin+radius&&b.y>=MapWalkMin+radius&&b.x<=MapWalkMax-radius&&b.y<=MapWalkMax-radius&&
         clearEnemySegment(a,b,radius,&nearby,&obstacles,!first);
 };
 // Bounded A* starting at the actual feet, including diagonal edge checks.
 struct Node {
  int index;float cost,estimate;
  bool operator<(const Node& other)const{return estimate>other.estimate;}
 };
 // One workspace per pathfinding thread. Searches never nest. A parent
 // can only be read after recording a finite cost in the current search.
 struct Frontier:std::priority_queue<Node>{
  std::vector<float> costs;
  std::vector<int> parents,changed;
  void reset(int n){
   c.clear();
   for(int index:changed)costs[index]=1e9f;
   changed.clear();
   if(int(costs.size())<n){
    costs.resize(n,1e9f);
    parents.resize(n);
   }
  }
  void set(int cell,int parent,float cost){
   if(costs[cell]==1e9f)changed.push_back(cell);
   costs[cell]=cost;
   parents[cell]=parent;
  }
 };
 static thread_local Frontier workspace;
 auto& open=workspace;
 open.reset(cells+fixedApproach);
 auto& cost=open.costs;
 auto& parent=open.parents;
 open.set(origin,origin,0);
 open.push({origin,0,distance(e.pos,goal)});
 int finish=-1;
 float estimate=0,best=0;
 V last{};
 // Shore and cliff tests sample the terrain along each edge. Bound the work
 // even when a large creature cannot fit anywhere near the target.
 for(int expanded=0;!open.empty()&&expanded<budget;){
  const auto current=open.top();open.pop();
  const int cell=current.index;
  if(finish>=0&&current.estimate>estimate+ImpactEdge)break;
  if(current.cost>cost[cell])continue;
  ++expanded;
  const V at=point(cell);
  const float d=distance(at,goal);
  // A corner can leave a narrow arc in reach of the target even though
  // no grid point and no radial step from a grid point fit there. On the
  // fallback search try neighbouring bearings for just the final stride.
  V endPoint=d>stop?goal+(at-goal)*(stop/d):at;
  auto canFinish=[&]{
   return (d<=stop||clear(at,endPoint))&&clearEnemySegment(endPoint,goal,0,&nearby)&&
          (forAbility?(distance(endPoint,goal)>=enemyAbilityProfile(e.type).minRange&&
                       canAimEnemyAbility(e,endPoint,goal)):clearStrikeLane(e,endPoint,goal));
  };
  const float lastStep=alternateFinish?1.f:step;
  bool arrived=d<=stop+lastStep&&canFinish();
  if(!arrived&&alternateFinish&&stop>.5f&&d>stop&&d<=stop+1.f){
   const V radial=endPoint-goal,tangent{-radial.y,radial.x};
   for(int k=1;k<=90&&!arrived;++k){
    const float angle=k*(AnimationPi/360.f);
    const V ahead=goal+radial*std::cos(angle),side=tangent*std::sin(angle);
    for(float sign:{-1.f,1.f}){
     endPoint=ahead+side*sign;
     const float leg=distance(at,endPoint);
     if(leg>1.25f||current.cost+leg>PursuitRouteLimit)break;
     if(canFinish()){arrived=true;break;}
    }
   }
  }
  if(arrived){
   // The heuristic can tie at neighbouring firing positions. Compare
   // the actual final legs before picking a flank, so the last bits of
   // a moving target's position cannot reverse a turn.
   const float actual=current.cost+distance(at,endPoint);
   if(finish<0)estimate=current.estimate;
   if(finish<0||actual<best-ImpactEdge){
    finish=cell;best=actual;last=endPoint;
   }
   continue;
  }
  // A diagonal exit between a stair post and a rock can miss all
  // eight neighbours. Test a wider fan only at the start of the fine
  // fallback, sweeping the complete body up to each candidate.
  const int fan=cell==origin&&alternateFinish&&step<=.25f?4:1;
  const int center=cell==cells?cells/2:cell;
  for(int y=-fan;y<=fan;++y)for(int x=-fan;x<=fan;++x){
   if(center%width+x<0||center%width+x>=width)continue;
   const int next=center+y*width+x;
   if(next==cell||next<0||next>=cells)continue;
   const V candidate=point(next);
   const float leg=fan>1||cell==cells?distance(at,candidate):step*(x&&y?1.41421356f:1.f);
   if(leg<.00005f)continue;
   const float travel=current.cost+leg;
   if(travel>=cost[next]-.00001f)continue;
   const float left=std::max(0.f,distance(candidate,goal)-stop);
   if(travel+left>PursuitRouteLimit||!clear(at,candidate))continue;
   open.set(next,cell,travel);
   open.push({next,travel,travel+1.15f*left});
  }
 }
 if(finish<0)return false;
 if(distance(point(finish),goal)>stop)turns.push_back(last);
 // Keep the entire turn sequence. Re-centering a grid at each corner
 // can lose a narrow gap the first search already found.
 for(int end=finish;end!=origin;){
  turns.push_back(point(end));
  int start=parent[end];
  while(start!=origin&&clear(point(parent[start]),point(end)))start=parent[start];
  end=start;
 }
 return true;
}
bool levelTerrain()const{return location==WorldLocation::Forest||inDesert();}
bool planLocalRoute(const Enemy& e,V goal,float stop,std::vector<V>& turns,
                    const std::vector<const Enemy*>& blockers={},bool pursuit=false)const{
 if(outsideCircleBounds(goal-e.pos,LocalRouteRadius+stop+.1f))return false;
 std::vector<const Prop*> nearby;
 for(const auto& p:props)
  if(!outsideCircleBounds(p.pos-e.pos,LocalRouteRadius+.1f+e.radius()+propCollisionReach(p)))nearby.push_back(&p);
 // Resolve narrow gaps between a post and a bank at higher resolution
 // only if the normal local search could not reach an attack position.
 if(searchRoute(e,goal,stop,nearby,turns,.375f,24,600,blockers))return true;
 // A moving body is a temporary obstruction. Bound the retry and keep the
 // original route if there's no alternative around it.
 if(!blockers.empty())return searchRoute(e,goal,stop,nearby,turns,.125f,72,1000,blockers);
 if(planNarrowPass(e,goal,stop,turns))return true;
 if(pursuit&&stop>=enemyInfo(e.type).attackReach-.01f){
  // If the target is visible but the projectile grazes cover, try a short
  // sidestep before planning a much longer walk to melee range.
  if(enemyAbilityAvailable(e)){
   const auto& skill=enemyAbilityProfile(e.type);
   const float d=distance(e.pos,goal);
   if(d>stop+HeroBodyRadius&&d>=skill.minRange&&d<=skill.maxRange&&
      clearEnemySegment(e.pos,goal,0,&nearby)&&!canAimEnemyAbility(e,e.pos,goal)&&
      searchRoute(e,goal,skill.maxRange-.1f,nearby,turns,.5f,3,40,{},false,true))return true;
  }
  // A front strut leaves an attack arc narrower than the normal
  // lattice. Test the final bearing on the approach around the post,
  // using only the actual contact reach allowed for cornered targets.
  if(inRidge()&&ridge::nearBridgeLanding(goal,2.f)&&canReachHeroEdge(e)){
   const float reach=std::min(stop+HeroBodyRadius,blockedMeleeLimit(e.type))-.01f;
   if(searchRoute(e,goal,reach,nearby,turns,.25f,36,1500,{},true))return true;
  }
  if(canReachHeroEdge(e)&&levelTerrain()&&planRimRoute(e,goal,stop,turns))return true;
 }
 return searchRoute(e,goal,stop,nearby,turns,.0625f,144,inMarsh()||inRidge()?2800:9000);
}
bool planWideRoute(const Enemy& e,V goal,float stop,std::vector<V>& turns,bool fine=false,bool forAbility=false)const{
 // A detour can initially head away from the target. Cover both banks
 // without allocating a fine grid across an entire realm.
 const int extent=int(std::ceil((PursuitRouteLimit+distance(e.pos,goal)+stop)*.5f));
 std::vector<const Prop*> nearby;
 for(const auto& p:props)
  if(!outsideCircleBounds(p.pos-e.pos,extent+e.radius()+propCollisionReach(p)))nearby.push_back(&p);
 return searchRoute(e,goal,stop,nearby,turns,fine?.25f:.5f,extent*(fine?4:2),5000,{},true,forAbility);
}
// In the north of the caldera a target a few tiles away can be more
// than a full search away on foot. Route both legs via a real crossing.
V lavaCrossing(const Enemy& e,V goal)const{
 if(!inVolcano())return {};
 V bridge{};float best=2*PursuitRouteLimit;
 for(size_t i=0;i<VolcanoBridges.size();++i){
  const int river=VolcanoBridgeRivers[i];
  if((e.pos.x-lavaCenter(river,e.pos.y))*(goal.x-lavaCenter(river,goal.y))>=0)continue;
  const float y=VolcanoBridges[i].y;
  const V at{lavaCenter(river,y),y};
  const float cost=distance(e.pos,at)+distance(at,goal);
  if(cost<best&&enemyPositionClear(at,e.radius(),0)){best=cost;bridge=at;}
 }
 return bridge;
}
// A firing position must have room for the actor, a valid attack lane and
// enough distance for this particular ability. The cast itself still waits
// for sight, aim, recovery and cooldown in prepareEnemyAbility.
bool planAbilityRoute(const Enemy& e,V goal,std::vector<V>& turns)const{
 if(!enemyAbilityAvailable(e))return false;
 const auto& skill=enemyAbilityProfile(e.type);
 // At the last waypoint rounding can leave the feet a fraction outside
 // the planning margin. If the real cast is legal, wait here instead of
 // repeatedly planning a zero-length step to the same point.
 const float d=distance(e.pos,goal);
 if(d>=skill.minRange&&d<=skill.maxRange&&canAimEnemyAbility(e,e.pos,goal))return true;
 // A point with a clear melee ray may not have room for the projectile.
 // Keep searching past such a point, including when it is the start cell.
 // Leave room for rounding on the legal side of the threshold. On a
 // narrow bank even a tenth of a tile can eliminate every firing position.
 return planWideRoute(e,goal,skill.maxRange-.001f,turns,false,true);
}
// A broad creature can reach the hero's near edge from a tight corner
// without fitting at its usual windup distance from the centre. Never
// change the contact test, ranged attacks or the specialised bite/punch.
bool canReachHeroEdge(const Enemy& e)const{
 return !usesCinders(e)&&e.type!=MarshLeech&&e.type!=BellKeeper&&e.type!=MarshLight;
}
bool blockedMeleeApproach(const Enemy& e,float d,float reach)const{
 return canReachHeroEdge(e)&&d<blockedMeleeLimit(e.type)&&blockedAttackStep(e,d,reach);
}
bool blockedAttackStep(const Enemy& e,float d,float reach)const{
 // A direct step can graze an obstacle for a fraction of a turn even
 // when the planned route already reaches normal attack range. Finish
 // that approach rather than firing a premature swing on the tangent.
 if(!e.detour.turns.empty()&&distance(e.detour.turns.front(),player)<reach)return false;
 // Match constrainEnemy's separation from the trunk, including the small
 // contact margin which can keep the last waypoint just outside reach.
 const V closer=player+(e.pos-player)*((reach-.001f)/d);
 // Both ends can fit on opposite sides of a curved root even though
 // the last straight step between them would clip it.
 return !enemyPositionClear(closer,e.radius(),.002f)||!clearEnemySegment(e.pos,closer,e.radius());
}
// Round supports often form a chain of narrow, oblique gaps. Repeatedly
// subdividing the whole map still misses those gaps. Navigate the outside
// of the supports instead, testing every chord against the real footprints.
bool planRimRoute(const Enemy& e,V goal,float stop,std::vector<V>& turns)const{
 const float gap=distance(e.pos,goal);
 if(gap>LocalRouteRadius+stop)return false;
 const float radius=e.radius(),extent=LocalRouteRadius+.5f*gap;
 const V center=(e.pos+goal)*.5f;
 std::vector<const Prop*> nearby;
 for(const auto& prop:props)
  if(!outsideCircleBounds(prop.pos-center,extent+radius+propCollisionReach(prop)))nearby.push_back(&prop);
 // Check the whole chord with the same separation margin as the nodes.
 // Otherwise a legal pair of corners can lead into the correction zone
 // between two rocks, sending the pursuer back to the previous corner.
 constexpr float gapMargin=.0021f;
 const float clearance=radius+gapMargin;
 const RouteObstacles obstacles(*this,clearance,&nearby);
 auto fits=[&](V at){
  return !outsideCircleBounds(at-center,extent)&&enemyPositionClear(at,radius,gapMargin,&obstacles);
 };
 // A body already in contact must still be able to leave the support.
 const float initial=clearEnemySegment(e.pos,e.pos,clearance,&nearby,&obstacles)?clearance:radius;
 auto edge=[&](V a,V b){
  const bool first=a.x==e.pos.x&&a.y==e.pos.y;
  return clearEnemySegment(a,b,first?initial:clearance,&nearby,&obstacles);
 };
 struct Point {V pos;float cost=1e9f;int previous=-1;};
 std::vector<Point> nodes{{e.pos,0}};
 // Only use the existing contact allowance if the enemy cannot get any
 // closer. It must still be able to see the target and land the strike.
 auto finish=[&](V at){
  if(fits(at)&&clearEnemySegment(at,goal,0,&nearby)&&clearStrikeLane(e,at,goal))nodes.push_back({at});
 };
 const float reach=blockedMeleeLimit(e.type)-.0001f;
 for(int i=0;i<180;i++){
  const float angle=i*(AnimationPi/90.f);
  const V direction{std::cos(angle),std::sin(angle)};
  const V at=goal+direction*stop;
  finish(fits(at)?at:goal+direction*reach);
 }
 // At a map edge the only reachable arc can be smaller than one degree.
 // Include both ends of that arc, exactly on the legal line for the feet.
 for(float edgeAt:{MapWalkMin+radius,MapWalkMax-radius}){
  auto ends=[&](float offset,auto position){
   if(std::abs(offset)>=reach)return;
   const float span=std::sqrt(reach*reach-offset*offset);
   finish(position(span));finish(position(-span));
  };
  ends(goal.x-edgeAt,[&](float s){return V{edgeAt,goal.y+s};});
  ends(goal.y-edgeAt,[&](float s){return V{goal.x+s,edgeAt};});
 }
 // The reachable part of the hero's edge may occupy only a fraction of
 // a degree between two trunks. Intersect it with each expanded support
 // near the hero, including the separation used by constrainEnemy.
 std::vector<V> entries;
 const float contact=radius+.00216f,span=reach+contact;
 visitFootprints(goal,{span,span},true,[&](V at,float r){
  const float d=distance(at,goal),width=r+contact;
  if(d>=reach+width||d<=std::abs(reach-width))return false;
  const V axis=(at-goal)*(1.f/d);
  const float along=(d*d+reach*reach-width*width)/(2*d);
  const V mid=goal+axis*along;
  const V offset=V{-axis.y,axis.x}*std::sqrt(std::max(0.f,reach*reach-along*along));
  for(V end:{mid+offset,mid-offset}){
   const auto before=nodes.size();
   finish(end);
   if(nodes.size()==before)continue;
   // The final point can sit in a wedge (a palm against the oasis).
   // Approach along its tangent instead of cutting the last corner.
   const V radial=end-at,side=V{-radial.y,radial.x}*.2f;
   entries.push_back(end+side);entries.push_back(end-side);
  }
  return false;
 });
 const int destinations=int(nodes.size());
 if(destinations==1)return false;
 struct Rim {V center;float radius;};
 std::vector<Rim> rims;
 // Circumscribe the circle. An inscribed polygon cuts through the trunk
 // even when both ends of a leg are free.
 constexpr int sides=16;
 static const auto corners=[]{
  std::array<V,sides> result{};
  const float factor=1/std::cos(AnimationPi/sides);
  for(int i=0;i<sides;i++){
   const float angle=(i+.5f)*(2*AnimationPi/sides);
   result[i]=V{std::cos(angle),std::sin(angle)}*factor;
  }
  return result;
 }();
 auto add=[&](V p){if(fits(p))nodes.push_back({p});};
 for(V p:entries)add(p);
 const float body=radius+.003f;
 visitFootprints(center,{extent+body,extent+body},true,[&](V p,float r){
  const float width=r+body;
  if(outsideCircleBounds(p-center,extent+width))return false;
  for(V corner:corners)add(p+corner*width);
  for(auto other:rims){
   const V line=other.center-p;
   const float d=length(line),space=d-width-other.radius;
   if(space<=0||space>.25f)continue;
   const V normal=line*(1/d),side{-normal.y,normal.x};
   const V mid=p+normal*(width+space*.5f);
   for(float span:{-.35f,0.f,.35f})add(mid+side*span);
  }
  rims.push_back({p,width});
  return false;
 });
 // A one-tile grid connects open stretches between sets of supports.
 // Keep the irregular points in the same buckets. Only short links need
 // to be tested during the search, then straighten the verified route.
 for(int x=int(center.x-extent);x<=center.x+extent;x++)
  for(int y=int(center.y-extent);y<=center.y+extent;y++)add({float(x),float(y)});
 const int width=int(extent*2)+5;
 const V origin=center-V{extent+2,extent+2};
 auto bucket=[&](V at){return int(at.x-origin.x)+int(at.y-origin.y)*width;};
 std::vector<int> heads(width*width,-1),next(nodes.size());
 for(int i=1;i<int(nodes.size());i++){
  int& head=heads[bucket(nodes[i].pos)];next[i]=head;head=i;
 }
 struct Candidate {
  int index;float estimate,cost;
  bool operator<(const Candidate& other)const{return estimate>other.estimate;}
 };
 std::priority_queue<Candidate> queue;
 queue.push({0,0,0});
 while(!queue.empty()){
  const auto current=queue.top();queue.pop();
  int id=current.index;
  if(current.cost>nodes[id].cost)continue;
  if(id>0&&id<destinations){
   while(id>0){
    turns.push_back(nodes[id].pos);
    int prior=nodes[id].previous;
    while(prior>0&&edge(nodes[nodes[prior].previous].pos,nodes[id].pos))
     prior=nodes[prior].previous;
    id=prior;
   }
   return true;
  }
  const V from=nodes[id].pos;
  const int cell=bucket(from);
  for(int dx=-1;dx<=1;dx++)for(int dy=-1;dy<=1;dy++)
   for(int i=heads[cell+dx+dy*width];i!=-1;i=next[i]){
    auto& point=nodes[i];
    if(point.cost<=current.cost||outsideCircleBounds(point.pos-from,1.f))continue;
    const float total=current.cost+distance(from,point.pos);
    if(total>=point.cost||total>PursuitRouteLimit||!edge(from,point.pos))continue;
    point.cost=total;point.previous=id;
    const float left=std::max(0.f,distance(point.pos,goal)-reach);
    queue.push({i,total+left,total});
   }
 }
 return false;
}
bool planLavaDetour(const Enemy& e,V bridge,V goal,float stop,std::vector<V>& turns)const{
 std::vector<V> approach;
 if(!planWideRoute(e,bridge,0,approach))return false;
 Enemy across=e;across.pos=bridge;
 if(!planWideRoute(across,goal,stop,turns)&&!planAbilityRoute(across,goal,turns))return false;
 // Waypoints are consumed from the back.
 turns.insert(turns.end(),approach.begin(),approach.end());
 return true;
}
bool planPursuitRoute(const Enemy& e,V goal,float stop,std::vector<V>& turns)const{
 const V bridge=lavaCrossing(e,goal);
 // Crossing a meander can cost several tiles more than two straight
 // lines. Leave room for the approaches when choosing a split search.
 const float detourBudget=PursuitRouteLimit-2*VolcanoBridgeHalfDepth;
 const bool split=bridge.y>0&&distance(e.pos,bridge)+distance(bridge,goal)>detourBudget;
 if(split&&planLavaDetour(e,bridge,goal,stop,turns))return true;
 // On level ground, a route along the contours usually avoids both
 // the finest grid and the long-range search. Use the latter on banks
 // and bridges first, where navigating round objects alone is not enough.
 if(planLocalRoute(e,goal,stop,turns,{},true)||planWideRoute(e,goal,stop,turns))return true;
 if(bridge.y>0&&!split&&planLavaDetour(e,bridge,goal,stop,turns))return true;
 // A bank can isolate the hero even on the same side of the river.
 // An empty ability route means we can already fire from here. Let
 // approachEnemyAbility hold that spot until the cooldown expires.
 if(stop>=enemyInfo(e.type).attackReach-.01f&&planAbilityRoute(e,goal,turns))return !turns.empty();
 if(canReachHeroEdge(e)&&stop>=enemyInfo(e.type).attackReach-.01f&&
    (planWideRoute(e,goal,std::min(stop+HeroBodyRadius,blockedMeleeLimit(e.type))-.01f,turns)||
     (!levelTerrain()&&planRimRoute(e,goal,stop,turns))))return true;
 // A coarse cell can miss the only gap between palms at the oasis.
 // Get an unobstructed view first, then resolve the approach locally.
 return distance(e.pos,goal)>=EnemySightRange&&planWideRoute(e,goal,EnemySightRange-.25f,turns);
}
static float pursuitPathLength(const Enemy& e){
 float travel=0;
 V from=e.pos;
 for(auto it=e.detour.turns.rbegin();it!=e.detour.turns.rend();++it){
  travel+=distance(from,*it);from=*it;
 }
 return travel;
}
static float pursuitDistance(const Enemy& e,V goal){
 const auto& turns=e.detour.turns;
 return pursuitPathLength(e)+distance(turns.empty()?e.pos:turns.front(),goal);
}
float pursuitMemory(const Enemy& e)const{
 const float travel=pursuitPathLength(e);
 const float speed=enemySpeed(e.type);
 return std::max(std::clamp(7.5f/speed,2.f,4.5f),travel*1.15f/speed+1);
}

void rememberPursuitTarget(Enemy& e,V sighting)const{
 if(e.behavior!=EnemyBehavior::Chase){e.detour={};e.patrolBlocked=0;}
 e.behavior=EnemyBehavior::Chase;
 e.patrolGoal=sighting;e.patrolGoalActive=true;
 e.patrolWait=pursuitMemory(e);
 e.detour.queueDelay=0;
}
void noticeRangedHit(Enemy& e,V at,const V* contactPoint=nullptr)const{
 // A hit can reveal a shooter on the opposite bank even at short range.
 // Water, lava and gaps block walking, but they do not hide the shot.
 // Remember only this position. Attacks still need a clear approach.
 if(e.type==CopperOwl||dead()||inTower())return;
 const float range=distance(at,player);
 if(range<EnemySightRange&&clearEnemySegment(at,player,0))return;
 // A patrol can move its centre behind a trunk while a projectile hits
 // its exposed side. Check from the actual contact too. A shooter who
 // has since moved behind cover must still remain hidden.
 if(solidContact(at,player-at,0)<=1&&
    (!contactPoint||solidContact(*contactPoint,player-*contactPoint,0)<=1))return;
 rememberPursuitTarget(e,player);
 e.patrolWait=std::max(e.patrolWait,(range-EnemySightRange)/enemySpeed(e.type)+1.f);
}

static constexpr float BridgeMergeBack=1.15f;
// On a turn a crowd may push the centre of its last member just
// beyond the landing. Count its footprint while queuing. Visibility
// and the distance between neighbours still use the real sight range.
bool inBridgeQueue(const Enemy& e)const{
 return inRidge()&&ridge::bridge(e.pos)<=EnemySightRange+e.radius();
}
bool nearCrossing(const Enemy& e)const{
 return inBridgeQueue(e)&&ridge::bridge(e.patrolGoal)<=5.f;
}
// A group longer than sight range can otherwise turn back into oncoming
// traffic. Share advancing sightings or confirm an occupied position.
// This cannot start a chase, grant sight or let an enemy attack through cover.
void followBridgeTrail(Enemy& e)const{
 if(!e.patrolGoalActive||!nearCrossing(e))return;
 const V axis=normalized(ridge::BridgeB-ridge::BridgeA);
 const float along=ridge::dot(e.patrolGoal-e.pos,axis);
 if(std::abs(along)<.1f)return;
 const V forward=along>0?axis:axis*-1.f;
 for(const auto& b:enemies){
  if(!b.alive||b.id==e.id||b.owlOverhead()||b.behavior!=EnemyBehavior::Chase||!b.patrolGoalActive||b.patrolWait<=0)continue;
  const V gap=b.pos-e.pos;
  if(outsideCircleBounds(gap,EnemySightRange)||length(gap)>EnemySightRange)continue;
  if(ridge::bridge(b.patrolGoal)>5.f)continue;
  const V advance=b.patrolGoal-e.patrolGoal;
  if(ridge::dot(advance,forward)<.18f){
   // A stationary hero can hold a long pack at the posts. Only an
   // actual witness in view can confirm the same sighting. Keep the
   // route and the finite queue budget, even through a double turn.
   if(e.detour.queueDelay>=BridgeQueueBudget&&e.patrolWait<.5f&&length(advance)<.18f&&
      canSeePlayer(b)&&distance(player,e.patrolGoal)<.18f&&clearEnemySegment(e.pos,b.pos,0))
    e.patrolWait=pursuitMemory(e);
   continue;
  }
  // Without a direct view, only a scout ahead of our footprint can
  // relay a sighting. Those beside us may still hold an older one.
  // Alternating that hint with a direct sighting at a post can make
  // a pursuer drop and rebuild the same route every collision slice.
  if(ridge::dot(gap,forward)<e.radius()&&!canSeePlayer(b))continue;
  if(!clearEnemySegment(e.pos,b.pos,0))continue;
  e.patrolGoal=b.patrolGoal;
  e.detour.queueDelay=0;
  e.patrolWait=std::max(e.patrolWait,distance(e.pos,e.patrolGoal)*1.15f/enemySpeed(e.type)+1);
 }
}
// Signed distance to the bridge entrance along the deck or across its width.
static float bridgeEntryMargin(V target,V axis){
 return std::min(.6f+ridge::dot(target,axis),1.65f-std::abs(axis.x*target.y-axis.y*target.x));
}
// Leave turning room before the two posts. The closest pursuer with a
// clear approach goes first. Equal distances are resolved by stable ID.
bool bridgeApproach(const Enemy& e,V& entry,V heroTravel={},const V* approach=nullptr)const{
 if(!inRidge()||!ridge::nearBridgeLanding(e.pos,2))return false;
 const V forward=normalized(ridge::BridgeB-ridge::BridgeA);
 for(int side:{1,-1}){
  const V end=side==1?ridge::BridgeA:ridge::BridgeB,axis=forward*float(side);
  if(outsideCircleBounds(e.pos-end,EnemySightRange))continue;
  const V target=e.patrolGoal-end;
  if(bridgeEntryMargin(target-heroTravel*.5f,axis)<0)continue;
  constexpr float release=-.55f;
  const float along=ridge::dot(e.pos-end,axis);
  const V stage=end-axis*BridgeMergeBack;
  const float d=distance(e.pos,stage);
  auto merging=[&](V at){
   const V off=at-stage;
   return ridge::dot(off,axis)>-.05f&&std::abs(off.x*axis.y-off.y*axis.x)<.12f;
  };
  // A clear line between the posts need not be vacant. When a
  // follower keeps pressing straight into the rank in front, let
  // the queue open up until that rank has room to turn in the taper.
  if(e.patrolBlocked>.12f&&along>=-BridgeMergeBack&&ridge::dot(target,axis)>along+1){
   for(const auto& b:enemies){
    if(!b.alive||b.id==e.id||b.owlOverhead()||b.behavior!=EnemyBehavior::Chase)continue;
    const V gap=b.pos-e.pos;
    const float clearance=e.radius()+b.radius();
    if(ridge::dot(gap,axis)>.85f*clearance&&length(gap)<=clearance+.12f&&
       ridge::dot(b.patrolGoal-b.pos,axis)>1.f){
     entry=e.pos;
     return true;
    }
   }
  }
  // Neighbours yield to a body already in the merge lane. Give that
  // body its clear leg between the posts too, or it can wait for the
  // same neighbour when their shoulders are almost level. Clear a
  // stale detour even immediately past the release line. If the rail
  // still blocks the direct approach, keep aligning on the next step
  // too. Otherwise the same detour is planned and discarded every other
  // substep without the pursuer ever following it.
  if(along<-.005f&&ridge::dot(target,axis)>0&&
     (along<=release?merging(e.pos):!e.detour.turns.empty()||
      (approach&&!clearEnemySegment(e.pos,*approach,e.radius())))&&
     clearEnemySegment(e.pos,end,e.radius())){
   entry=end;
   return true;
  }
  // At the taper a third body can prevent two abreast from filing
  // onto the deck. A follower cannot push through a blocked leader.
  // Leave enough space for its turn before trying to take the lane.
  if(along>0&&ridge::bridgeDeck(e.pos)&&ridge::dot(target,axis)>along+1){
   for(const auto& b:enemies){
    if(!b.alive||b.id==e.id||b.owlOverhead()||b.behavior!=EnemyBehavior::Chase)continue;
    const V gap=b.pos-e.pos;
    const float ahead=ridge::dot(gap,axis),clearance=e.radius()+b.radius();
    if(ahead<=0||length(gap)>clearance+.10f||!ridge::bridgeDeck(b.pos)||
       ridge::dot(b.patrolGoal-b.pos,axis)<=1.f)continue;
    if(ahead>=.5f*clearance){
     // On the shoulder of a taper the only clear leg may point back
     // to the centre line. Don't pin the leader against the narrowing.
     if(b.patrolBlocked>0&&blockedGround(b.pos+axis*.5f,b.radius()-.0001f)){
      const V away=e.pos-axis*.20f+(axis*ahead-gap)*.55f;
      if(clearEnemySegment(e.pos,away,e.radius())){
       entry=away;
       return true;
      }
     }
     continue;
    }
    if(b.patrolBlocked<=0&&!blockedGround(e.pos+axis*.5f,e.radius()))continue;
    if(blockedGround(b.pos+axis*.5f,b.radius()-.0001f))continue;
    const V back=e.pos-axis*.20f+gap*.01f;
    if(clearEnemySegment(e.pos,back,e.radius())){
     entry=back;
     return true;
    }
   }
  }
  // A turn on the wide bank can leave a pursuer alongside the rail
  // where the shelf narrows. Regain the deck before following the rail.
  if(along>0&&ridge::bridgeDeck(e.pos)&&ridge::dot(target,axis)>along+1&&
     blockedGround(e.pos+axis*.5f,e.radius())){
   for(float lead:{.5f,.25f,0.f,-.25f}){
    const V lane=end+axis*(along+lead);
    if(clearEnemySegment(e.pos,lane,e.radius())){
     entry=lane;
     return true;
    }
   }
  }
  if(along>release)continue;
  // Aiming at a hero beside the rail can take the leader out of
  // the merge lane. Let it continue towards that side. A neighbour
  // pushing it away from the target still requires realignment.
  const V lateral{-axis.y,axis.x};
  const float offset=ridge::dot(e.pos-end,lateral);
  if(along>-BridgeMergeBack&&offset*ridge::dot(e.patrolGoal-e.pos,lateral)>0)continue;
  if(merging(e.pos)||!clearEnemySegment(e.pos,stage,e.radius()))return false;
  entry=stage;
  // Reserve room for a whole ibex and a small gap ahead of each follower.
  // Otherwise the outer two can repeatedly cross the yield line and push
  // the smaller leader back between them on every step.
  const float turningRoom=2.f*enemyInfo(SlateIbex).radius+.10f;
  if(d>=turningRoom+e.radius())return true;
  bool besidePatrol=false,crowded=false;
  for(const auto& b:enemies){
   if(!b.alive||b.id==e.id||b.owlOverhead())continue;
   if(distance(b.pos,e.pos)<b.radius()+e.radius()+.10f){
    crowded=true;
    if(b.behavior!=EnemyBehavior::Chase)besidePatrol=true;
   }
   if(b.behavior!=EnemyBehavior::Chase)continue;
   if(ridge::dot(b.pos-end,axis)>release){
    // Do not keep pushing the queue through the gate while the deck
    // ahead is stationary. A pause gives its leader room to turn in.
    if(e.patrolBlocked>.12f&&distance(e.pos,b.pos)<e.radius()+b.radius()+.10f&&
       ridge::dot(b.pos-e.pos,stage-e.pos)>0){
     entry=e.pos;
     return true;
    }
    continue;
   }
   const float ahead=distance(b.pos,stage);
   const bool first=ahead<d||(ahead==d&&b.id<e.id);
   if(merging(b.pos)||(first&&clearEnemySegment(b.pos,stage,b.radius()))){
    entry=e.pos;
    return true;
   }
  }
  // A patroller can nudge a pursuer sideways after it has passed the
  // merge point. Guide it ahead between the posts, never back to the
  // previous waypoint when the onward leg is already clear.
  // A leader squeezed by neighbours can also take a clear leg down
  // the entrance lane without first stepping sideways onto its centre.
  const float laneGap=along>=-BridgeMergeBack?std::abs(offset):d;
  if(((besidePatrol&&along>-BridgeMergeBack+.01f)||
      (crowded&&laneGap<e.radius()*.55f&&ridge::dot(target,axis)>0))&&
     clearEnemySegment(e.pos,end,e.radius()))entry=end;
  return true;
 }
 return false;
}
// A shared sighting can be far beyond the fine local grid. Walk the
// narrow deck in short legs so a coarse search cannot miss the posts.
V bridgeLeg(const Enemy& e)const{
 if(!nearCrossing(e)||distance(e.patrolGoal,e.pos)<EnemySightRange)return e.patrolGoal;
 const V a=ridge::BridgeA,b=ridge::BridgeB,axis=normalized(b-a);
 const bool fromA=ridge::dot(e.patrolGoal-e.pos,axis)>0;
 const V end=fromA?a:b,dir=fromA?axis:axis*-1.f;
 const float at=ridge::dot(e.pos-end,dir);
 if(ridge::dot(e.patrolGoal-end,dir)<0)return e.patrolGoal;
 if(at<-1.5f)return end-dir*BridgeMergeBack;
 if(at<distance(a,b)-3.f)return end+dir*(at+3.f);
 return e.patrolGoal;
}
bool reachedTurn(const Enemy& e,V at)const{
 const auto& turns=e.detour.turns;
 const float left=distance(at,turns.back());
 return left<.00005f||(left<.005f&&turns.size()>1&&
        clearEnemySegment(at,turns[turns.size()-2],e.radius()));
}
bool canRoundTurn(const Enemy& e,V at,bool passed=false)const{
 const auto& turns=e.detour.turns;
 return (passed||distance(at,turns.back())<enemySpeed(e.type)*.05f)&&
        clearEnemySegment(at,turns[turns.size()-2],e.radius()+.0021f);
}
bool onLastLeg(const Enemy& e)const{
 const auto n=e.detour.turns.size();
 return n==1||(n==2&&!onBridgeLane(e)&&(reachedTurn(e,e.pos)||canRoundTurn(e,e.pos)));
}
static constexpr float RouteRefresh=.65f,RouteRetry=.4f;
float searchGap(const Enemy& e)const{
 // The hero can disappear behind cover too tight for a larger body.
 // If even the body reduced by the search tolerance cannot fit here,
 // every approach within that tolerance is blocked. Let the front of
 // the pursuer reach the last sighting, just as on a steep bank.
 constexpr float gap=.25f;
 const float r=e.radius();
 if(r<=gap)return gap;
 return blockedGround(e.patrolGoal,r)||!enemyPositionClear(e.patrolGoal,r-gap,0)?r:gap;
}
V pursuitApproach(const Enemy& e,V from,V delta,float d,float stop,bool visible)const{
 // A ready moth between the dust patches only needs to reach the
 // inner patch. Do not skirt an obstacle further down the melee lane
 // if the direct flight to a valid casting position is already clear.
 if(e.type==EclipseMoth&&visible&&e.abilityCd<=ContactEpsilon&&
    e.attack<=ContactEpsilon&&enemyAbilityAvailable(e)){
  constexpr float nearRim=PollenPatches.front().ahead+PollenPatches.front().radius;
  constexpr float farRim=PollenPatches.back().ahead-PollenPatches.back().radius;
  if(d>=nearRim&&d<=farRim)return from+delta*((d-nearRim+.001f)/d);
 }
 return d>stop?from+delta*((d-stop)/d):from;
}
bool canLeaveLastTurn(const Enemy& e,V at,V target,V approach)const{
 // A retreat can put the old attack spot out of range. Keep it until
 // the direct approach fits, including a full stride at a bridge lip.
 const V last=e.detour.turns.front();
 const float speed=enemySpeed(e.type);
 // Leave the same room as at intermediate turns. A route tangent
 // to a pointed bank can strand the middle of the subsequent lunge.
 const float margin=inMarsh()?.0021f:0.f;
 const float clearance=e.radius()+(inRidge()&&ridge::bridgeDeck(at)?speed*.05f:margin);
 return distance(at,last)<speed*.18f&&distance(last,target)>normalAttackRange(e)&&
        clearEnemySegment(at,approach,clearance)&&clearStrikeLane(e,approach,target,margin);
}
V pursuitVelocity(Enemy& e,float dt,float attackRange,bool visible,V heroTravel,float hold=0)const{
 const V target=bridgeLeg(e),delta=target-e.pos;
 const float d=length(delta),speed=enemySpeed(e.type);
 if(dt<=0||d<.001f)return {};
 const bool intermediate=distance(target,e.patrolGoal)>.001f;
 // A last sighting across a gap may be close enough to shoot at but
 // impossible to stand on. First seek a clear angle at normal attack
 // range. Investigate the exact spot only once we can see it is empty.
 const bool investigate=!intermediate&&!visible&&d<=attackRange&&clearEnemySegment(e.pos,target,0);
 const float stop=intermediate?.15f:investigate?searchGap(e):attackRange-.001f;
 auto& route=e.detour;
 // Crossing into range can leave less than a millitile to the usual
 // goal. Do not plan a detour into the bank for that last sliver.
 const bool arrived=visible&&!intermediate&&d<attackRange;
 const V approach=arrived?e.pos:pursuitApproach(e,e.pos,delta,d,stop,visible&&!intermediate);
 V entry{};
 if(bridgeApproach(e,entry,visible?heroTravel:V{},&approach)){
  const float step=distance(entry,e.pos);
  if(step>.001f){
   route.turns.clear();
   const float pace=std::min(speed,step/dt);
   // A neighbour waiting to the side can veto the leader's alignment
   // or its clear step between the posts. Keep physical separation
   // in moveEnemies on those two legs.
   if(step<2*e.radius()+.1f||ridge::bridge(entry)==0.f)return normalized(entry-e.pos)*pace;
   return chaseVelocity(e,entry-e.pos,pace,dt,visible);
  }
  waitInQueue(e,dt,visible);
  return {};
 }
 // A shared sighting advances the short bridge target along with the
 // pursuer. At the exit, separation can also push the leader past a
 // waypoint while the next leg still grazes a post. Drop the detour
 // only when the direct approach fits all the way to attack range.
 if(!route.turns.empty()){
  const bool pastTurn=visible&&inRidge()&&ridge::bridgeDeck(e.pos)&&
                      ridge::dot(route.turns.back()-e.pos,delta)<0;
  if(((intermediate&&onBridgeLane(e))||(pastTurn&&clearStrikeLane(e,approach,target)))&&
     clearEnemySegment(e.pos,approach,e.radius()))route.turns.clear();
 }
 if(distance(route.target,target)>RouteRefresh||e.patrolBlocked>.18f)route.turns.clear();
 // Turning can immediately expose a shorter approach. Check it now
 // rather than spending a whole frame heading for the old attack spot.
 if(route.turns.size()==2&&onLastLeg(e))route.turns.pop_back();
 // A spot chosen only to get back into sight can now be behind the
 // pursuer or occupied by a neighbour. Plan the final approach instead.
 const float sight=EnemySightRange-.25f;
 if(visible&&!intermediate&&route.turns.size()==1){
  const V last=route.turns.back();
  if(distance(route.target,last)>=sight-.001f||canLeaveLastTurn(e,e.pos,target,approach))
   route.turns.clear();
 }
 // The first terminal waypoint may only be a vantage point. Let the
 // planner try to get closer once. Only reuse a confirmed stationary
 // result while the pursuer and the last sighting are still unchanged.
 auto noFurtherStep=[&](){
  // A melee enemy in recovery may already reach the hero's edge from
  // here. While both stand still, a blocked closer step needs no retry.
  const bool holding=hold>0&&heroTravel.x==0&&heroTravel.y==0;
  return !intermediate&&(!visible||holding)&&
         (route.turns.empty()||(route.turns.size()==1&&reachedTurn(e,e.pos)));
 };
 if(route.inspected){
  if(route.target.x==target.x&&route.target.y==target.y&&
     e.pos.x==route.progressFrom.x&&e.pos.y==route.progressFrom.y&&noFurtherStep())return {};
  route.inspected=false;
 }
 // Even the last few millimetres can decide whether the next leg
 // clears the corner. Keep this waypoint if turning now would force
 // a fresh route around the other side of the obstacle.
 while(!route.turns.empty()&&reachedTurn(e,e.pos))route.turns.pop_back();
 if(!route.turns.empty()&&!clearEnemySegment(e.pos,route.turns.back(),e.radius()))route.turns.clear();
 // A detour around just one neighbour can lead straight into the next.
 // Replan around the local group only when net progress actually stalls.
 if(route.progressTime<=0||distance(e.pos,route.progressFrom)>speed*.18f){
  route.progressFrom=e.pos;
  route.progressTime=.55f;
 }
 route.progressTime-=dt;
 if(route.progressTime<=0&&d>attackRange&&!onBridgeLane(e)){
  std::vector<const Enemy*> blockers;
  bool close=false;
  for(const auto& other:enemies)if(other.alive&&other.id!=e.id&&!other.owlOverhead()){
   if(outsideCircleBounds(other.pos-e.pos,e.radius()+other.radius()+1.6f))continue;
   const float gap=distance(e.pos,other.pos)-e.radius()-other.radius();
   if(gap<1.6f)blockers.push_back(&other);
   close|=gap<.4f;
  }
  std::vector<V> turns;
  if(close&&planLocalRoute(e,target,stop,turns,blockers)&&!turns.empty()){
   route.turns=std::move(turns);
   route.target=target;
   e.patrolBlocked=0;
   e.patrolWait=std::max(e.patrolWait,pursuitMemory(e));
  }
 }
 if(route.turns.empty()){
  // During recovery a melee attacker may already reach the hero's
  // near edge. Finish the dry part of that stride in moveEnemies
  // instead of planning a detour to an unnecessary closer position.
  const bool holdingBank=hold>0&&inMarsh()&&canReachHeroEdge(e)&&d>=attackRange&&
                         groundStepBlocked(e.pos,approach,e.radius());
  if(e.patrolBlocked<.08f&&(holdingBank||(clearEnemySegment(e.pos,approach,e.radius())&&
     (visible||clearEnemySegment(approach,target,0))&&clearStrikeLane(e,approach,target)))){
   // Follow the same arc used to predict the attack boundary.
   if(visible&&!intermediate&&(heroTravel.x!=0||heroTravel.y!=0)){
    const V first=delta-heroTravel;
    const float budget=speed*dt;
    V course=pursuitCourse(e.pos,first,heroTravel,budget);
    if(hold>0&&length(first)<=hold+budget+ImpactEdge){
     // On a sidestep the target can move along the holding circle
     // before it pulls away. Follow the curve in the ground plane,
     // then convert the required stride back to surface speed.
     const float flat=length(terrain_height::step(location,e.pos,normalized(course)*budget));
     const V follow=closingStride(delta,heroTravel,dt,dt,flat/dt,hold);
     const float travel=length(follow);
     if(travel<.000001f)return {};
     course=follow*(std::min(1.f,surfaceDistance(e.pos,e.pos+follow)/budget)/travel);
    }
    const float ratio=length(course);
    if(ratio>.001f&&(holdingBank||clearEnemySegment(e.pos,e.pos+course*budget,e.radius())))
     return chaseVelocity(e,course*(d/ratio),speed*ratio,dt,true);
   }
   return chaseVelocity(e,delta,speed,dt,visible);
  }
  e.patrolBlocked=0;
  route.target=target;
  // A distant shooter can stand in a gap narrower than the wide grid.
  // Walk the clear part up to sight range first. The fine search can then
  // spend its budget on the obstacles around the actual firing position.
  const V vantage=target-delta*(sight/d);
  if(!intermediate&&d>=EnemySightRange&&clearEnemySegment(e.pos,target,0)&&
     clearEnemySegment(e.pos,vantage,e.radius())){
   route.turns.push_back(vantage);
  }else{
   // Even a failed search belongs to the start of the stride. Looking
   // again at the end could start a detour before the gap opens.
   const V prior=target-heroTravel;
   if(visible&&!intermediate&&length(heroTravel)>0&&distance(e.pos,prior)>stop&&canSeePlayer(e,prior)){
    // At a closing corner the old spot can still permit a straight
    // approach. A one-leg route to that spot would run into the bank
    // even though the next target already needs a proper detour.
    const V old=pursuitApproach(e,e.pos,prior-e.pos,distance(e.pos,prior),stop,true);
    const bool closingCorner=inVolcano()&&clearEnemySegment(e.pos,old,e.radius())&&clearStrikeLane(e,old,prior);
    if(!closingCorner&&(e.type!=MarshLeech||!clearStrikeLane(e,e.pos,prior)))route.target=prior;
   }
   if(!planPursuitRoute(e,route.target,stop,route.turns)){
    route.unreachable=true;
    return {};
   }
  }
  // At a narrow corner the closest legal spot may be our current
  // position. No movement means no new pursuit time or progress timer.
  if(noFurtherStep()){
   route.inspected=true;
   route.progressFrom=e.pos;
   route.progressTime=0;
   return {};
  }
  e.patrolWait=std::max(e.patrolWait,pursuitMemory(e));
  if(route.turns.empty())return {};
 }
 // A neighbour can occupy the last few centimetres of an intermediate
 // turn. Within a single simulation step, take the next leg if the entire
 // body and separation margin fit. Keep the final attack point exact.
 if(route.turns.size()>1){
  const V turn=route.turns.back()-e.pos,next=route.turns[route.turns.size()-2];
  // Separation on the narrow deck can carry a pursuer past its turn.
  // Never send it back into the queue when the next leg is open ahead.
  const bool passed=inRidge()&&ridge::bridgeDeck(e.pos)&&ridge::dot(turn,delta)<0&&
                    ridge::dot(next-e.pos,delta)>0;
  if((passed||!onBridgeLane(e))&&canRoundTurn(e,e.pos,passed))route.turns.pop_back();
 }
 const V leg=route.turns.back()-e.pos;
 const float pace=length(leg)<speed*dt?std::min(speed,surfaceDistance(e.pos,route.turns.back())/dt):speed;
 return chaseVelocity(e,leg,pace,dt,visible);
}
