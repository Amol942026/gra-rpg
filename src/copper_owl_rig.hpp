#pragma once
#include "generated/copper_owl_flight.hpp"
namespace ridge_art {
using OwlPose=copper_owl_motion::Pose;
inline float owlMix(float a,float b,float t){return a+(b-a)*t;}
inline OwlPose owlAdd(OwlPose a,OwlPose b,float t){
 return {a.stroke+b.stroke*t,a.wrist+b.wrist*t,a.sweep+b.sweep*t,a.fold+b.fold*t,
         a.pitch+b.pitch*t,a.grip+b.grip*t,a.height+b.height*t,a.bank+b.bank*t,
         a.leftLeg+b.leftLeg*t,a.rightLeg+b.rightLeg*t,a.toes+b.toes*t,
         a.surge+b.surge*t,a.neck+b.neck*t,a.tail+b.tail*t,
         a.leftSway+b.leftSway*t,a.rightSway+b.rightSway*t};
}
inline OwlPose owlBlend(OwlPose a,OwlPose b,float t){return owlAdd(a,owlAdd(b,a,-1),t);}
inline OwlPose owlSample(const copper_owl_motion::Clip& clip,float time){
 const float f=std::clamp(time,0.f,1.f)*60;
 const int i=int(f);return owlBlend(clip[i],clip[std::min(i+1,60)],f-i);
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
 // Two power strokes feed a short glide. All three join at the same authored
 // chest, wrist and foot pose. The feet lag independently of the wing phase.
 const float cycle=std::fmod(std::max(0.f,motion.idleTime)+std::abs(e.id%13)*.053f,2*BeatSeconds+GlideSeconds);
 auto beat=cycle<2*BeatSeconds?owlSample(Beat,std::fmod(cycle,BeatSeconds)/BeatSeconds):
                              owlSample(Glide,(cycle-2*BeatSeconds)/GlideSeconds);
 // Screen roll reverses between an approaching and a receding owl. In
 // profile the inside of a level turn lies in depth, not across the screen.
 beat.bank-=motion.turnLean*14.f*std::cos(owlYaw(motion));
 beat.leftLeg+=motion.turnLean*3.f;beat.rightLeg-=motion.turnLean*3.f;
 OwlPose p=beat;
 switch(e.owlFlight){
 case Flight::Watch:
  if(e.owlWhistled&&e.owlCooldown>ridge::OwlCooldown-ridge::OwlRecovery){
   const float k=(ridge::OwlCooldown-e.owlCooldown)/ridge::OwlRecovery;
   p=owlBlend(owlSample(Recover,k),beat,enemy_death::window(k,.66f,1.f));
  }
  break;
 case Flight::Rise:p=owlBlend(beat,owlSample(Rise,t),enemy_death::window(t,0,.24f));break;
 case Flight::Above:p=owlSample(High,t);break;
 case Flight::Dive:p=owlSample(Dive,t);break;
 case Flight::Exposed:{
  const auto stunned=owlSample(Exposed,t);
  p=owlBlend(owlSample(Dive,intercepted),stunned,enemy_death::window(e.owlClock,0,.26f));
  p=owlBlend(p,beat,enemy_death::window(t,.85f,1.f));break;
 }
 }
 if(e.owlFlight==Flight::Rise||e.owlFlight==Flight::Above){
  const float entering=enemy_death::window(t,0,.24f);
  const float leaving=1-enemy_death::window(t,.48f,1.f);
  p.bank=(e.id&1?1.f:-1.f)*(e.owlFlight==Flight::Rise?17.f*entering:17.f*leaving);
 }
 if(flash>0){
  auto hurt=owlSample(Hurt,1-flash/enemyHitRecovery(CopperOwl));
  const float side=e.hitDirection.x-e.hitDirection.y;
  hurt.bank*=side<0?-1.f:1.f;
  p=owlAdd(p,hurt,1);
 }
 return p;
}
struct OwlState {OwlPose pose;float yaw,ground,fallen;};
inline OwlState owlState(const Enemy& e){
 using namespace copper_owl_motion;
 const bool replica=summonedEnemyId(e.id);
 const auto& motion=e.dying()?e.deathMotion:e.animation;
 float yaw=owlYaw(motion);
 const float elapsed=e.deathProgress();
 float ground=e.owlFlight==ridge::Flight::Exposed?
    enemy_death::window(e.owlClock,.12f,.29f)*(1-enemy_death::window(e.owlClock/ridge::Land,.85f,1.f)):0;
 if(e.alive){
  const float at=e.owlFlight==ridge::Flight::Exposed?ridge::diveFraction(e.pos,e.owlFrom,e.owlTarget):0;
  return {owlLivePose(e,motion,e.flash,at),yaw,ground,0};
 }
 auto p=owlSample(replica?Fall:Release,elapsed);
 if(replica){
  const float beat= ridge_residents::track(highland_motion::OwlCatch,elapsed);
  p.wrist-=18*beat;p.stroke+=10*beat;p.neck-=7*beat;p.tail+=9*beat;
  p.leftLeg-=7*beat;p.rightLeg+=6*beat;
 }
 const float side=e.deathScreenSide()<0?-1.f:1.f;
 p.bank*=side;
 if(!replica){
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
 ground+=enemy_death::window(elapsed,.40f,enemy_death::groundContact(CopperOwl));
 return {p,yaw,std::min(1.f,ground),replica?enemy_death::window(elapsed,.38f,enemy_death::groundContact(CopperOwl)):0.f};
}

// Each patch carries a single exposure of the painted material. The ramp along the
// wing bends at the wrist, while both arm covers remain pinned to the same chest.
struct OwlPatch {
 const OwlCut* cut;
 std::array<Vector2,4> xy;
 Color tint;
};
struct OwlDrawing {
 std::array<OwlPatch,2*WingBands+4+2*OwlBodyBands> parts{};
 int count=0;float anchorY=0;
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
 // After a wing meets the ground, the long axis also settles along the snow.
 // Keep that ground inclination out of the sideways roll during flight.
 const float settleAngle=std::copysign(23.f*state.fallen,p.bank);
 struct Axes{
  Vector2 across,down;
  Vector2 at(float x,float y)const{return {x*across.x+y*down.x,x*across.y+y*down.y};}
 };
 auto axes=[&](float pitch,float bank){
  const float angle=(pitch*fx*(1-state.fallen)+bank+settleAngle)*DEG2RAD;
  const float cs=std::cos(angle),sn=std::sin(angle);
  const float tall=1-.72f*std::abs(fy)*(1-std::cos(pitch*DEG2RAD));
  return Axes{{cs,sn},{-tall*sn,tall*cs}};
 };
 const auto chest=axes(p.pitch,p.bank);
 const Vector2 drift{p.surge*fx,p.surge*fy*ActorGroundSquash};
 auto local=[&](float x,float y){
  const auto a=chest.at(x,y);return Vector2{drift.x+a.x,drift.y+a.y};
 };
 auto joint=[&](float radius,float forward,float down){
  return local(radius*sx+forward*fx,(radius*sy+forward*fy)*ActorGroundSquash+down);
 };
 OwlDrawing drawing;
 auto insert=[&](const OwlCut& cut,const std::array<Vector2,4>& points,Color color){
  drawing.parts[drawing.count++]={&cut,points,color};
 };
 const int nearest=std::clamp(int(std::lround(std::abs(yaw)*OwlHalfTurns/PI)),0,OwlHalfTurns);
 float bodyBottom=0;
 if(state.fallen>0){
  for(auto uv:owlBodies[nearest].hull)
   bodyBottom=std::max(bodyBottom,local((uv.x-.5f)*(fx<0?-73.f:73.f),uv.y*110-40).y);
 }
 auto body=[&]{
  const float width=fx<0?-73.f:73.f;
  if(p.neck==0&&p.tail==0){
   const float l=-width*.5f,r=-l;
   insert(owlBodies[nearest],{local(l,-40),local(r,-40),local(r,70),local(l,70)},WHITE);
   return;
  }
  // One continuous exposure: keep the face, armour and tail rigid and blend
  // only through the short feathered collar and the base of the tail.
  const auto& rows=copper_owl_motion::BodyRows;
  const auto head=axes(p.pitch+p.neck,p.bank*(1-.24f*std::clamp(-p.neck/32,0.f,1.f)));
  const auto tail=axes(p.pitch+p.tail,p.bank);
  auto rowY=[](int row){return row*110.f/224-40;};
  const float neckY=rowY(copper_owl_motion::NeckRow),tailY=rowY(copper_owl_motion::TailRow);
  const auto neckPivot=local(0,neckY),tailPivot=local(0,tailY);
  std::array<Vector2,3> previous{};
  for(int r=0;r<=OwlBodyBands;++r){
   std::array<Vector2,3> edge;
   const float y=rowY(rows[r]);
   const float neckWeight=1-enemy_death::window(rows[r],copper_owl_motion::NeckStart,copper_owl_motion::NeckEnd);
   const float tailWeight=enemy_death::window(rows[r],copper_owl_motion::TailStart,copper_owl_motion::TailEnd);
   for(int c=0;c<3;++c){
    const float x=(c-1)*width*.5f;
    auto at=local(x,y);
    if(neckWeight>0){
     const auto end=head.at(x,y-neckY);
     at={owlMix(at.x,neckPivot.x+end.x,neckWeight),owlMix(at.y,neckPivot.y+end.y,neckWeight)};
    }else if(tailWeight>0){
     const auto end=tail.at(x,y-tailY);
     at={owlMix(at.x,tailPivot.x+end.x,tailWeight),owlMix(at.y,tailPivot.y+end.y,tailWeight)};
    }
    edge[c]=at;
   }
   if(r>0)for(int c=0;c<2;++c)
    insert(owlBreastPanels[nearest][r-1][c],{previous[c],previous[c+1],edge[c+1],edge[c]},WHITE);
   previous=edge;
  }
 };
 auto foot=[&](float side){
  const auto root=joint((10+3*p.grip)*side,9,43);
  const float sideView=std::asin(std::min(1.f,std::abs(fx)))/(PI*.5f);
  const int face=int(std::lround(24*sideView));
  const float xSign=fx<0?-1.f:1.f;
  const float shin=(side<0?p.leftLeg:p.rightLeg)*DEG2RAD;
  const float toes=shin+p.toes*DEG2RAD;
  const float tucked=-std::copysign(side*sy<0?70.f:54.f,p.bank);
  const float bank=owlMix(p.bank*.34f,tucked,state.fallen)*DEG2RAD;
  const float c=std::cos(bank),s=std::sin(bank);
  // The shin hangs from the hip. The toe fan hinges on the *same* knuckle row
  // as the shin in every view; pitching the breast no longer drives the toes.
  const float sway=(side<0?p.leftSway:p.rightSway)*DEG2RAD;
  auto axis=[&](float angle,float lateral){
   const float f=std::sin(angle)*std::cos(lateral),out=side*(.10f+.085f*p.grip)+std::sin(lateral);
   return Vector2{f*fx+out*sx,std::cos(angle)*std::cos(lateral)+(f*fy+out*sy)*ActorGroundSquash};
  };
  const auto upper=axis(shin,sway),lower=axis(toes,sway*.76f);
  auto point=[&](float u,float row){
   constexpr float ankle=16.f,scale=1.08f;
   const float shank=(std::min(row,float(OwlKnuckleRow))-ankle)*scale;
   const float digits=std::max(row-OwlKnuckleRow,0.f)*scale;
   const float spread=.85f+.18f*p.grip*enemy_death::window(row,OwlKnuckleRow,48.f);
   const float cross=(40*u-owlAnkleX[face])*spread*xSign;
   const float dx=cross+shank*upper.x+digits*lower.x,dy=shank*upper.y+digits*lower.y;
   Vector2 at{root.x+dx*c-dy*s,root.y+dx*s+dy*c};
   if(state.fallen>0)at.y=owlMix(at.y,std::min(at.y,bodyBottom-1),state.fallen);
   return at;
  };
  const Color shade=side*sy<0?rgb(223,215,203):WHITE;
  for(int part=0;part<2;++part){
   const float top=part?OwlKnuckleRow:0,bottom=part?64:OwlKnuckleRow;
   insert(owlClaws[face][part],{point(0,top),point(1,top),point(1,bottom),point(0,bottom)},shade);
  }
 };
 auto wing=[&](float side,bool near){
  const float fold=std::clamp(p.fold,0.f,1.f);
  const auto root=joint(14.5f*side,-1,1);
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
  auto point=[&](float u,float v,Vector2 chordAxis){
   const float reach=(.936f-u)/.92f,arm=std::min(.44f,reach)*108,hand=std::max(0.f,reach-.44f)*108;
   const float chord=v-.50f+.32f*reach;
   const float spread=side*(arm*armSide+hand*tipSide+chord*owlMix(3.f,16.f,fold));
   const float fore=arm*armFore+hand*tipFore-chord*chordAxis.x;
   const float up=arm*armLift+hand*tipLift-chord*chordAxis.y;
   const float dx=spread*sx+fore*fx,dy=(spread*sy+fore*fy)*ActorGroundSquash-up;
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
   if(state.fallen>0){
    // A fallen wing bears on the snow with its feather edges. It cannot prop
    // up the breast. The upper and lower wings splay into different footprints.
    const float r=std::clamp(reach,0.f,1.f),contact=enemy_death::ease(r*2);
    const float tail=p.bank<0?1.f:-1.f;
    const float tx=root.x+tail*((near?59.f:47.f)*reach+(near?19.f:-16.f)*chord);
    const float ty=owlMix(root.y,bodyBottom-(near?7.f:15.f),contact)
                  +chord*(near?18.f:14.f)*contact-std::sin(PI*r)*(near?3.f:8.f);
    at={owlMix(at.x,tx,state.fallen),owlMix(at.y,std::min(bodyBottom,ty),state.fallen)};
   }
   return at;
  };
  const float underside=.34f+std::sin(stroke)*(.46f+.17f*side*sy)-.26f*fold;
  const int face=int(std::lround(8*std::clamp(underside,0.f,1.f)));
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
   const std::array<Vector2,2> next={point(u,0,chord),point(u,1,chord)};
   if(j>0)insert(owlWings[face][j-1],{edge[0],next[0],next[1],edge[1]},tint);
   edge=next;
  }
 };
 const float nearSide=sy>=0?1.f:-1.f;
 wing(-nearSide,false);foot(-nearSide);foot(nearSide);
 // At either end of the turn, both shoulders emerge from under the breast feathers.
 // The near cover is drawn across the upper flank in profile.
 body();wing(nearSide,true);
 float support=0;
 if(state.ground>0){
  for(int i=0;i<drawing.count;++i)for(auto uv:drawing.parts[i].cut->hull)
   support=std::max(support,owlPoint(drawing.parts[i],uv).y);
 }
 drawing.anchorY=owlMix(65.f,support,state.ground)+p.height;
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
 constexpr int triangles[2][3]={{0,1,2},{0,2,3}};
 for(int i=0;i<drawing.count;++i){
  const auto& patch=drawing.parts[i];const auto& cut=*patch.cut;
  const auto texture=cut.body?owl:owlParts;Color color=ink.a?ink:patch.tint;
  rlSetTexture(texture.id);rlBegin(RL_QUADS);rlColor4ub(color.r,color.g,color.b,color.a);
  for(const auto& face:triangles){
   const bool reverse=owlCross(patch.xy[face[0]],patch.xy[face[1]],patch.xy[face[2]])>0;
   const int b=face[reverse?2:1],c=face[reverse?1:2];
   for(int k:std::array<int,4>{face[0],b,c,c}){
    const auto uv=OwlUV[k],at=patch.xy[k];
    rlTexCoord2f((cut.x+uv.x*cut.w)/texture.width,(cut.y+uv.y*cut.h)/texture.height);
    rlVertex2f(x+at.x*scale,y+at.y*scale);
   }
  }
  rlEnd();
 }
 rlSetTexture(0);
}
inline bool owlActor(const Enemy& e,float x,float y,Color outline,const Vector2* probe,bool shadow,float size=1.f){
 if(!owl.id||!owlParts.id||size<=0)return false;
 const auto state=owlState(e);const auto drawing=owlDrawing(state);
 const float center=y-drawing.anchorY*size;
 if(probe)return owlProbe(drawing,{(probe->x-x)/size,(probe->y-center)/size});
 if(outline.a&&!shadow)for(Vector2 off:std::array<Vector2,4>{{{-2,0},{2,0},{0,-2},{0,2}}})
  paintOwl(drawing,x+off.x,center+off.y,size,outline);
 paintOwl(drawing,x,center,size,shadow?WHITE:BLANK);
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
