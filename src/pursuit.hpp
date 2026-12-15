#pragma once
// Included inside Game. Sight is a ray, walking needs room for the entire
// creature. Stop the route at a point from which the target can be attacked.
static constexpr float LocalRouteRadius=9.f;
static constexpr float PursuitRouteLimit=48.f;
bool searchRoute(const Enemy& e,V goal,float stop,const std::vector<const Prop*>& nearby,std::vector<V>& turns,
                 float step,int half,int budget,const Enemy* blocker=nullptr)const{
 const int width=half*2+1,cells=width*width,origin=cells/2;
 const float radius=e.radius();
 // Anchor the fine grid in the world. A few milliseconds' difference in
 // arrival time must not move the only passable lane between two obstacles.
 const V base=step>=.375f?e.pos:V{std::round(e.pos.x/step)*step,std::round(e.pos.y/step)*step};
 auto point=[&](int i){return i==origin?e.pos:base+V{float(i%width-half),float(i/width-half)}*step;};
 auto clear=[&](V a,V b){
  if(blocker&&segmentCircle(a,b-a,blocker->pos,radius+blocker->radius())<=1)return false;
  if(a.x==e.pos.x&&a.y==e.pos.y){
   // A narrow tongue of water can fit between the first two path samples.
   const V stepStart=a+normalized(b-a)*std::min(length(b-a),enemySpeed(e.type)/120.f);
   if(blockedGround(stepStart,radius))return false;
  }
  return b.x>=MapWalkMin+radius&&b.y>=MapWalkMin+radius&&b.x<=MapWalkMax-radius&&b.y<=MapWalkMax-radius&&
         clearEnemySegment(a,b,radius,&nearby);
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
  if(d<=stop+step&&(d<=stop||clear(at,endPoint))&&clearEnemySegment(endPoint,goal,0,&nearby)){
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
bool planLocalRoute(const Enemy& e,V goal,float stop,std::vector<V>& turns,const Enemy* blocker=nullptr)const{
 if(outsideCircleBounds(goal-e.pos,LocalRouteRadius+stop+.1f))return false;
 std::vector<const Prop*> nearby;
 for(const auto& p:props)
  if(!outsideCircleBounds(p.pos-e.pos,LocalRouteRadius+.1f+e.radius()+propCollisionReach(p)))nearby.push_back(&p);
 // Resolve narrow gaps between a post and a bank at higher resolution
 // only if the normal local search could not reach an attack position.
 if(searchRoute(e,goal,stop,nearby,turns,.375f,24,600,blocker))return true;
 // A moving body is a temporary obstruction. Bound the retry and keep the
 // original route if there's no alternative around it.
 if(blocker)return searchRoute(e,goal,stop,nearby,turns,.125f,72,1000,blocker);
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

V pursuitVelocity(Enemy& e,float dt,float attackRange,bool visible)const{
 const V delta=e.patrolGoal-e.pos;
 const float d=length(delta),speed=enemySpeed(e.type);
 if(dt<=0||d<.001f)return {};
 // After loading, the last sighting may be on a bank too narrow to stand on.
 // Seek a clear vantage point, then investigate closer if the hero has left.
 const float stop=visible||d>attackRange?attackRange-.001f:.25f;
 auto& route=e.detour;
 const V approach=e.pos+delta*(std::max(0.f,d-stop)/d);
 if(distance(route.target,e.patrolGoal)>.65f||e.patrolBlocked>.18f)route.turns.clear();
 while(!route.turns.empty()&&distance(e.pos,route.turns.back())<.005f)route.turns.pop_back();
 if(!route.turns.empty()&&!clearEnemySegment(e.pos,route.turns.back(),e.radius()))route.turns.clear();
 // Two pursuers can keep sidestepping at the same corner. Net displacement
 // catches this even when each individual step clears the blocked timer.
 if(route.progressTime<=0||distance(e.pos,route.progressFrom)>speed*.18f){
  route.progressFrom=e.pos;
  route.progressTime=.55f;
 }
 route.progressTime-=dt;
 if(route.progressTime<=0&&d>attackRange){
  const Enemy* blocker=nullptr;
  float gap=.35f;
  for(const auto& other:enemies)if(other.alive&&other.id!=e.id&&!other.owlOverhead()){
   const float space=distance(e.pos,other.pos)-e.radius()-other.radius();
   if(space<gap){blocker=&other;gap=space;}
  }
  std::vector<V> turns;
  if(blocker&&planLocalRoute(e,e.patrolGoal,stop,turns,blocker)&&!turns.empty()){
   route.turns=std::move(turns);
   route.target=e.patrolGoal;
   e.patrolBlocked=0;
   e.patrolWait=std::max(e.patrolWait,pursuitMemory(e));
  }
 }
 if(route.turns.empty()){
  if(e.patrolBlocked<.08f&&clearEnemySegment(e.pos,approach,e.radius())&&
     (visible||clearEnemySegment(approach,e.patrolGoal,0)))
   return chaseDirection(e,delta)*speed;
  e.patrolBlocked=0;
  route.target=e.patrolGoal;
  if(!planLocalRoute(e,e.patrolGoal,stop,route.turns)&&!planWideRoute(e,e.patrolGoal,stop,route.turns)){
   route.unreachable=true;
   return {};
  }
  e.patrolWait=std::max(e.patrolWait,pursuitMemory(e));
  if(route.turns.empty())return {};
 }
 const V leg=route.turns.back()-e.pos;
 return chaseDirection(e,leg)*std::min(speed,length(leg)/dt);
}
