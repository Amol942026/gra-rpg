#pragma once
#include "generated/scout_motion.hpp"
#include "hero_carry.hpp"
#include "generated/sun_wind.hpp"

namespace ember::scout_gesture {
using namespace hero_motion;
template<class T,size_t N>
inline T sample(const T (&keys)[N],float progress){
 const float time=std::clamp(progress,0.f,1.f)*(N-1);
 const auto frame=std::min(size_t(time),N-2);
 const float u=time-frame;
 auto lerp=[&](float T::* channel){return keys[frame].*channel*(1-u)+keys[frame+1].*channel*u;};
 if constexpr(std::is_same_v<T,scout_keys::Stride>){
  return {lerp(&T::side),lerp(&T::reach),lerp(&T::lift),lerp(&T::roll),lerp(&T::pitch)};
 }else{
  return {lerp(&T::weight),lerp(&T::yaw),lerp(&T::pitch),
          lerp(&T::rx),lerp(&T::ry),lerp(&T::rz),lerp(&T::lx),lerp(&T::ly),lerp(&T::lz),lerp(&T::tip)};
 }
}
inline void body(Pose& pose,const scout_keys::Cast& k,bool jab=false){
 const float turn=jab?-k.yaw:k.yaw;
 bend(pose,data::Spine,mul(axisAngle({0,0,1},turn),axisAngle({1,0,0},k.pitch)));
 bend(pose,data::Head,mul(axisAngle({0,0,1},-.78f*turn),axisAngle({1,0,0},-.65f*k.pitch)));
 pose.bind();
}
inline void looseHand(Pose& pose,bool left,float swing,float run){
 // The wrist hangs just outside the belt. The elbow flexes into the run.
 const float s=left?-1.f:1.f,step=s*swing;
 const Vec goal{s*(18.1f+.7f*run),1.6f+step*(9+6*run)+run*3,
                28.1f+step*step*3+run*(6+4*step)};
 const Quat wrist=mul(pose.skin[data::Spine].q,axisAngle({0,0,1},s*75));
 hero_carry::placeGrip(pose,left,pose.point(data::Spine,goal),pose.vector(data::Spine,{s*.33f,-1,-.38f}),wrist);
}
// Follow the planted foot with the opposite arm. Rotate the two rigid
// segments separately so that the elbow never flips as the wrist passes the belt.
inline void runArm(Pose& pose,bool left,float phase,float weight){
 if(weight<=0)return;
 const auto upper=left?data::UpperArmL:data::UpperArmR,fore=left?data::ForearmL:data::ForearmR;
 const auto hand=left?data::HandL:data::HandR;
 const float t=phase-std::floor(phase),side=left?-1.f:1.f;
 const float swing=sun_wind::at(sun_wind::armSwing,t);
 const float flex=sun_wind::at(sun_wind::armBend,t);
 const float forward=(swing+49.f)/71.f;
 auto align=[&](int joint,int tip,float pitch,float lateral){
  const Vec down=rotate(axisAngle({0,1,0},-side*lateral),{0,0,-1});
  const Vec target=pose.vector(data::Spine,rotate(axisAngle({1,0,0},pitch),down));
  const Vec current=pose.world[tip].p-pose.world[joint].p;
  bend(pose,joint,mix({},fromTo(current,target),weight));
 };
 align(upper,fore,swing,12.f-4.f*forward);
 align(fore,hand,swing+flex,-3.f-11.f*forward);
 const auto palm=mul(pose.skin[data::Spine].q,mul(axisAngle({1,0,0},swing+flex-8),
                   mul(axisAngle({0,0,1},side*75),restRotation(hand))));
 pose.world[hand].q=mix(pose.world[hand].q,palm,weight);
 pose.bind();
}
// Rotate each segment into its solved pose. A linear blend of wrist positions
// would shorten the arm and detach the held item during the follow-through.
inline void reach(Pose& pose,bool left,Vec local,float weight,float pitch,bool occupied,float drive=0){
 if(weight<=0)return;
 const auto upper=left?data::UpperArmL:data::UpperArmR,fore=left?data::ForearmL:data::ForearmR;
 const auto hand=left?data::HandL:data::HandR;
 const auto base=occupied?pose.skin[hand].q:pose.skin[data::Spine].q;
 const auto tip=axisAngle({1,0,0},pitch);
 Pose target=pose;
 hero_carry::placeGrip(target,left,pose.point(data::Spine,local),
     pose.vector(data::Spine,{left?-1.f:1.f,-.62f,-1.45f}),mul(tip,base),.15f-.143f*drive);
 for(auto joint:{upper,fore,hand}){
  auto delta=mul(target.world[joint].q,conjugate(pose.world[joint].q));
  bend(pose,joint,mix({},delta,weight));
 }
 pose.bind();
}
inline void rightJab(Pose& pose,const scout_keys::Cast& k){
 // Protract the shoulder as the hand moves past the chest. Advance the
 // whole chain together, then solve the elbow with fixed segment lengths.
 const float drive=ease((k.ry-15.f)/14.8f);
 const Vec shift=pose.vector(data::Spine,{-.8f,3.55f,.52f})*drive;
 for(auto joint:{data::UpperArmR,data::ForearmR,data::HandR,data::Weapon})
  pose.world[joint].p=pose.world[joint].p+shift;
 reach(pose,false,{k.rx,k.ry,k.rz},k.weight,0,false,drive);
}
// In the older rig +r projects to the viewer's right when facing the
// camera. Retarget the unarmed stance in the chest frame, so the fighter's
// right fist stays on his anatomical right throughout a turn. Apply this
// before drawing equipment and shadows, including during idle and recovery.
inline void unarmedStance(Pose& pose,Transform* shield){
 const auto chest=pose.skin[data::Spine];
 const auto inverse=conjugate(chest.q);
 auto point=[&](Vec p){
  auto local=rotate(inverse,p-chest.p);
  return chest.p+rotate(chest.q,{-local.x,local.y,local.z});
 };
 auto orientation=[&](Quat q){
  const auto local=mul(inverse,q);
  return mul(chest.q,{local.w,local.x,-local.y,-local.z});
 };
 auto transfer=[&](Bone to,Bone from){
  pose.world[to]={point(pose.skin[from].p),mul(orientation(pose.skin[from].q),restRotation(to))};
 };
 for(int i=0;i<3;i++){
  const auto a=Bone(data::UpperArmL+i),b=Bone(data::UpperArmR+i);
  transfer(a,b);transfer(b,a);
  pose.bindBone(a);pose.bindBone(b);
 }
 if(shield)*shield={point(shield->p),orientation(shield->q)};
}
}
