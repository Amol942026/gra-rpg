// Included in Game. A single sweep uses the resolved strides of all targets.
// An earlier hit may remove an obstacle for another projectile in the same step.
enum class ProjectileSet { Both, Bow, Spells };
struct ProjectileHit {
 float elapsed;
 size_t index;
 Enemy* target; // null for a wall or the end of a spell's range
 V position;
 bool arrow;
 bool operator<(const ProjectileHit& other)const{
  if(elapsed!=other.elapsed)return elapsed<other.elapsed;
  if(arrow!=other.arrow)return arrow;
  if(index!=other.index)return index<other.index;
  return (target?target->id:-1)<(other.target?other.target->id:-1);
 }
};
// A target crossing the edge of the ray later can already have its centre
// behind the tip. Only disregard an overlap present at launch, until the
// bodies separate or a faster charging enemy actually catches the shot.
template<class Shot>
float forwardContact(Shot& shot,const Enemy& enemy,const ShotStep& path,float t,float radius,bool launch)const{
 auto& clearing=shot.clearing;
 if(clearing.empty()&&(!launch||t!=0))return t;
 auto found=std::find(clearing.begin(),clearing.end(),enemy.id);
 if(found==clearing.end()&&(!launch||t!=0))return t;
 const V from=shot.pos-targetStart(enemy,path.targets)+shot.flight.offset;
 if(t!=0||!leavingBody(from,shot.velocity,radius)){
  if(found!=clearing.end())clearing.erase(found);
  return t;
 }
 const V stride=path.delta-attackTravel(enemy,path.span,path.targets);
 const V end=from+stride;
 const float after=end.x*shot.velocity.x+end.y*shot.velocity.y;
 if(after<=0){
  const float before=from.x*shot.velocity.x+from.y*shot.velocity.y;
  const float pass=before/(before-after);
  if(found!=clearing.end())clearing.erase(found);
  return length(from+stride*pass)<=radius+ImpactEdge?pass:2;
 }
 if(found==clearing.end())clearing.push_back(enemy.id);
 return 2;
}
void traceArrows(float dt,TargetStep targets,std::vector<ProjectileHit>& hits){
 for(size_t i=0;i<arrows.size();++i){
  auto& shot=arrows[i];
  const auto path=shotStep(shot,dt,targets);
  const float block=projectileObstruction(shot.pos,shot.velocity,.06f,path.last,shot.flight.offset,path.seconds);
  if(!inTower())for(auto& enemy:enemies)if(enemy.alive){
   const float t=forwardContact(shot,enemy,path,arrowContact(shot,path,enemy),enemy.radius()+ArrowContactRadius,shot.travelled==0);
   if(t<=1&&t<block)hits.push_back({t*path.span,i,&enemy,shot.pos+(shot.flight.offset+path.delta*t),true});
  }
  shot.flight.advanceTime(shot.pos,shot.remaining,shot.velocity,path.speed,path.seconds);
  shot.travelled+=path.travel;
  if(block<=1||path.last)shot.remaining=0;
 }
}
void traceFireballs(float dt,TargetStep targets,std::vector<ProjectileHit>& hits){
 for(size_t i=0;i<fireballs.size();++i){
  auto& ball=fireballs[i];
  const auto path=shotStep(ball,dt,targets);
  float stop=projectileObstruction(ball.pos,ball.velocity,SpellContactRadius,path.last,ball.flight.offset,path.seconds);
  if(path.last)stop=std::min(stop,1.f);
  // Keep the wall/range hit and all possible contacts until we know
  // which creature is still alive at the time this spell gets there.
  if(stop<=1)hits.push_back({stop*path.span,i,nullptr,ball.pos+(ball.flight.offset+path.delta*stop),false});
  for(auto& e:enemies)if(e.alive&&!e.highOwl()){
   const V offset=ball.pos-targetStart(e,targets);
   const float radius=e.radius()+SpellContactRadius;
   const V stride=attackTravel(e,path.span,targets);
   const float hit=playerShotContact(ball,path,e,offset,stride,radius,SpellContactRadius);
   const float t=forwardContact(ball,e,path,hit,radius,ball.age==0);
   if(t<=1&&t<stop)hits.push_back({t*path.span,i,&e,ball.pos+(ball.flight.offset+path.delta*t),false});
  }
  ball.age+=dt;
  // A range or terrain hit is consumed in order, just like a creature hit.
  if(stop>1)ball.flight.advanceTime(ball.pos,ball.remaining,ball.velocity,path.speed,path.seconds);
  else ball.pos=ball.pos+(ball.flight.offset+path.delta);
 }
}
template<class EndOfStep>
void updateProjectiles(float dt,const CombatStep* combat,EndOfStep finish,ProjectileSet which=ProjectileSet::Both){
 if(arrows.empty()&&fireballs.empty()){finish();return;}
 const auto targets=combat?combat->targets:TargetStep{};
 std::vector<ProjectileHit> hits;
 if(which!=ProjectileSet::Spells)traceArrows(dt,targets,hits);
 if(which!=ProjectileSet::Bow)traceFireballs(dt,targets,hits);
 std::sort(hits.begin(),hits.end());
 // combatWindow ends at the next rain pulse or blade contact. Preserve
 // their priority on a tie, after any missiles that already arrived.
 bool finished=false;
 for(const auto& hitInfo:hits){
  if(!finished&&hitInfo.elapsed+.00001f>=dt){finish();finished=true;}
  if(hitInfo.target&&!hitInfo.target->alive)continue;
  const ImpactTime when{combat,hitInfo.elapsed};
  if(hitInfo.arrow){
   auto& shot=arrows[hitInfo.index];
   if(int(shot.hitIds.size())>=shot.maxTargets)continue;
   shot.hitIds.push_back(hitInfo.target->id);
   if(shot.piercing)pierceFlashes.push_back({hitInfo.position});
   hit(*hitInfo.target,shot.damage,DamageType::Physical,shot.critical,shot.velocity,
       HitSource::BowArrow,shot.ammunition,when,&hitInfo.position);
  }else{
   auto& ball=fireballs[hitInfo.index];
   if(ball.remaining<=0)continue;
   ball.remaining=0;
   explode(hitInfo.position,ball.damage,ball.critical,ball.spell,when,hitInfo.target);
  }
 }
 if(!finished)finish();
 // Indices and target addresses remain stable while resolving all hits.
 if(which!=ProjectileSet::Spells)arrows.erase(std::remove_if(arrows.begin(),arrows.end(),[&](const Arrow& a){
  return a.remaining<=0||int(a.hitIds.size())>=a.maxTargets||inTower()||storyBlocked();
 }),arrows.end());
 if(which!=ProjectileSet::Bow)fireballs.erase(std::remove_if(fireballs.begin(),fireballs.end(),
  [](const Fireball& b){return b.remaining<=0;}),fireballs.end());
}
void updateArrows(float dt,const CombatStep* combat=nullptr){
 updateProjectiles(dt,combat,[]{},ProjectileSet::Bow);
}
void updateFireballs(float dt,const CombatStep* combat=nullptr){
 updateProjectiles(dt,combat,[]{},ProjectileSet::Spells);
}
