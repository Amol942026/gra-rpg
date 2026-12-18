#pragma once
// Included inside Game. Sight is a ray, walking needs room for the entire
// creature. Stop the route at a point from which the target can be attacked.
static constexpr float LocalRouteRadius=9.f;
static constexpr float PursuitRouteLimit=48.f;
bool searchRoute(const Enemy& e,V goal,float stop,const std::vector<const Prop*>& nearby,std::vector<V>& turns,
                 float step,int half,int budget,const std::vector<const Enemy*>& blockers={})const{
 const int width=half*2+1,cells=width*width,origin=cells/2;
 const float radius=e.radius();
 const RouteObstacles obstacles(*this,radius,&nearby);
 // Anchor the fine grid in the world. A few milliseconds' difference in
 // arrival time must not move the only passable lane between two obstacles.
 const V base=step>=.375f?e.pos:V{std::round(e.pos.x/step)*step,std::round(e.pos.y/step)*step};
 auto point=[&](int i){return i==origin?e.pos:base+V{float(i%width-half),float(i/width-half)}*step;};
 auto clear=[&](V a,V b){
  for(const auto* other:blockers)
   if(segmentCircle(a,b-a,other->pos,radius+other->radius())<=1)return false;
  if(a.x==e.pos.x&&a.y==e.pos.y){
   // A narrow tongue of water can fit between the first two path samples.
   const V stepStart=a+normalized(b-a)*std::min(length(b-a),enemySpeed(e.type)/120.f);
   if(blockedGround(stepStart,radius))return false;
  }
  return b.x>=MapWalkMin+radius&&b.y>=MapWalkMin+radius&&b.x<=MapWalkMax-radius&&b.y<=MapWalkMax-radius&&
         clearEnemySegment(a,b,radius,&nearby,&obstacles);
 };
 // Bounded A* starting at the actual feet, including diagonal edge checks.
 struct Node {
  int index;float cost,estimate;
  bool operator<(const Node& other)const{return estimate>other.estimate;}
 };
 std::priority_queue<Node> open;
 std::vector<float> cost(cells,1e9f);
 std::vector<int> parent(cells);
 cost[origin]=0;parent[origin]=origin;
 open.push({origin,0,distance(e.pos,goal)});
 // Shore and cliff tests sample the terrain along each edge. Bound the work
 // even when a large creature cannot fit anywhere near the target.
 for(int expanded=0;!open.empty()&&expanded<budget;){
  const auto current=open.top();open.pop();
  const int cell=current.index;
  if(current.cost>cost[cell])continue;
  ++expanded;
  const V at=point(cell);
  const float d=distance(at,goal);
  // The last fraction of a tile may end at the water's edge between cells.
  const V endPoint=d>stop?goal+(at-goal)*(stop/d):at;
  if(d<=stop+step&&(d<=stop||clear(at,endPoint))&&clearEnemySegment(endPoint,goal,0,&nearby)&&
     clearStrikeLane(e,endPoint,goal)){
   if(d>stop)turns.push_back(endPoint);
   // Keep the entire turn sequence. Re-centering a grid at each corner
   // can lose a narrow gap the first search already found.
   for(int end=cell;end!=origin;){
    turns.push_back(point(end));
    int start=parent[end];
    while(start!=origin&&clear(point(parent[start]),point(end)))start=parent[start];
    end=start;
   }
   return true;
  }
  for(int y=-1;y<=1;++y)for(int x=-1;x<=1;++x){
   if((!x&&!y)||cell%width+x<0||cell%width+x>=width)continue;
   const int next=cell+y*width+x;
   if(next<0||next>=cells)continue;
   const float travel=current.cost+step*(x&&y?1.41421356f:1.f);
   if(travel>=cost[next]-.00001f)continue;
   const V candidate=point(next);
   const float left=std::max(0.f,distance(candidate,goal)-stop);
   if(travel+left>PursuitRouteLimit||!clear(at,candidate))continue;
   parent[next]=cell;cost[next]=travel;
   open.push({next,travel,travel+1.15f*left});
  }
 }
 return false;
}
bool planLocalRoute(const Enemy& e,V goal,float stop,std::vector<V>& turns,const std::vector<const Enemy*>& blockers={})const{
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
 return searchRoute(e,goal,stop,nearby,turns,.0625f,144,inMarsh()||inRidge()?2800:9000);
}
bool planWideRoute(const Enemy& e,V goal,float stop,std::vector<V>& turns)const{
 // A detour can initially head away from the target. Cover both banks
 // without allocating a fine grid across an entire realm.
 const int extent=int(std::ceil((PursuitRouteLimit+distance(e.pos,goal)+stop)*.5f));
 std::vector<const Prop*> nearby;
 for(const auto& p:props)
  if(!outsideCircleBounds(p.pos-e.pos,extent+e.radius()+propCollisionReach(p)))nearby.push_back(&p);
 return searchRoute(e,goal,stop,nearby,turns,.5f,extent*2,5000);
}
float pursuitMemory(const Enemy& e)const{
 float travel=0;
 V from=e.pos;
 for(auto it=e.detour.turns.rbegin();it!=e.detour.turns.rend();++it){
  travel+=distance(from,*it);from=*it;
 }
 const float speed=enemySpeed(e.type);
 return std::max(std::clamp(7.5f/speed,2.f,4.5f),travel*1.15f/speed+1);
}

