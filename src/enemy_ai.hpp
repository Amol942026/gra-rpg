// Included inside Game. Patrol choices have a separate deterministic sequence,
// so wandering never changes the random loot awarded for a kill.
// One broad phase per route, shared by all the little edges expanded by A*
// and by the return-to-patrol search. Longer sight rays and path smoothing
// still use the full list. The index never outlives the search that built it.
struct RouteObstacles {
 static constexpr float MaxAxis=1.001f;
 CollisionGrid<MapSize> grid;
 std::vector<const Prop*> items;
 RouteObstacles(const Game& g,float radius,const std::vector<const Prop*>* nearby=nullptr)
     :grid(int(nearby?nearby->size():g.props.size())*3){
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
bool clearEnemySegment(V from,V to,float padding,const std::vector<const Prop*>* nearby=nullptr,
                       const RouteObstacles* obstacles=nullptr)const{
 V delta=to-from;
 if(shrineContact(from,delta,padding)<=1)return false;
 if(inRidge()||inMarsh()||(inVolcano()&&possibleLava(from.x,to.x,padding))){
  const float spacing=padding>0?.09f:(inVolcano()?.35f:.45f);
  const int steps=std::max(1,int(std::ceil(length(delta)/spacing)));
  for(int i=0;i<=steps;i++)if(blockedGround(from+delta*(float(i)/steps),padding))return false;
 }
 if(inDesert()&&segmentCircle(from,delta,DesertOasis,2.45f+padding)<=1)return false;
 if(hasFountains())for(V f:fountains())if(segmentCircle(from,delta,f,FountainRadius+padding)<=1)return false;
 for(const auto& c:chests)if(c.location==location&&segmentCircle(from,delta,c.pos,ChestRadius+padding)<=1)return false;
 const V middle=from+delta*.5f;
 const V half{std::abs(delta.x)*.5f+padding+.001f,std::abs(delta.y)*.5f+padding+.001f};
 auto blocks=[&](const Prop& p){
  if(p.type==RidgeRefuge&&inRidge())return false;
  const float r=propCollisionReach(p);
  if(std::abs(middle.x-p.pos.x)>half.x+r||std::abs(middle.y-p.pos.y)>half.y+r)return false;
  return anyPropContact(p,[&](V center,float r){return segmentCircle(from,delta,center,r+padding)<=1;});
 };
 if(obstacles&&std::abs(delta.x)<=RouteObstacles::MaxAxis&&std::abs(delta.y)<=RouteObstacles::MaxAxis)
  return !obstacles->any(from,blocks);
 if(nearby){for(const auto* p:*nearby)if(blocks(*p))return false;}
 else for(const auto& p:props)if(blocks(p))return false;
 return true;
}
bool canSeePlayer(const Enemy& e)const{
 return e.alive&&!dead()&&distance(e.pos,player)<EnemySightRange&&clearEnemySegment(e.pos,player,0);
}
bool usesCinders(const Enemy& e)const{
 return (inVolcano()||testSummon(e.id))&&volcanoRanged(e.type);
}
// Sight can graze an obstacle. A blow needs the same clearance as the hero's
// strike, and a projectile needs room for its whole radius.
bool clearStrikeLane(const Enemy& e,V from,V target)const{
 if(usesCinders(e))return solidContact(from,target-from,CinderRadius)>1;
 return solidContact(target,from-target,MeleeCoverPadding)>1;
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
 for(const auto& prop:props)if((prop.type!=RidgeRefuge||!inRidge())&&propBlocks(prop,p,radius+clearance))return false;
 return true;
}
// Check the active field when it becomes playable. An old patrol anchor can
// now be inside a chest even if its owner is currently on the other side.
void ensureEnemyFooting(){
 if(inTower())return;
 ensureShrineLanes();
 for(auto& e:enemies)if(e.alive){
  auto clear=[&](V at){return enemyPositionClear(at,e.radius(),0);};
  repairFooting(e.home,clear);
  if(!e.owlOverhead()&&repairFooting(e.pos,clear))e.patrolGoalActive=false;
  // A saved patrol leg can cross a new base even if both endpoints are safe.
  if(e.patrolGoalActive&&(e.behavior==EnemyBehavior::Patrol||e.behavior==EnemyBehavior::Return)&&
     shrineContact(e.pos,e.patrolGoal-e.pos,e.radius())<=1){
   e.patrolGoalActive=false;
   e.patrolBlocked=0;
  }
 }
}
// A queue needs time to drain. Only preserve the last sighting while an
// actual pursuer is in the way, and never extend a lost trail indefinitely.
void waitInQueue(Enemy& e,float dt,bool visible)const{
 // At the single-file crossing a full pack can wait through several
 // volleys and charge recoveries. Leaving the last-seen area still ends it.
 const float allowance=inRidge()&&ridge::bridge(e.pos)<=EnemySightRange?20.f:4.f;
 if(visible||e.detour.queueDelay>=allowance)return;
 e.patrolWait+=dt;
 e.detour.queueDelay+=dt;
}
bool onBridgeLane(const Enemy& e)const{
 if(!inRidge())return false;
 if(ridge::bridgeDeck(e.pos)||ridge::bridge(e.pos)<.58f)return true;
 return ridge::nearBridgeLanding(e.pos,2)&&ridge::bridge(e.patrolGoal)<ridge::bridge(e.pos);
}
V chaseVelocity(Enemy& enemy,V aim,float speed,float dt,bool visible)const{
 const float remaining=length(aim);
 if(remaining<=.00001f)return {};
 const V forward=aim*(1.f/remaining),side{-forward.y,forward.x};
 float nearest=remaining,offset=0;
 const Enemy* blocker=nullptr;
 bool contact=false;
 for(const auto& other:enemies){
  if(!other.alive||other.id==enemy.id||other.owlOverhead())continue;
  const V delta=other.pos-enemy.pos;
  const float clearance=enemy.radius()+other.radius();
  if(outsideCircleBounds(delta,clearance+.75f))continue;
  if(other.behavior==EnemyBehavior::Chase&&!outsideCircleBounds(delta,clearance+.25f))contact=true;
  const float ahead=ridge::dot(delta,forward),lateral=ridge::dot(delta,side);
  if(ahead<=.02f||ahead>=nearest||std::abs(lateral)>=clearance*.88f)continue;
  nearest=ahead;offset=lateral;blocker=&other;
 }
 V direction=forward;
 const bool lane=onBridgeLane(enemy);
 if(blocker&&!lane){
  // Pass on the open side instead of pushing the first attacker into the hero.
  const float sign=std::abs(offset)>.035f?(offset>0?-1.f:1.f):(hash(enemy.id,blocker->id)&1?1.f:-1.f);
  for(float turn:{sign,-sign}){
   const V bypass=normalized(forward*.46f+side*turn);
   if(enemyPositionClear(enemy.pos+bypass*.20f,enemy.radius())){direction=bypass;break;}
  }
 }
 if(!contact)return direction*speed;
 // Let the front rank spread out using normal combat separation as soon
 // as it clears the uprights. Otherwise it seals the exit behind itself.
 if(!lane&&visible&&inRidge()&&ridge::nearBridgeLanding(enemy.pos,2)&&ridge::bridge(enemy.pos)>1.3f)
  return direction*speed;
 // Keep the tangential step around a crowd. On the centre line of the
 // bridge brake instead, so a follower cannot slide alongside the leader.
 const bool singleFile=lane&&ridge::bridge(enemy.pos)<.58f;
 V move=direction*(speed*dt);
 bool queued=false;
 for(const auto& other:enemies){
  if(!other.alive||other.id==enemy.id||other.owlOverhead()||other.behavior!=EnemyBehavior::Chase)continue;
  const V gap=other.pos-enemy.pos;
  const float clearance=enemy.radius()+other.radius();
  if(outsideCircleBounds(gap,clearance+.25f))continue;
  const float d=length(gap);
  if(d<.0001f||d>clearance+.25f)continue;
  const V normal=gap*(1.f/d);
  if(ridge::dot(normal,forward)>.1f)queued=true;
  const float into=ridge::dot(move,normal);
  const float room=std::max(0.f,d-clearance-.015f);
  if(into>room)move=singleFile?move*(room/into):move-normal*(into-room);
 }
 if(queued)waitInQueue(enemy,dt,visible);
 return move*(1.f/dt);
}
#include "pursuit.hpp"
// Direct return is cheap. A blocked return uses a small map-grid search, only
// when selecting the next waypoint, with clearance for the creature's body.
bool homeWaypoint(const Enemy& e,V& goal)const{
 const float radius=e.radius();
 if(enemyPositionClear(e.home,radius,0)&&clearEnemySegment(e.pos,e.home,radius)){goal=e.home;return true;}
 if(distance(e.pos,e.home)<=EnemySightRange){
  std::vector<V> turns;
  if(planLocalRoute(e,e.home,.25f,turns)&&!turns.empty()){goal=turns.back();return true;}
  if(distance(e.pos,e.home)<=PatrolRadius)return false;
 }
 constexpr int Cells=MapSize*MapSize;
 const RouteObstacles obstacles(*this,radius);
 auto clearStep=[&](V a,V b){return clearEnemySegment(a,b,radius,nullptr,&obstacles);};
 std::array<int,Cells> parents,queue;parents.fill(-2);
 std::array<signed char,Cells> usable;usable.fill(-1);
 auto position=[](int cell){return V{float(cell%MapSize),float(cell/MapSize)};};
 auto clear=[&](int cell){if(usable[cell]<0)usable[cell]=enemyPositionClear(position(cell),radius,.003f,&obstacles);return usable[cell]!=0;};
 int start=-1;float nearest=1e9f;int cx=int(std::round(e.pos.x)),cy=int(std::round(e.pos.y));
 for(int y=std::max(1,cy-2);y<=std::min(MapSize-2,cy+2);y++)for(int x=std::max(1,cx-2);x<=std::min(MapSize-2,cx+2);x++){
  int cell=y*MapSize+x;float d=distance(e.pos,position(cell));
  if(d<nearest&&clear(cell)&&clearStep(e.pos,position(cell))){nearest=d;start=cell;}
 }
 if(start<0)return false;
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
V patrolVelocity(Enemy& e,float dt){
 if(dt<=0)return {};
 if(e.behavior==EnemyBehavior::Chase){e.behavior=EnemyBehavior::Return;e.patrolGoalActive=false;e.patrolWait=e.patrolBlocked=0;e.detour.turns.clear();}
 if(distance(e.pos,e.home)>PatrolRadius+.1f&&e.behavior!=EnemyBehavior::Return){e.behavior=EnemyBehavior::Return;e.patrolGoalActive=false;e.patrolWait=0;}
 const bool returning=e.behavior==EnemyBehavior::Return;
 if(returning&&distance(e.pos,e.home)<.3f){e.behavior=EnemyBehavior::Idle;e.patrolGoalActive=false;e.patrolWait=patrolPause(e);return {};}
 if(e.patrolGoalActive&&distance(e.pos,e.patrolGoal)<(returning?.005f:.1f)){
  e.patrolGoalActive=false;
  if(!returning){e.behavior=EnemyBehavior::Idle;e.patrolWait=patrolPause(e);return {};}
 }
 if(!e.patrolGoalActive){
  if(e.patrolWait>0){e.patrolWait=std::max(0.f,e.patrolWait-dt);return {};}
  if(returning){
   if(!homeWaypoint(e,e.patrolGoal)){
    if(distance(e.pos,e.home)<=PatrolRadius)e.behavior=EnemyBehavior::Idle;
    e.patrolWait=.5f;return {};
   }
   e.patrolGoalActive=true;
  }
  else if(!choosePatrolGoal(e))return {};
 }
 V delta=e.patrolGoal-e.pos;float speed=enemySpeed(e.type)*(returning?1.f:PatrolSpeedFactor);
 return normalized(delta)*std::min(speed,length(delta)/dt);
}

