#pragma once
// Included inside volcano_actors after the articulated strike and turn helpers.
namespace basalt_walk {
inline varkhor_step::Pose sample(float phase){
 constexpr int count=int(std::size(varkhor_step::keys));
 const float frame=(phase-std::floor(phase))*count;
 const int i=int(frame)%count;
 const auto& a=varkhor_step::keys[i];const auto& b=varkhor_step::keys[(i+1)%count];
 const auto mix=[t=frame-std::floor(frame)](float u,float v){return u+(v-u)*t;};
 return {mix(a.travel,b.travel),mix(a.lift,b.lift),mix(a.pitch,b.pitch),
         mix(a.shift,b.shift),mix(a.drop,b.drop),mix(a.roll,b.roll),
         mix(a.drive,b.drive),mix(a.raise,b.raise),mix(a.swing,b.swing)};
}
inline int frame(ActorFacing d){
 const int i=int(std::lround(std::atan2(d.x,d.y)*(80.f/AnimationPi)));
 return (i+160)%160;
}
using Socket=varkhor_shoulders::Socket;
inline Socket socket(ActorFacing d,int arm){
 constexpr int n=int(std::size(varkhor_shoulders::keys));
 static_assert(n==160);
 const float yaw=std::atan2(d.x,d.y)*(n/(2*AnimationPi));
 const int base=int(std::floor(yaw));
 const auto& a=varkhor_shoulders::keys[(base+n)%n][arm-4];
 const auto& b=varkhor_shoulders::keys[(base+n+1)%n][arm-4];
 auto interpolate=[t=yaw-base](float x,float y){return x+t*(y-x);};
 return {interpolate(a.x,b.x),interpolate(a.y,b.y),interpolate(a.depth,b.depth),
         interpolate(a.angle,b.angle),interpolate(a.width,b.width),interpolate(a.length,b.length)};
}
struct Step {
 ActorFacing d;
 float moving,pivot,breath,lean;
 varkhor_step::Pose left,right;
 Step(ActorFacing look,const AnimationState& state):
  d(look),moving(state.moveBlend),pivot((1-moving)*std::abs(state.turnLean)),
  breath(std::sin(state.idleTime*2.7f)*(1-moving)),lean(state.turnLean),
  left(sample(state.phase)),right(sample(state.phase+.5f)){}
 Part plate(int p,const AnimationState& state) const{
  Part k{};
  const float flank=(p==1||p==4)?-1.f:1.f;
  const auto& beat=flank<0?left:right;
  const float profile=d.x*d.x;
  if(p==1||p==2){
   const auto turn=sample(state.pivotPhase+(p==1?0.f:.5f));
   const float reach=moving*beat.travel;
   k.pivot={p==1?50.5f:77.f,103};
   k.shift={d.x*reach-5.8f*flank*profile+turn.travel*pivot*.26f,
            d.y*reach*ActorGroundSquash-moving*beat.lift-turn.lift*pivot*.76f-flank*d.x*1.6f};
   k.angle=d.x*beat.pitch*moving+lean*turn.pitch*.35f;
   return k;
  }
  // The root and shoulders share a centre of rotation throughout the turn.
  k.pivot={64,86};
  k.shift={left.shift*moving+1.4f*lean+1.9f*d.x*moving,
           left.drop*moving-.72f*breath};
  k.angle=left.roll*moving+2.3f*lean+1.2f*d.x*moving;
  if(p==0){
   k.angle*=.62f;k.shift.x-=6.f*d.x;
   k.scaleX=1-.1f*profile;
  }else{
   k.shift.x+=d.x*2.7f;
   k.scaleX=1.f-.115f*profile;
  }
  return k;
 }
 // Register the arm on the final, transformed chest. A step, a turn and
 // an attack can change the chest in the same frame.
 Part arm(int p,const Part& chest,const Socket& joint,float skill,int punch,
          varkhor_motion::Key action,const Vector2* target) const{
  const auto& beat=p==4?left:right;
  const float flank=p==4?-1.f:1.f;
  const float gait=(1-skill)*moving;
  const float reach=punch==p?action.handReach*skill:0.f;
  const auto pivot=varkhor_punch::binding(p).shoulder;
  Vector2 shoulder{joint.x*chest.scaleX,joint.y*chest.scaleY};
  if(punch==p){
   // The shoulder follows the lunge and turns inward for a frontal hit.
   shoulder.x+=d.x*(action.shoulder*skill+reach*4.f)-joint.x*.47f*reach;
   shoulder.y+=d.y*reach*4.f-action.shoulderLift*skill;
  }
  const auto offset=varkhor_punch::Arm::rotate(shoulder,chest.angle*DEG2RAD);
  Part k{};
  k.pivot=pivot;
  k.shift={chest.pivot.x+chest.shift.x+offset.x-pivot.x,
           chest.pivot.y+chest.shift.y+offset.y-pivot.y};
  const float raised=punch==p?skill*action.lateralRaise:0.f;
  const float walking=joint.angle+flank*breath*1.25f-d.x*beat.swing*gait*.94f;
  k.angle=chest.angle+walking*(1-raised);
  k.scaleX=turn_art::mix(joint.width,1,raised);
  k.scaleY=turn_art::mix(joint.length*(1+gait*(d.y*beat.drive*3.35f-beat.raise*.72f)/37),1,raised);
  if(p==punch&&raised>0){
   Vector2 local{};
   if(target){
    const Vector2 v{target->x-(pivot.x-64+k.shift.x),target->y-(pivot.y-115+k.shift.y)};
    local=varkhor_punch::Arm::rotate(v,-chest.angle*DEG2RAD);
   }
   const auto pose=varkhor_punch::followFist(p,d.x,d.y,action.handReach,action.handLift,raised,
                                            target?&local:nullptr);
   k.angle+=pose.upper;
   k.elbow=pose.lower;
  }else if(punch>=4)k.angle+=flank*action.left*skill;
  else if(skill>0){
   const float lift=(p==4?action.left:action.right);
   k.angle+=(d.y*lift-d.x*std::abs(lift)*.72f)*skill;
  }
  return k;
 }
};
}