static constexpr float BridgeMergeBack=1.15f;
bool nearCrossing(const Enemy& e)const{
 return inRidge()&&ridge::bridge(e.pos)<=EnemySightRange&&ridge::bridge(e.patrolGoal)<=5.f;
}
// A group longer than sight range can otherwise turn back into oncoming
// traffic. Share only an advancing last sighting with a visible neighbour.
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
  if(ridge::dot(b.patrolGoal-e.patrolGoal,forward)<.18f||ridge::bridge(b.patrolGoal)>5.f)continue;
  if(!clearEnemySegment(e.pos,b.pos,0))continue;
  e.patrolGoal=b.patrolGoal;
  e.detour.queueDelay=0;
  e.patrolWait=std::max(e.patrolWait,distance(e.pos,e.patrolGoal)*1.15f/enemySpeed(e.type)+1);
 }
}
// Leave turning room before the two posts. The closest pursuer with a
// clear approach goes first. Equal distances are resolved by stable ID.
bool bridgeApproach(const Enemy& e,V& entry)const{
 if(!inRidge()||!ridge::nearBridgeLanding(e.pos,2))return false;
 const V forward=normalized(ridge::BridgeB-ridge::BridgeA);
 for(int side:{1,-1}){
  const V end=side==1?ridge::BridgeA:ridge::BridgeB,axis=forward*float(side);
  if(outsideCircleBounds(e.pos-end,EnemySightRange))continue;
  const V target=e.patrolGoal-end;
  if(ridge::dot(target,axis)<-.6f||std::abs(axis.x*target.y-axis.y*target.x)>1.65f)continue;
  constexpr float release=-.55f;
  if(ridge::dot(e.pos-end,axis)>release)continue;
  const V stage=end-axis*BridgeMergeBack;
  const float d=distance(e.pos,stage);
  auto merging=[&](V at){
   const V off=at-stage;
   return ridge::dot(off,axis)>-.05f&&std::abs(off.x*axis.y-off.y*axis.x)<.12f;
  };
  if(merging(e.pos)||!clearEnemySegment(e.pos,stage,e.radius()))return false;
  entry=stage;
  if(d>=1.12f+e.radius())return true;
  for(const auto& b:enemies){
   if(!b.alive||b.id==e.id||b.owlOverhead()||b.behavior!=EnemyBehavior::Chase)continue;
   if(ridge::dot(b.pos-end,axis)>release)continue;
   const float ahead=distance(b.pos,stage);
   const bool first=ahead<d||(ahead==d&&b.id<e.id);
   if(merging(b.pos)||(first&&clearEnemySegment(b.pos,stage,b.radius()))){
    entry=e.pos;
    break;
   }
  }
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
V pursuitVelocity(Enemy& e,float dt,float attackRange,bool visible)const{
 const V target=bridgeLeg(e),delta=target-e.pos;
 const float d=length(delta),speed=enemySpeed(e.type);
 if(dt<=0||d<.001f)return {};
 // After loading, the last sighting may be on a bank too narrow to stand on.
 // Seek a clear vantage point, then investigate closer if the hero has left.
 const bool intermediate=distance(target,e.patrolGoal)>.001f;
 const float stop=intermediate?.15f:(visible||d>attackRange?attackRange-.001f:.25f);
 auto& route=e.detour;
 V entry{};
 if(bridgeApproach(e,entry)){
  const float step=distance(entry,e.pos);
  if(step>.001f){
   route.turns.clear();
   return chaseVelocity(e,entry-e.pos,std::min(speed,step/dt),dt,visible);
  }
  waitInQueue(e,dt,visible);
  return {};
 }
 const V approach=e.pos+delta*(std::max(0.f,d-stop)/d);
 if(distance(route.target,target)>.65f||e.patrolBlocked>.18f)route.turns.clear();
 while(!route.turns.empty()&&distance(e.pos,route.turns.back())<.005f)route.turns.pop_back();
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
  if(e.patrolBlocked<.08f&&clearEnemySegment(e.pos,approach,e.radius())&&
     (visible||clearEnemySegment(approach,target,0))&&clearStrikeLane(e,approach,target))
   return chaseVelocity(e,delta,speed,dt,visible);
  e.patrolBlocked=0;
  route.target=target;
  if(!planLocalRoute(e,target,stop,route.turns)&&!planWideRoute(e,target,stop,route.turns)){
   route.unreachable=true;
   return {};
  }
  e.patrolWait=std::max(e.patrolWait,pursuitMemory(e));
  if(route.turns.empty())return {};
 }
 const V leg=route.turns.back()-e.pos;
 return chaseVelocity(e,leg,std::min(speed,length(leg)/dt),dt,visible);
}
