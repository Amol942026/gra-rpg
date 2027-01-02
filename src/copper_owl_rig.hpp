#pragma once
#include "generated/copper_owl_flight.hpp"
#include "generated/field_cycles.hpp"
namespace ridge_art {
using OwlPose=copper_owl_motion::Pose;
inline float owlMix(float a,float b,float t){return a+(b-a)*t;}
inline OwlPose owlAdd(OwlPose a,OwlPose b,float t){
 return {a.stroke+b.stroke*t,a.wrist+b.wrist*t,a.sweep+b.sweep*t,a.fold+b.fold*t,
         a.pitch+b.pitch*t,a.grip+b.grip*t,a.height+b.height*t,a.bank+b.bank*t,
         a.leftLeg+b.leftLeg*t,a.rightLeg+b.rightLeg*t,a.toes+b.toes*t,
         a.surge+b.surge*t,a.neck+b.neck*t,a.tail+b.tail*t,
          a.leftSway+b.leftSway*t,a.rightSway+b.rightSway*t,
          a.chestTilt+b.chestTilt*t,a.headNod+b.headNod*t,
          a.headReach+b.headReach*t,a.headLift+b.headLift*t,
          a.backTilt+b.backTilt*t,a.wingSpread+b.wingSpread*t,a.lookAside+b.lookAside*t};
}
inline OwlPose owlBlend(OwlPose a,OwlPose b,float t){return owlAdd(a,owlAdd(b,a,-1),t);}
inline OwlPose owlSample(const copper_owl_motion::Clip& clip,float time){
 const float f=std::clamp(time,0.f,1.f)*60;
 const int i=int(f);return owlBlend(clip[i],clip[std::min(i+1,60)],f-i);
}
// Evaluate the entire flight as one periodic motion. The pitch, feet and
// tail follow the authored wrist, including across both glide boundaries.
inline OwlPose owlCruise(float phase){
 using namespace copper_owl_motion;
 constexpr int n=int(field_cycles::loop.size());
 static const auto cycle=[]{
  std::array<OwlPose,n> result{};
  const auto raw=[](int frame){
   frame=(frame+n)%n;
   return frame<68?owlSample(Beat,(frame%34)/34.f):owlSample(Glide,(frame-68)/28.f);
  };
  for(int i=0;i<n;++i){
   const auto& key=field_cycles::loop[i];
   // A short symmetric window smooths the joints without lag or image blending.
   auto p=OwlPose{};
   constexpr float weights[]={1,4,6,4,1};
   for(int j=-2;j<=2;++j)p=owlAdd(p,raw(i+j),weights[j+2]/16.f);
   p.height=key.height;p.surge=key.surge;p.stroke=key.stroke;p.wrist=key.wrist;
   result[i]=p;
  }
  return result;
 }();
 const float f=phase*n;
 const int i=int(f)%n;
 const float t=f-std::floor(f);
 const auto a=cycle[i],b=cycle[(i+1)%n];
 const auto da=owlAdd(b,cycle[(i+n-1)%n],-1),db=owlAdd(cycle[(i+2)%n],a,-1);
 auto out=owlBlend(a,b,t*t*(3-2*t));
 return owlAdd(owlAdd(out,da,.5f*t*(1-t)*(1-t)),db,-.5f*t*t*(1-t));
}
inline float owlYaw(const AnimationState& state){
 const auto f=actorFacing(state.facingInitialized?state.facingAngle:int(state.direction)*PI/4);
 return std::atan2(f.x,f.y);
}
inline float owlTurn(float from,float to,float t){return from+std::remainder(to-from,2*PI)*t;}
inline OwlPose owlLivePose(const Enemy& e,const AnimationState& motion,float flash,float intercepted){
 using namespace copper_owl_motion;
 using ridge::Flight;
 const float t=std::clamp(e.owlClock/ridge::duration(e.owlFlight),0.f,1.f);
 const float clock=std::max(0.f,motion.idleTime)+std::abs(e.id%13)*.053f;
 constexpr float duration=2*BeatSeconds+GlideSeconds;
 auto beat=owlCruise(std::fmod(clock,duration)/duration);
 // Screen roll reverses between an approaching and a receding owl. In
 // profile the inside of a level turn lies in depth, not across the screen.
 beat.bank-=motion.turnLean*14.f*std::cos(owlYaw(motion));
 beat.leftLeg+=motion.turnLean*3.f;beat.rightLeg-=motion.turnLean*3.f;
 // Use eased turning velocity so a new steering target does not snap the head.
 beat.lookAside=-std::clamp(motion.turnLean,-1.f,1.f);
 OwlPose p=beat;
 switch(e.owlFlight){
 case Flight::Watch:
  if(e.owlWhistled&&e.owlCooldown>ridge::OwlCooldown-ridge::OwlRecovery){
   const float k=(ridge::OwlCooldown-e.owlCooldown)/ridge::OwlRecovery;
   p=owlBlend(owlSample(Recover,k),beat,enemy_death::window(k,.48f,1.f));
   const float thrust=observatory_motion::at(observatory_motion::thrust,k);
   p.height*=1-ridge::reboundWeight(k);
   p.stroke-=12.f*thrust;p.pitch-=5.f*thrust;p.tail+=8.f*thrust;
  }
  break;
 case Flight::Gust:{
  const float cycle=e.owlClock*3-std::floor(e.owlClock*3);
  const float drive=sun_wind::at(sun_wind::press,cycle);
  auto bird=owlSample(Exposed,.56f);
  bird.height=bird.surge=bird.bank=bird.lookAside=0;
  bird.stroke=17.f+.74f*sun_wind::at(sun_wind::stroke,cycle);
  bird.wrist=-bird.stroke*.28f+10*std::sin(2*PI*cycle-.9f);
  bird.fold=.095f+.1f*(1-drive);bird.sweep=9-27*drive;
  bird.pitch=4+6*drive;bird.chestTilt=4*drive;bird.headNod=3-5*drive;bird.tail=11+6*drive;
  p=owlBlend(beat,bird,sun_wind::at(sun_wind::sit,t));
  break;
 }
 case Flight::StormRise:p=owlBlend(beat,owlSample(Rise,t),enemy_death::window(t,0,.34f));p.lookAside=beat.lookAside*(1-.30f*enemy_death::window(t,0,.78f));break;
 case Flight::Storm:
  p=owlSample(Storm,std::fmod(e.owlClock,StormSeconds)/StormSeconds);
  p.lookAside=beat.lookAside*.7f;
  p.bank-=motion.turnLean*7.f*std::cos(owlYaw(motion));
  break;
 case Flight::Settle:p=owlBlend(owlSample(Settle,t),beat,enemy_death::window(t,.56f,1.f));p.lookAside=beat.lookAside*(.7f+.3f*enemy_death::window(t,0,1));break;
 case Flight::Rise:p=owlBlend(beat,owlSample(Rise,t),enemy_death::window(t,0,.34f));p.lookAside=beat.lookAside;break;
 case Flight::Above:p=owlSample(High,t);p.lookAside=beat.lookAside*(1-enemy_death::window(t,.66f,1));break;
 case Flight::Dive:{
  p=owlSample(Dive,ridge::divePose(t));
  const float brace=observatory_motion::at(observatory_motion::brace,t);
  p.height*=1-ridge::plungeWeight(t);
  p.pitch+=7*brace;p.tail-=9*brace;p.stroke+=9*brace;p.headNod-=5*brace;
  break;
 }
 case Flight::Exposed:{
  const auto stunned=owlSample(Exposed,t);
  auto cut=owlSample(Dive,ridge::divePose(intercepted));
  cut.height*=1-ridge::plungeWeight(intercepted);
  p=owlBlend(cut,stunned,enemy_death::window(e.owlClock,0,ridge::StaggerLanding));
  p=owlBlend(p,beat,enemy_death::window(t,ridge::StaggerTakeoff,1.f));break;
 }
 }
 if(e.owlFlight==Flight::Rise||e.owlFlight==Flight::Above){
  const float tilt=(e.id&1?17.f:-17.f);
  p.bank=e.owlFlight==Flight::Rise?owlMix(beat.bank,tilt,enemy_death::window(t,0,.56f)):
                                   owlMix(tilt,Dive.front().bank,enemy_death::window(t,.24f,1.f));
 }else if(e.owlFlight==Flight::StormRise||e.owlFlight==Flight::Settle){
  const float drift=motion.turnLean*7.f*std::cos(owlYaw(motion));
  p.bank-=drift*(e.owlFlight==Flight::StormRise?enemy_death::window(t,.25f,1.f):1-enemy_death::window(t,0,.55f));
 }
 if(flash>0){
  auto hurt=owlSample(Hurt,1-flash/enemyHitRecovery(CopperOwl));
  const float side=e.hitDirection.x-e.hitDirection.y;
  hurt.bank*=side<0?-1.f:1.f;
  p=owlAdd(p,hurt,1);
 }
 return p;
}
struct OwlState {OwlPose pose;float yaw,ground,fallSide;float hovering=0,clawSupport=0;};
// The ground bearing controls collision and steering. The neck and breast
// in the flat artwork must also look down the projected path from the
// dive apex. On the near side of the arena the target can be north of the
// shadow, yet well below the airborne bird on screen.
inline float owlTalonView(const Enemy& e,float yaw){
 using ridge::Flight;
 if(!e.alive)return yaw;
 const bool lining=e.owlFlight==Flight::Above;
 const bool recovering=e.owlFlight==Flight::Watch&&e.owlWhistled&&e.owlCooldown>ridge::OwlCooldown-ridge::OwlRecovery;
 if(!lining&&!recovering&&e.owlFlight!=Flight::Dive)return yaw;
 const V start=lining?e.pos:e.owlFrom;
 const V path=ridge::projection(e.owlTarget)-ridge::projection(start);
 const float rise=copper_owl_motion::Dive.front().height;
 const float projected=std::atan2(path.x*ActorGroundSquash,path.y+rise);
 // Freeze the reference at takeoff. Reprojecting from the sinking body
 // would flip the final exposure as the two ground positions coincide.
 if(lining)return owlTurn(yaw,projected,enemy_death::window(e.owlClock,0,ridge::OwlWhistleTime));
 if(recovering)return owlTurn(projected,yaw,enemy_death::window(
   float(ridge::OwlCooldown-e.owlCooldown)/ridge::OwlRecovery,.28f,1.f));
 return projected;
}
inline OwlState owlState(const Enemy& e){
 using namespace copper_owl_motion;
 const bool replica=summonedEnemyId(e.id);
 const auto& motion=e.dying()?e.deathMotion:e.animation;
 float yaw=owlTalonView(e,owlYaw(motion));
 const float elapsed=e.deathProgress();
 const float hover=e.owlFlight==ridge::Flight::Storm?1.f:
                   e.owlFlight==ridge::Flight::StormRise?enemy_death::window(e.owlClock,.33f,ridge::Lift):
                   e.owlFlight==ridge::Flight::Settle?1-enemy_death::window(e.owlClock,0,.4f):0.f;
 float ground=e.owlFlight==ridge::Flight::Exposed?
    enemy_death::window(e.owlClock,.12f,ridge::StaggerLanding)*(1-enemy_death::window(e.owlClock/ridge::Land,ridge::StaggerTakeoff,1.f)):0;
 if(e.alive){
  if(e.owlFlight==ridge::Flight::Gust){
   // Anchor on both talons, never on a wingtip. Cup the feathers on
   // diagonal views as in the standing vortex pose.
   const float fan=sun_wind::at(sun_wind::sit,e.owlClock/ridge::GustDuration);
   return {owlLivePose(e,motion,e.flash,0),yaw,0,0,fan,fan};
  }
  const float at=e.owlFlight==ridge::Flight::Exposed?ridge::diveFraction(e.pos,e.owlFrom,e.owlTarget):0;
  const float planted=e.owlFlight==ridge::Flight::Dive?ridge::plungeWeight(e.owlClock/ridge::Dive):
     e.owlFlight==ridge::Flight::Watch&&e.owlWhistled&&e.owlCooldown>ridge::OwlCooldown-ridge::OwlRecovery?
       ridge::reboundWeight((ridge::OwlCooldown-e.owlCooldown)/ridge::OwlRecovery):0.f;
  return {owlLivePose(e,motion,e.flash,at),yaw,ground,0,hover,planted};
 }
 const float contact=enemy_death::groundContact(CopperOwl);
 auto p=replica&&e.corpseGrounded()?Fall.back():owlSample(replica?Fall:Release,elapsed);
 const float side=e.deathScreenSide()<0?-1.f:1.f;
 p.bank*=side;
 if(replica){
  // Carry the lateral impulse through the landing as one small rotation
  // of the whole bird. Both wings retain their angle relative to the spine.
  yaw+=side*.072f*enemy_death::window(elapsed,.13f,contact);
 }else{
  const V path=e.owlTarget-e.owlFrom;
  const float route=length(path)>.02f?std::atan2(path.x-path.y,path.x+path.y):yaw;
  yaw=owlTurn(yaw,route,enemy_death::window(elapsed,.08f,.50f));
  yaw=owlTurn(yaw,.46f,enemy_death::window(elapsed,.47f,.89f));
 }
 if(elapsed<.24f){
  const float ease=enemy_death::window(elapsed,0,.24f);
  p=owlBlend(owlLivePose(e,motion,e.deathFlash,e.deathAction),p,ease);
  ground*=1-ease;
 }else ground=0;
 ground+=enemy_death::window(elapsed,replica?.32f:.40f,contact);
 if(replica&&e.corpseGrounded())ground=1.f;
 return {p,yaw,std::min(1.f,ground),replica?side:0.f,hover*(1-enemy_death::window(elapsed,0,.24f))};
}

// Each patch carries a single exposure of the painted material. The ramp along the
// wing bends at the wrist, while both arm covers remain pinned to the same chest.
struct OwlPatch {
 const OwlCut* cut;
 std::array<Vector2,4> xy;
 Color tint;
 float exposedFrom=1.f;
 std::array<unsigned char,4> light{255,255,255,255};
};
struct OwlDrawing {
 std::array<OwlPatch,2*WingBands+4+1+2*OwlBodyBands> parts{};
 int count=0;float anchorY=0,relief=0;
 Vector2 breast{};
 bool feetOverBreast=false;
};
inline Vector2 owlPoint(const OwlPatch& patch,Vector2 uv){
 const auto& q=patch.xy;
 // Match the exact diagonal and barycentric interpolation used by the GPU.
 if(uv.x>=uv.y)return {q[0].x+(q[1].x-q[0].x)*uv.x+(q[2].x-q[1].x)*uv.y,
                        q[0].y+(q[1].y-q[0].y)*uv.x+(q[2].y-q[1].y)*uv.y};
 return {q[0].x+(q[2].x-q[3].x)*uv.x+(q[3].x-q[0].x)*uv.y,
         q[0].y+(q[2].y-q[3].y)*uv.x+(q[3].y-q[0].y)*uv.y};
}
inline OwlDrawing owlDrawing(OwlState state){
 const OwlPose p=state.pose;const float yaw=std::remainder(state.yaw,2*PI);
 const float fx=std::sin(yaw),fy=std::cos(yaw),sx=fy,sy=-fx;
 const float back=std::clamp(p.backTilt,0.f,1.f);
 const Vector2 groundForward{fx,fy*ActorGroundSquash};
 // On the back the head is behind the shoulders, along the ground heading.
 // Choose the same path through the half-turn for the whole fall.
 float flatAngle=std::atan2(-groundForward.x,groundForward.y);
 if(fy<0&&std::abs(fx)<.13f&&flatAngle*state.fallSide<0)flatAngle+=state.fallSide*2*PI;
 const float relief=enemy_death::window(back,copper_owl_motion::ReliefStart,copper_owl_motion::ReliefEnd);
 // A full breast retains depth even when the spine points straight at the camera.
 const float flatLength=.94f*std::hypot(fx,fy*owlMix(ActorGroundSquash,.73f,relief));
 const float vertical=relief*(1-.32f*fy*fy);
 const float endOn=std::max(0.f,-fy)*std::sin(PI*back);
 struct Axes{
  Vector2 across,down;
  Vector2 at(float x,float y)const{return {x*across.x+y*down.x,x*across.y+y*down.y};}
 };
 auto axes=[&](float pitch,float bank,float tilt){
  const float angle=owlMix(((pitch+tilt)*fx+bank)*DEG2RAD,flatAngle,back);
  const float cs=std::cos(angle),sn=std::sin(angle);
  const float tall=owlMix(1-.72f*std::abs(fy)*(1-std::cos(pitch*DEG2RAD)),flatLength,back)*(1-.29f*endOn*endOn);
  return Axes{{cs,sn},{-tall*sn,tall*cs}};
 };
 const auto chest=axes(p.pitch,p.bank,p.chestTilt);
 const auto spine=chest.at(0,12);
 const Vector2 drift{p.surge*fx-back*spine.x,p.surge*fy*ActorGroundSquash-back*spine.y};
 auto local=[&](float x,float y){
  const auto a=chest.at(x,y);return Vector2{drift.x+a.x,drift.y+a.y};
 };
 auto joint=[&](float radius,float forward,float down){
  const auto air=local(radius*sx+forward*fx,(radius*sy+forward*fy)*ActorGroundSquash+down);
  const auto grounded=local(radius,down);
  return Vector2{owlMix(air.x,grounded.x+forward*groundForward.x,back),
                 owlMix(air.y,grounded.y+forward*groundForward.y,back)};
 };
 OwlDrawing drawing;
 drawing.relief=relief;
 drawing.breast=local(0,8);
 drawing.breast.y-=vertical*copper_owl_motion::RestLift[5];
 auto insert=[&](const OwlCut& cut,const std::array<Vector2,4>& points,Color color){
  drawing.parts[drawing.count++]={&cut,points,color};
 };
 // The single painted exposure progresses towards the breast as the back turns down.
 const float broadside=std::abs(yaw)*(1-enemy_death::window(back,.16f,.92f));
 const int nearest=std::clamp(int(std::lround(broadside*OwlHalfTurns/PI)),0,OwlHalfTurns);
 auto body=[&]{
  const float width=fx<0?-73.f:73.f;
  if(relief>0){
   // The dorsal feathers stay on the snow. Only the feathered flank is
   // uncovered as the upper plate rises, so the face is never duplicated.
   const float half=36.5f*(.68f+.40f*relief),length=.65f+.30f*relief;
   const float top=6-46*length,bottom=6+64*length;
   insert(owlBodies.back(),{local(-half,top),local(half,top),local(half,bottom),local(-half,bottom)},rgb(159,153,158));
  }
  if(relief==0&&p.neck==0&&p.tail==0&&p.chestTilt==0&&p.headNod==0&&p.headReach==0&&p.headLift==0&&p.lookAside==0){
   const float l=-width*.5f,r=-l;
   insert(owlBodies[nearest],{local(l,-40),local(r,-40),local(r,70),local(l,70)},WHITE);
   return;
  }
  // One continuous exposure: keep the face, armour and tail rigid and blend
  // only through the short feathered collar and the base of the tail.
  constexpr const auto& rows=copper_owl_motion::BodyRows;
  static_assert(rows.size()==copper_owl_motion::RestLift.size()&&rows.size()==copper_owl_motion::RestBreadth.size());
  const float glance=p.lookAside*sx;
  const Vector2 headShift{p.headReach*fx+6.6f*glance,p.headReach*fy*ActorGroundSquash-p.headLift};
  const float headBank=p.bank*(1-.24f*std::clamp(-p.neck/32,0.f,1.f))+2.f*glance;
  const auto head=axes(p.pitch+p.neck,headBank,p.chestTilt+p.headNod);
  const auto tail=axes(p.pitch+p.tail,p.bank,.41f*p.chestTilt);
  auto rowY=[](int row){return row*110.f/224-40;};
  const float neckY=rowY(copper_owl_motion::NeckRow),tailY=rowY(copper_owl_motion::TailRow);
  const auto neckPivot=local(0,neckY),tailPivot=local(0,tailY);
  std::array<Vector2,3> previous{};
  std::array<unsigned char,3> previousLight{};
  const float litSide=(fx<0?-1.f:1.f)*(-.45f*chest.across.x-.89f*chest.across.y);
  for(int r=0;r<=OwlBodyBands;++r){
   std::array<unsigned char,3> light{};
   std::array<Vector2,3> edge;
   const float y=rowY(rows[r]);
   const float neckWeight=1-enemy_death::window(rows[r],copper_owl_motion::NeckStart,copper_owl_motion::NeckEnd);
   const float tailWeight=enemy_death::window(rows[r],copper_owl_motion::TailStart,copper_owl_motion::TailEnd);
   for(int c=0;c<3;++c){
    const float x=(c-1)*width*.5f*owlMix(1.f,copper_owl_motion::RestBreadth[r],relief);
    auto at=local(x,y);
    if(neckWeight>0){
     const auto end=head.at(x,y-neckY);
      at={owlMix(at.x,neckPivot.x+end.x+headShift.x,neckWeight),owlMix(at.y,neckPivot.y+end.y+headShift.y,neckWeight)};
    }else if(tailWeight>0){
     const auto end=tail.at(x,y-tailY);
     at={owlMix(at.x,tailPivot.x+end.x,tailWeight),owlMix(at.y,tailPivot.y+end.y,tailWeight)};
    }
    at.y-=vertical*copper_owl_motion::RestLift[r];
    edge[c]=at;
    // Keep the crest bright and let the rim roll into the shaded flank.
    const float dim=(c==1?0.f:.44f-.33f*litSide*(c-1))+.12f*tailWeight;
    light[c]=static_cast<unsigned char>(255*(1-relief*dim));
   }
   if(r>0)for(int c=0;c<2;++c){
    insert(owlBreastPanels[nearest][r-1][c],{previous[c],previous[c+1],edge[c+1],edge[c]},WHITE);
    drawing.parts[drawing.count-1].light={previousLight[c],previousLight[c+1],light[c+1],light[c]};
   }
   previous=edge;previousLight=light;
  }
 };
 // Keep the feathered roots behind the breast while the curled toes roll over it.
 const float footReveal=enemy_death::window(back,copper_owl_motion::FootRevealStart,copper_owl_motion::FootRevealEnd);
 const float featherRow=owlMix(64.f,copper_owl_motion::FootFeatherRow,footReveal);
 const float tuck=enemy_death::window(back,copper_owl_motion::FootTuckStart,copper_owl_motion::FootTuckEnd);
 // Keep the side profile of the foot as the breast turns face up. The leg
 // pivots around its own hip, independently of the projected spine.
 const float footYaw=state.fallSide!=0.f?yaw:broadside;
 const float sideView=std::asin(std::min(1.f,std::abs(std::sin(footYaw))))/(PI*.5f);
 const int face=int(std::lround(24*sideView));
 const float talonWidth=copper_owl_motion::TalonWidth*owlMix(1.f,copper_owl_motion::RestFootWidth,tuck);
 drawing.feetOverBreast=footReveal>0;
 // Project the stance on the same axis as the chest. Seen end-on, leave
 // a small gap between the inner talons without rotating either shank.
 const float stance=owlMix(copper_owl_motion::RestLegOffset,copper_owl_motion::RestLegFront,
                           chest.across.x*chest.across.x);
 const float hipOffset=owlMix(10+3*p.grip,stance,tuck);
 auto foot=[&](float side){
  const auto root=joint(hipOffset*side,9,owlMix(43.f,copper_owl_motion::RestHip,tuck));
  const float xSign=fx<0?-1.f:1.f;
  const float shin=(side<0?p.leftLeg:p.rightLeg)*DEG2RAD;
  const float toes=shin+p.toes*DEG2RAD;
  const float bank=p.bank*.34f*DEG2RAD;
  // Rotate the foot plane as a whole; lerping its corners through an opposing
  // pose briefly makes the toe fan edge-on.
  const float turn=std::copysign(PI,std::abs(fx)>.38f?fx:-side*fy);
  // Both shanks point the same way above the belly, even in a three-quarter view.
  const float footAngle=owlMix(bank,turn-fx*copper_owl_motion::RestLean,tuck);
  const float c=std::cos(footAngle),s=std::sin(footAngle);
  // The shin hangs from the hip. The toe fan hinges on the *same* knuckle row
  // as the shin in every view; pitching the breast no longer drives the toes.
  const float sway=(side<0?p.leftSway:p.rightSway)*DEG2RAD;
  auto axis=[&](float angle,float lateral){
   const float f=std::sin(angle)*std::cos(lateral),out=side*(.10f+.085f*p.grip)+std::sin(lateral);
   return Vector2{f*fx+out*sx,std::cos(angle)*std::cos(lateral)+(f*fy+out*sy)*ActorGroundSquash};
  };
  const auto upper=axis(shin,sway),lower=axis(toes,sway*.76f);
  // Align the painted axis of the shank in each view before rotating it.
  constexpr float scale=1.08f,baseWidth=.85f;
  constexpr float shinLength=(OwlKnuckleRow-OwlAnkleRow)*scale*copper_owl_motion::ShankScale;
  const float offset=(owlKnuckleX[face]-owlAnkleX[face])*baseWidth*xSign*talonWidth;
  const Vector2 tarsus{owlMix(upper.x,-offset/shinLength,tuck),
                       owlMix(upper.y,copper_owl_motion::RestShankReach,tuck)};
  const float curl=copper_owl_motion::RestCurl*fx;
  const Vector2 claws{owlMix(lower.x,std::sin(curl)*copper_owl_motion::RestTalonReach,tuck),
                      owlMix(lower.y,std::cos(curl)*copper_owl_motion::RestTalonReach,tuck)};
  auto point=[&](float u,float row){
   const float shank=(std::min(row,float(OwlKnuckleRow))-OwlAnkleRow)*scale*copper_owl_motion::ShankScale;
   const float digits=std::max(row-OwlKnuckleRow,0.f)*scale*copper_owl_motion::TalonScale;
   const float spread=baseWidth+.18f*p.grip*enemy_death::window(row,OwlKnuckleRow,48.f);
   const float cross=(40*u-owlAnkleX[face])*spread*xSign*talonWidth;
   const float dx=cross+shank*tarsus.x+digits*claws.x,dy=shank*tarsus.y+digits*claws.y;
   const float lift=vertical*copper_owl_motion::RestTalonLift;
   return Vector2{root.x+dx*c-dy*s,root.y+dx*s+dy*c-lift};
  };
  const Color shade=side*sy<0?ColorLerp(rgb(223,215,203),rgb(247,237,226),tuck):WHITE;
  for(int part=0;part<2;++part){
   const float top=part?OwlKnuckleRow:0,bottom=part?64:OwlKnuckleRow;
   insert(owlClaws[face][part],{point(0,top),point(1,top),point(1,bottom),point(0,bottom)},shade);
   auto& partPatch=drawing.parts[drawing.count-1];
   partPatch.exposedFrom=std::clamp((featherRow-top)/(bottom-top),0.f,1.f);
   if(part==0&&tuck>0){
    const auto base=static_cast<unsigned char>(255-74*tuck);
    partPatch.light={base,base,255,255};
   }
  }
 };
 auto wing=[&](float side,bool near){
  const float fold=std::clamp(p.fold,0.f,1.f);
  const float spreadWeight=std::clamp(p.wingSpread+side*state.fallSide*.32f*p.wingSpread*(1-p.wingSpread),0.f,1.f);
  const auto root=joint(14.5f*side,-1,1);
  // Apply the Blender plate rotation in the projected frame of the spine.
  // A second isometric squash would close one wing when facing diagonally.
  const float rest=flatAngle+side*copper_owl_motion::RestWingSweep*DEG2RAD;
  const float restCos=std::cos(rest),restSin=std::sin(rest);
  const float stroke=(p.stroke+side*p.bank*.29f)*DEG2RAD,wrist=stroke+p.wrist*DEG2RAD;
  const float sweep=p.sweep*DEG2RAD;
  // During a tuck the elbow turns aft and the primaries fold down along the flank.
  const float armSide=owlMix(std::cos(stroke)*std::cos(.55f*sweep),.095f,fold);
  const float armFore=owlMix(-std::cos(stroke)*std::sin(.55f*sweep),-.43f,fold);
  const float armLift=owlMix(std::sin(stroke),-.20f,fold);
  const float tipSide=owlMix(std::cos(wrist)*std::cos(sweep),.045f,fold);
  const float tipFore=owlMix(-std::cos(wrist)*std::sin(sweep),-.29f,fold);
  const float tipLift=owlMix(std::sin(wrist),-.67f,fold);
  const float twistLoad=std::clamp(-p.neck/27,0.f,1.f)*(1-fold);
  static_assert(copper_owl_motion::RestArch.size()==WingBands+1);
  // In a power hover the bird cups the vanes toward the downwash.
  // Keep the feather chord across the projected leading edge. Otherwise a
  // diagonal stroke can align both axes and reduce the whole wing to a line.
  const float cup=state.hovering*enemy_death::window(std::abs(fy),.05f,.56f);
  const float lateral=owlMix(sx,fy/std::sqrt(fy*fy+.26f*fx*fx),cup);
  const float sweepScale=1-.43f*cup;
  const V liftAxis=normalized(V{side*armSide*lateral+armFore*fx*sweepScale,
                                (side*armSide*sy+armFore*fy)*ActorGroundSquash-armLift});
  const float turnSide=side*(fy<0?-1.f:1.f);
  const V chordNormal=V{-liftAxis.y,liftAxis.x}*turnSide;
  auto point=[&](float u,float v,Vector2 chordAxis,float arch){
   const float reach=(.936f-u)/.92f,arm=std::min(.44f,reach)*108,hand=std::max(0.f,reach-.44f)*108;
   const float chord=v-.50f+.32f*reach;
   const float spread=side*(arm*armSide+hand*tipSide+chord*owlMix(3.f,16.f,fold));
   const float fore=arm*armFore+hand*tipFore-chord*chordAxis.x;
   const float up=arm*armLift+hand*tipLift-chord*chordAxis.y;
   float dx=spread*sx+fore*fx,dy=(spread*sy+fore*fy)*ActorGroundSquash-up;
   if(cup>0){
    const float span=side*(arm*armSide+hand*tipSide),aft=arm*armFore+hand*tipFore;
    const V chordDir{side*owlMix(3.f,16.f,fold)*sx-chordAxis.x*fx,
                     (side*owlMix(3.f,16.f,fold)*sy-chordAxis.x*fy)*ActorGroundSquash+chordAxis.y};
    const float breadth=std::max(0.f,34.f-ridge::dot(chordDir,chordNormal));
    dx+=span*(lateral-sx)+aft*fx*(sweepScale-1)+chord*chordNormal.x*breadth*cup;
    dy+=chord*chordNormal.y*breadth*cup;
   }
   // A bank carries both wings and their sockets together.
   const float bank=p.bank*DEG2RAD;
   Vector2 at{root.x+dx*std::cos(bank)-dy*std::sin(bank),root.y+dx*std::sin(bank)+dy*std::cos(bank)};
   const float close=enemy_death::window(fold,.48f,1.f);
   if(close>0){
    // Closed primaries run down the flank, following the long axis of the tail.
    const auto flat=joint(side*(14.5f-6*reach+2.7f*std::sin(PI*reach)+chord*13),
                          -1-5*reach-15*chord,1+57*reach+3*chord);
    at={owlMix(at.x,flat.x,close),owlMix(at.y,flat.y,close)};
   }
   if(spreadWeight>0){
    const float span=side*(.936f-u)*copper_owl_motion::RestWingWidth;
    const float depth=(v-25.f/55)*copper_owl_motion::RestWingHeight;
    const Vector2 snow{root.x+span*restCos-depth*restSin,
                       root.y+span*restSin+depth*restCos};
    at={owlMix(at.x,snow.x,spreadWeight),owlMix(at.y,snow.y,spreadWeight)};
   }
   at.y-=relief*arch;
   return at;
  };
  const float underside=.34f+std::sin(stroke)*(.46f+.17f*side*sy)-.26f*fold;
  const int face=int(std::lround(8*std::clamp(owlMix(underside,.92f,spreadWeight),0.f,1.f)));
  const float light=std::clamp(.89f+.075f*std::sin(stroke)+.06f*(near?1.f:0.f),.76f,1.f);
  Color tint=rgb(int(255*light),int(253*light),int(249*light));
  const float baseFore=owlMix(44.f,27.f,fold),baseUp=52-21*fold;
  std::array<Vector2,2> edge{};
  for(int j=0;j<=WingBands;++j){
   const float u=j/float(WingBands),outer=enemy_death::window((.936f-u)/.92f,.08f,.88f);
   const float twist=(owlMix(copper_owl_motion::WingRootTwist,copper_owl_motion::WingTipTwist,outer)
                     -copper_owl_motion::WingWristTwist*p.wrist*outer)*twistLoad*DEG2RAD;
   const float cs=std::cos(twist),sn=std::sin(twist);
   const Vector2 chord{baseFore*cs-baseUp*sn,baseUp*cs+baseFore*sn};
   const float arch=copper_owl_motion::RestArch[j];
   const std::array<Vector2,2> next={point(u,0,chord,arch),point(u,1,chord,arch)};
   if(j>0){
    insert(owlWings[face][j-1],{edge[0],next[0],next[1],edge[1]},tint);
    if(relief>0){
     auto tone=[&](int k,float rim){
      const float dim=.13f+rim-.022f*copper_owl_motion::RestArch[k]+.22f*std::max(0,k-6);
      return static_cast<unsigned char>(255*(1-relief*dim));
     };
     drawing.parts[drawing.count-1].light={tone(j-1,0),tone(j,0),tone(j,.25f),tone(j-1,.25f)};
    }
   }
   edge=next;
  }
 };
 const float nearSide=sy>=0?1.f:-1.f;
 wing(-nearSide,false);foot(-nearSide);foot(nearSide);
 // At either end of the turn, both shoulders emerge from under the breast feathers.
 // The near cover is drawn across the upper flank in profile.
 body();wing(nearSide,true);
 float support=0;
 if(state.fallSide!=0.f)support=7.f;
 else if(state.ground>0){
  for(int i=0;i<drawing.count;++i)for(auto uv:drawing.parts[i].cut->hull)
   support=std::max(support,owlPoint(drawing.parts[i],uv).y);
 }
 drawing.anchorY=owlMix(65.f,support,state.ground)+p.height;
 if(state.clawSupport>0){
  float toe=0,left=1e5f,right=-1e5f;
  for(int i=0;i<drawing.count;++i){
   const auto& part=drawing.parts[i];
   if(part.cut->body||part.cut->y!=600+OwlKnuckleRow)continue;
   for(auto uv:part.cut->hull){
    const auto at=owlPoint(part,uv);
    toe=std::max(toe,at.y);left=std::min(left,at.x);right=std::max(right,at.x);
   }
  }
  // Bank the breast back as both feet reach forward. Without this step
  // a side-on strike lands a full talon width beyond the marked point.
  const float offset=.5f*(left+right)*state.clawSupport;
  for(int i=0;i<drawing.count;++i)for(auto& pt:drawing.parts[i].xy)pt.x-=offset;
  drawing.breast.x-=offset;
  drawing.anchorY+=state.clawSupport*(toe-65.f);
 }
 return drawing;
}

constexpr std::array<Vector2,4> OwlUV={{{0,0},{1,0},{1,1},{0,1}}};
inline float owlCross(Vector2 a,Vector2 b,Vector2 c){return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);}
inline bool owlProbe(const OwlDrawing& drawing,Vector2 p){
 const int tri[2][3]={{0,1,2},{0,2,3}};
 for(int i=drawing.count-1;i>=0;--i){
  const auto& patch=drawing.parts[i];const auto& cut=*patch.cut;
  for(const auto& ix:tri){
   const auto a=patch.xy[ix[0]],b=patch.xy[ix[1]],c=patch.xy[ix[2]];
   const float d=owlCross(a,b,c);if(std::abs(d)<.00001f)continue;
   const float u=owlCross(p,b,c)/d,v=owlCross(a,p,c)/d,w=1-u-v;
   if(std::min({u,v,w})<0)continue;
   const float s=OwlUV[ix[0]].x*u+OwlUV[ix[1]].x*v+OwlUV[ix[2]].x*w;
   const float t=OwlUV[ix[0]].y*u+OwlUV[ix[1]].y*v+OwlUV[ix[2]].y*w;
   const int x=cut.x+std::clamp(int(s*cut.w),0,cut.w-1),y=cut.y+std::clamp(int(t*cut.h),0,cut.h-1);
   if((cut.body?owlMask:owlPartMask)[y*(cut.body?owl.width:owlParts.width)+x]>77)return true;
  }
 }
 return false;
}
inline void paintOwl(const OwlDrawing& drawing,float x,float y,float scale,Color ink){
 // RL_QUADS keeps texture bindings in raylib's 2D batch. Reorder mirrored or
 // foreshortened halves independently so winding never discards a wing in profile.
 auto draw=[&](const OwlPatch& patch,bool inFront,bool footShadow=false){
  const float split=patch.exposedFrom;
  if(inFront?split>=1:split<=0)return;
  const auto& cut=*patch.cut;
  const auto texture=cut.body?owl:owlParts;
  const Color color=footShadow?rgb(25,15,12,int(160*drawing.relief)):ink.a?ink:patch.tint;
  rlSetTexture(texture.id);rlBegin(RL_QUADS);rlColor4ub(color.r,color.g,color.b,color.a);
  auto triangle=[&](Vector2 a,Vector2 b,Vector2 c,Vector2 pa,Vector2 pb,Vector2 pc){
   if(owlCross(pa,pb,pc)>0){std::swap(b,c);std::swap(pb,pc);}
   auto vertex=[&](Vector2 uv,Vector2 at){
    if(!ink.a&&drawing.relief>0&&!footShadow){
     const int corner=uv.y>.5f?(uv.x>.5f?2:3):(uv.x>.5f?1:0);
     const auto lit=shade(color,patch.light[corner]/255.f);
     rlColor4ub(lit.r,lit.g,lit.b,lit.a);
    }
    if(footShadow){
     // The soft shadow stays near the plumage as the toes rise.
     const float row=cut.y-600+uv.y*cut.h;
     const float distance=std::clamp((row-OwlAnkleRow)/28.f,0.f,1.f);
     at.x+=drawing.relief*(.6f+2.6f*distance);
     at.y+=drawing.relief*(1.3f+13.f*distance);
     rlColor4ub(color.r,color.g,color.b,static_cast<unsigned char>(color.a*(1-.79f*distance)));
    }
    rlTexCoord2f((cut.x+uv.x*cut.w)/texture.width,(cut.y+uv.y*cut.h)/texture.height);
    rlVertex2f(x+at.x*scale,y+at.y*scale);
   };
   vertex(a,pa);vertex(b,pb);vertex(c,pc);vertex(c,pc);
  };
  const auto& [a,b,c,d]=OwlUV;
  if(split>=1||split<=0){
   const auto& q=patch.xy;
   triangle(a,b,c,q[0],q[1],q[2]);
   triangle(a,c,d,q[0],q[2],q[3]);
  }else{
   // Clip along a texture row. Split at the original diagonal so the UVs
   // remain identical on both sides of the feathers as the claws emerge.
   const Vector2 left{0,split},diagonal{split,split},right{1,split};
   auto clipped=[&](Vector2 u,Vector2 v,Vector2 w){
    triangle(u,v,w,owlPoint(patch,u),owlPoint(patch,v),owlPoint(patch,w));
   };
   if(inFront){
    clipped(diagonal,right,c);clipped(left,diagonal,c);clipped(left,c,d);
   }else{
    clipped(a,b,right);clipped(a,right,diagonal);clipped(a,diagonal,left);
   }
  }
  rlEnd();
 };
 for(int i=0;i<drawing.count;++i)draw(drawing.parts[i],false);
 if(drawing.feetOverBreast){
  if(!ink.a&&drawing.relief>0)for(int i=WingBands;i<WingBands+4;++i)draw(drawing.parts[i],true,true);
  for(int i=WingBands;i<WingBands+4;++i)draw(drawing.parts[i],true);
 }
 rlSetTexture(0);
}
inline bool owlActor(const Enemy& e,float x,float y,Color outline,const Vector2* probe,bool shadow,float size=1.f){
 if(!owl.id||!owlParts.id||size<=0)return false;
 const auto state=owlState(e);const auto drawing=owlDrawing(state);
 const float center=y-drawing.anchorY*size;
 if(probe)return owlProbe(drawing,{(probe->x-x)/size,(probe->y-center)/size});
 const auto paint=[&]{
  if(outline.a&&!shadow)for(Vector2 off:std::array<Vector2,4>{{{-2,0},{2,0},{0,-2},{0,2}}})
   paintOwl(drawing,x+off.x,center+off.y,size,outline);
  paintOwl(drawing,x,center,size,shadow?WHITE:BLANK);
 };
 if(shadow)paint();
 else{
  // Use the wing tips in this pose, not the owl's position on the ground.
  Vector2 low{x,center},high=low;
  for(int i=0;i<drawing.count;i++)for(auto p:drawing.parts[i].xy){
   const float u=x+p.x*size,v=center+p.y*size;
   low.x=std::min(low.x,u);low.y=std::min(low.y,v);
   high.x=std::max(high.x,u);high.y=std::max(high.y,v);
  }
  high.x+=4*size;high.y+=15*size; // Soft foot shadow.
  if(!actor_art::drawWithEdgeCoverage(outline,low,high,paint))paint();
 }
 if(!shadow&&!e.alive&&!summonedEnemyId(e.id)&&game.inRidge()&&e.loot[QuestLootSlot].kind==Kind::DawnShard){
  const float progress=e.deathProgress();
  if(progress>.73f){
   const float t=std::clamp((progress-.73f)/.25f,0.f,1.f);
   const float xx=x+(8+19*t)*size,yy=y-(55*(1-t*t)+3)*size;
   DrawEllipse(int(x+27*size),int(y),6*size,2*size,rgb(44,40,44,156));
   DrawCircleV({xx,yy},6*size,rgb(255,215,145,72));diamond(xx,yy,3.8f*size,7.3f*size,rgb(255,221,141));
  }
 }
 return false;
}
}
