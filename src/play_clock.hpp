#pragma once
#include "game.hpp"
#include <type_traits>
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
  // Only the owl has a second moving target and a separate altitude
  // clock. Do not charge every actor in the field for this extra state.
  struct FlightPose {
   size_t index;
   int id;
   ridge::Flight phase;
   float clock;
   double cooldown;
   V tornado,velocity;
   void apply(Enemy& e,float age)const{
    if(age<0){
     e.owlClock=clock;e.owlCooldown=cooldown;e.owlTarget=tornado;e.owlStormVelocity=velocity;
     return;
    }
    // A landing, a hit or the start of the next action owns its first
    // pose outright. Interpolate only inside one continuous flight.
    constexpr double tick=1./Hz+.00001;
    if(!e.alive||e.id!=id||e.type!=CopperOwl||e.owlFlight!=phase||
       e.owlClock<clock||e.owlClock-clock>tick)return;
    e.owlClock+=(clock-e.owlClock)*age;
    if(e.owlCooldown<=cooldown&&cooldown-e.owlCooldown<=tick)
     e.owlCooldown+=(cooldown-e.owlCooldown)*age;
    if(phase==ridge::Flight::Storm&&!outsideCircleBounds(e.owlTarget-tornado,.5f)){
     e.owlTarget=e.owlTarget+(tornado-e.owlTarget)*age;
     e.owlStormVelocity=e.owlStormVelocity+(velocity-e.owlStormVelocity)*age;
    }
   }
  };
  std::vector<FlightPose> flight;
  void projectFlight(Game& g,float age)const{
   for(const auto& f:flight)if(f.index<g.enemies.size())f.apply(g.enemies[f.index],age);
  }
  // Survivors keep their order, but a projectile can disappear anywhere
  // in the list. New shots are appended and have no prior pose to blend.
  struct Flight {
   V pos,path;
   float progress,detail;
   int owner;
   static Flight capture(const Arrow& a){return {a.pos,a.velocity,a.remaining,a.travelled,0};}
   static Flight capture(const Fireball& a){return {a.pos,a.velocity,a.remaining,a.age,0};}
   static Flight capture(const CinderBolt& a){return {a.pos,a.velocity,a.remaining,0,a.owner};}
   static Flight capture(const FanBolt& a){return {a.pos,a.velocity,a.remaining,0,a.owner};}
   static Flight capture(const Boulder& b){return {b.pos,b.target,b.age,b.height,b.owner};}
   template<class T>bool follows(const T& shot)const{
    const auto now=capture(shot);
    if(now.owner!=owner||path.x!=now.path.x||path.y!=now.path.y)return false;
    constexpr float step=float(1./Hz);
    if constexpr(std::is_same_v<T,Boulder>){
     // A landing or a hit can divide this tick into shorter combat slices.
     return std::abs(now.progress-(progress+step))<.000002f;
    }
    else{
     // Every surviving shot has flown one full tick. Allow the rounding
     // remainder of world coordinates near the far edge of a map.
     const V error=(now.pos-pos)-path*step;
     return now.progress<=progress&&std::abs(error.x)<.0001f&&std::abs(error.y)<.0001f;
    }
   }
   template<class T>void apply(T& shot,float age)const{
    const auto mix=[age](float now,float then){return age<0?then:now+(then-now)*age;};
    shot.pos={mix(shot.pos.x,pos.x),mix(shot.pos.y,pos.y)};
    if constexpr(std::is_same_v<T,Boulder>){
     shot.height=mix(shot.height,detail);
     shot.age=mix(shot.age,progress);
    }else{
     shot.remaining=mix(shot.remaining,progress);
     if constexpr(std::is_same_v<T,Arrow>)shot.travelled=mix(shot.travelled,detail);
     if constexpr(std::is_same_v<T,Fireball>)shot.age=mix(shot.age,detail);
    }
   }
  };
  std::vector<Flight> arrows,fireballs,cinders,venom,shards,rocks;
  template<class T> static void store(const std::vector<T>& list,std::vector<Flight>& poses){
   poses.clear();poses.reserve(list.size());
   for(const auto& item:list)poses.push_back(Flight::capture(item));
  }
  template<class T> static void project(std::vector<T>& list,const std::vector<Flight>& poses,float age){
   if(age<0&&list.size()!=poses.size())return;
   size_t prior=0;
   for(auto& shot:list){
    if(age>=0)while(prior<poses.size()&&!poses[prior].follows(shot))++prior;
    if(prior==poses.size())break;
    poses[prior++].apply(shot,age);
   }
  }
  void capture(const Game& g){
   realm=g.location;time=g.time;hero=Pose::capture(g.player,g.animation);
   bodies.clear();bodies.reserve(g.enemies.size());
   flight.clear();
   for(const auto& e:g.enemies){
    if(e.type==CopperOwl&&e.alive)
     flight.push_back({bodies.size(),e.id,e.owlFlight,e.owlClock,e.owlCooldown,e.owlTarget,e.owlStormVelocity});
    bodies.push_back({e.id,Pose::capture(e.pos,e.animation)});
   }
   store(g.arrows,arrows);store(g.fireballs,fireballs);store(g.cinders,cinders);store(g.venomGlobs,venom);store(g.shardBolts,shards);store(g.boulders,rocks);
  }
  void shots(Game& g,float age)const{
   project(g.arrows,arrows,age);project(g.fireballs,fireballs,age);project(g.cinders,cinders,age);
   project(g.venomGlobs,venom,age);project(g.shardBolts,shards,age);project(g.boulders,rocks,age);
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
    if(!e.alive||e.id!=last.bodies[i].id)continue;
    const auto& from=last.bodies[i].pose;
    const auto& to=now.bodies[i].pose;
    to.blend(from,age,e.pos,e.animation);
    // One tick can contain several contacts at the join of the bank
    // and deck. Its chord may cut the corner even though the actual
    // feet followed the dry path. Stay on the nearest legal portion
    // of that chord, both for drawing and pointer selection.
    if(!e.owlOverhead()&&(e.pos.x!=to.pos.x||e.pos.y!=to.pos.y)&&
       g.blockedGround(e.pos,e.radius())){
     V inside=e.pos,clear=age<.5f?to.pos:from.pos;
     if(g.blockedGround(clear,e.radius()))clear=to.pos;
     for(int n=0;n<10;++n){
      const V middle=(inside+clear)*.5f;
      if(g.blockedGround(middle,e.radius()))inside=middle;
      else clear=middle;
     }
     e.pos=clear;
    }
   }
   last.projectFlight(g,age);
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
   now.projectFlight(g,-1);
   now.shots(g,-1);
   clock.projecting=false;
  }
 };
};
}
