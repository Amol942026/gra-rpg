#pragma once
#include "game.hpp"
namespace ember {

// The display can run at any refresh rate. Reuse the game's event sweeps
// within each simulation tick, including the last fraction of a rush.
// Picking uses the last visible pose. Combat and saves use completed ticks.
class PlayClock {
 static constexpr double Hz=120;
 double credit=0,holdCredit=0,seconds=0; // credit is in ticks, rounded to the closest 1/120 s
 struct Pose {
  V pos;
  float facing,phase,idle;
  static Pose capture(V p,const AnimationState& a){return {p,a.facingAngle,a.phase,a.idleTime};}
  void apply(V& p,AnimationState& a)const{p=pos;a.facingAngle=facing;a.phase=phase;a.idleTime=idle;}
  void blend(const Pose& prior,float age,V& p,AnimationState& a)const{
   // Follow the shorter arc across a full turn or a step cycle. Never
   // mix images of the same creature, or interpolate across a teleport.
   if(outsideCircleBounds(prior.pos-pos,.5f))return;
   p=pos+(prior.pos-pos)*age;
   if(prior.facing!=facing)a.facingAngle=facing+std::remainder(prior.facing-facing,2*AnimationPi)*age;
   if(prior.phase!=phase)a.phase=phase+std::remainder(prior.phase-phase,1.f)*age;
   if(a.phase<0)a.phase+=1;
   if(a.phase>=1)a.phase-=1;
   a.idleTime=idle+(prior.idle-idle)*age;
  }
 };
 struct Body {int id;Pose pose;};
 struct Frame {
  WorldLocation realm{};
  float time=0;
  Pose hero{};
  std::vector<Body> bodies;
  std::vector<V> arrows,fireballs,cinders,venom,rocks;
  template<class T> static void store(const std::vector<T>& list,std::vector<V>& positions){
   positions.resize(list.size());
   for(size_t i=0;i<list.size();++i)positions[i]=list[i].pos;
  }
  template<class T> static void project(std::vector<T>& list,const std::vector<V>& positions,float age){
   if(list.size()!=positions.size())return;
   for(size_t i=0;i<list.size();++i){
    V& p=list[i].pos;
    if(age<0)p=positions[i];
    else if(distance(positions[i],p)<.35f)p=p+(positions[i]-p)*age;
   }
  }
  void capture(const Game& g){
   realm=g.location;time=g.time;hero=Pose::capture(g.player,g.animation);
   bodies.clear();bodies.reserve(g.enemies.size());
   for(const auto& e:g.enemies)bodies.push_back({e.id,Pose::capture(e.pos,e.animation)});
   store(g.arrows,arrows);store(g.fireballs,fireballs);store(g.cinders,cinders);store(g.venomGlobs,venom);store(g.boulders,rocks);
  }
  void shots(Game& g,float age)const{
   project(g.arrows,arrows,age);project(g.fireballs,fireballs,age);project(g.cinders,cinders,age);
   project(g.venomGlobs,venom,age);project(g.boulders,rocks,age);
  }
 };
 Frame prior,current;
 bool ready=false,advanced=false,display=false,projecting=false,towerActive=false;
 enum class HoldSample { Pending, Button, Queued };
 HoldSample sample=HoldSample::Pending;
 bool matches(const Game& g)const{
  return prior.realm==g.location&&g.enemies.size()==prior.bodies.size()&&g.time==float(seconds);
 }
 static int ticks(double& credit,double dt){
  // Keep the window timer in double precision until we select a tick.
  // At exactly half a tick, a difference in the last bits of the
  // frame deltas must not turn a charged strike into a light tap.
  credit+=std::clamp(dt,0.,.05)*Hz;
  constexpr double tieTolerance=1.e-7*Hz; // 0.1 microsecond
  const int count=int(std::floor(credit+.5+tieTolerance));
  credit-=count;
  return count;
 }
public:
 void cancel(){credit=holdCredit=0;ready=advanced=display=towerActive=false;sample=HoldSample::Pending;}
 // The elapsed interval belongs to the button state sampled last frame.
 // Use a separate fractional tick starting at button-down. Whether an
 // attack charges must not depend on the residual time of a prior stride.
 void sampleAttackHold(Game& g,double dt){
  // A queued arrow has already been released. Its remaining nock and
  // draw animation belongs to the world simulation from the next frame.
  sample=g.bowReleaseQueued?HoldSample::Queued:HoldSample::Button;
  if(g.bowReleaseQueued||(!g.bowDrawing&&!g.holdingMelee())){holdCredit=0;return;}
  const int count=ticks(holdCredit,dt);
  for(int n=0;n<count;++n)g.advanceAttackHold(float(1./Hz));
 }
 // A panel, a new session or travel can take ownership of the frame.
 void beginInput(){if(!advanced)cancel();advanced=display=false;sample=HoldSample::Pending;}
 void advance(Game& g,double dt,V move,bool running=false){
  if(g.dead()||g.storyBlocked()||g.allocationRequired){
   cancel();g.update(float(dt),move,false,running);return;
  }
  if(g.inTower()){
   // The tower uses continuous movement, with no interpolated combat
   // poses. Keep fractions of a second here too, or on long expeditions
   // rounding the clock every frame changes the speed of the scenery.
   if(!towerActive||g.time!=float(seconds)){cancel();seconds=g.time;}
   towerActive=advanced=true;
   const double frame=std::clamp(dt,0.,.05);
   g.update(float(frame),move,false,running);
   seconds+=frame;g.time=float(seconds);
   return;
  }
  if(towerActive||(ready&&!matches(g)))cancel();
  advanced=true;
  if(!ready)seconds=g.time;
  if(sample==HoldSample::Pending)sampleAttackHold(g,dt);
  const auto hold=sample==HoldSample::Queued?Game::HoldTiming::Simulation:Game::HoldTiming::Sampled;
  sample=HoldSample::Pending;
  const int count=ticks(credit,dt);
  if(count){
   SceneryIndex::Scope field(g.sceneryIndex,g.props);
   for(int i=1;i<=count;++i){
    if(i==count)prior.capture(g);
    g.update(float(1./Hz),move,false,running,hold);
    if(g.dead()||g.allocationRequired||g.storyBlocked()){cancel();return;}
    // Avoid drift when adding millisecond steps to a long game clock.
    seconds+=1./Hz;g.time=float(seconds);
   }
   ready=true;
  }
  display=ready;
 }
 // Buffer half a tick for the camera, feet and projectiles on displays
 // above and below 120 Hz. While handling the next input, test silhouettes
 // in the same camera as the previous render, then restore simulation poses.
 enum class Pass { Render,Pointer };
 class View {
  Game& g;
  PlayClock& clock;
  bool active;
 public:
  View(PlayClock& c,Game& scene,Pass pass=Pass::Render):g(scene),clock(c),
   active(!c.projecting&&c.ready&&(c.display||pass==Pass::Pointer)&&c.matches(g)){
   if(!active)return;
   auto& now=c.current;now.capture(g);c.projecting=true;
   const auto& last=c.prior;
   const float age=std::clamp(float(.5-c.credit),0.f,1.f);
   g.time=now.time+(last.time-now.time)*age;
   now.hero.blend(last.hero,age,g.player,g.animation);
   // A chord between two legal positions can cut through a round
   // support. Follow the same slide as the game for that fraction of
   // the step. The endpoints already include the effect of the slope.
   if((g.player.x!=now.hero.pos.x||g.player.y!=now.hero.pos.y)&&!g.walkable(g.player)){
    const V from=last.hero.pos;
    const V onPath=g.travelEnd(from,g.player-from,terrain_height::Travel::PlanarImpulse);
    g.player=g.walkable(onPath)?onPath:now.hero.pos;
   }
   for(size_t i=0;i<g.enemies.size();++i){
    auto& e=g.enemies[i];
    if(e.alive&&e.id==last.bodies[i].id)now.bodies[i].pose.blend(last.bodies[i].pose,age,e.pos,e.animation);
   }
   last.shots(g,age);
  }
  View(const View&)=delete;
  ~View(){
   if(!active)return;
   const auto& now=clock.current;
   g.time=now.time;
   now.hero.apply(g.player,g.animation);
   for(size_t i=0;i<g.enemies.size();++i){
    auto& e=g.enemies[i];now.bodies[i].pose.apply(e.pos,e.animation);
   }
   now.shots(g,-1);
   clock.projecting=false;
  }
 };
};
}
