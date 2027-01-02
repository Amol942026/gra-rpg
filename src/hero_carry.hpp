#pragma once
#include "hero_motion.hpp"
#include "hero_quiver.hpp"
#include "generated/shield_guard_data.hpp"
#include "sword_pose.hpp"
namespace ember::hero_carry {
// Equipment needs a carrying grip: a free wrist swing can put an upright
// blade through the elbow even when it clears the head and breastplate.
inline void placeGrip(hero_motion::Pose& pose,bool left,hero_motion::Vec target,hero_motion::Vec pole,
                      hero_motion::Quat orientation,float elbowSlack=.15f){
 using namespace hero_motion;
 int upper=left?data::UpperArmL:data::UpperArmR,fore=left?data::ForearmL:data::ForearmR,hand=left?data::HandL:data::HandR;
 Vec shoulder=pose.world[upper].p;
 auto arm=sword_pose::solveArm({shoulder.x,shoulder.y,shoulder.z},{target.x,target.y,target.z},{pole.x,pole.y,pole.z},elbowSlack);
 Vec elbow{arm.elbow.r,arm.elbow.f,arm.elbow.z},wrist{arm.hand.r,arm.hand.f,arm.hand.z};
 attach(pose,upper,shoulder,elbow,restHead(fore));
 attach(pose,fore,elbow,wrist,restHead(hand));
 pose.world[hand]={wrist,mul(orientation,restRotation(hand))};
 if(!left)pose.world[data::Weapon]={wrist,mul(orientation,restRotation(data::Weapon))};
 pose.bind();
}
inline void grip(hero_motion::Pose& pose,bool left,float width,hero_motion::Quat orientation,hero_motion::Vec elbowPole){
 using namespace hero_motion;
 int hand=left?data::HandL:data::HandR;
 float side=left?-1.f:1.f;
 Vec local=rotate(conjugate(pose.skin[data::Spine].q),pose.world[hand].p-pose.world[data::Spine].p)+restHead(data::Spine);
 // A bent elbow and a grip in front of the ribs allow a near-upright weapon.
 local.x=side*std::max(side*local.x,width);
 local.y=std::clamp(local.y*.8f+14,8.f,24.f);
 local.z=std::clamp(local.z+6,42.f,50.f);
 placeGrip(pose,left,pose.point(data::Spine,local),pose.vector(data::Spine,elbowPole),orientation);
}
inline constexpr float ShieldOffset=7.f,ShieldRimDepth=3.2f;
template<size_t N>inline shield_guard::Key guardKey(const shield_guard::Key (&keys)[N],float phase){
 const float frame=std::clamp(phase,0.f,1.f)*(N-1);
 const auto i=std::min(size_t(frame),N-2);
 const float t=frame-i;
 const auto a=keys[i],b=keys[i+1];
 return {a.right+(b.right-a.right)*t,a.forward+(b.forward-a.forward)*t,
         a.height+(b.height-a.height)*t,a.pitch+(b.pitch-a.pitch)*t};
}
inline void shield(hero_motion::Pose& pose,float raise=0,float recoil=0){
 using namespace hero_motion;
 auto pelvis=pose.skin[data::Pelvis].q;
 Vec swing=rotate(conjugate(pelvis),pose.world[data::HandL].p-pose.world[data::Pelvis].p)+restHead(data::Pelvis);
 // The scabbard follows the pelvis. Use that frame for clearance and retain
 // a shortened forward/back swing in the wrist within the arm's reach.
 Vec guard{-19.f+std::clamp((swing.x+19)*.25f,-2.f,2.f),
           17.5f+std::clamp(swing.y*.27f,-2.5f,3.f),
           42.f+std::clamp((swing.z-37)*.45f,-3.f,4.f)};
 if(raise>0){
  // Dampen the walking swing as the arm braces. Keep the handle attached to the wrist.
  const auto lift=guardKey(shield_guard::lift,raise),hit=guardKey(shield_guard::recoil,1-recoil);
  const float brace=ease(raise);
  guard=guard*(1-brace)+Vec{-19,17.5f,42}*brace
        +Vec{lift.right,lift.forward,lift.height}+Vec{hit.right,hit.forward,hit.height}*brace;
  pelvis=mul(pelvis,mul(axisAngle({0,0,1},-6*brace),axisAngle({1,0,0},lift.pitch+hit.pitch*brace)));
 }
 placeGrip(pose,true,pose.point(data::Pelvis,guard),pose.vector(data::Pelvis,{-.85f,-1,.1f}),pelvis);
}
inline hero_motion::Quat bladeOrientation(hero_motion::Vec axis,hero_motion::Vec across){
 using namespace hero_motion;
 const auto blade=sword_pose::idleBlade(0);
 const Quat align=fromTo({blade.r,blade.f,blade.z},axis);
 const Vec initial=rotate(align,{1,0,0});
 const Vec cross{initial.y*across.z-initial.z*across.y,
                 initial.z*across.x-initial.x*across.z,
                 initial.x*across.y-initial.y*across.x};
 const float sinRoll=axis.x*cross.x+axis.y*cross.y+axis.z*cross.z;
 const float cosRoll=initial.x*across.x+initial.y*across.y+initial.z*across.z;
 return mul(axisAngle(axis,std::atan2(sinRoll,cosRoll)*180/sword_pose::Pi),align);
}
inline void melee(hero_motion::Pose& pose,float weight=1){
 using namespace hero_motion;
 weight=std::clamp(weight,0.f,1.f);if(weight<=0)return;
 auto originalHand=pose.world[data::HandR],originalFore=pose.world[data::ForearmR],originalWeapon=pose.world[data::Weapon];
 constexpr float lateral=6*3.14159265358979323846f/180;
 Quat orientation=mul(pose.skin[data::Spine].q,axisAngle({0,1,0},6));
 grip(pose,false,24,orientation,{.35f,-1,.12f});
 // Clearance changes forward pitch, rather than pushing the blade farther
 // sideways. Keep the crossguard across the forearm's plane as well.
 Vec wrist=pose.world[data::HandR].p,fore=pose.world[data::ForearmR].p-wrist;
 fore=fore*(1/std::max(.00001f,length(fore)));
 Vec localFore=rotate(conjugate(pose.skin[data::Spine].q),fore);
 float up=localFore.x*std::sin(lateral)+localFore.z*std::cos(lateral);
 float pitch=75.5297f*3.14159265358979323846f/180;
 if(up>0&&localFore.y<0)pitch=std::min(pitch,std::atan2(-localFore.y,up));
 Vec axis=pose.vector(data::Spine,{std::sin(lateral)*std::sin(pitch),std::cos(pitch),std::cos(lateral)*std::sin(pitch)});
 const Vec guard{fore.y*axis.z-fore.z*axis.y,fore.z*axis.x-fore.x*axis.z,fore.x*axis.y-fore.y*axis.x};
 orientation=bladeOrientation(axis,guard);
 Quat handRotation=mul(orientation,restRotation(data::HandR)),weaponRotation=mul(orientation,restRotation(data::Weapon));
 if(weight<1){
  // Fade the carrying correction at attack entry/recovery while solving
  // the arm again, rather than stretching its segments by blending points.
  Vec shoulder=pose.world[data::UpperArmR].p,target=originalHand.p*(1-weight)+wrist*weight;
  Vec pole=(originalFore.p-shoulder)*(1-weight)+(pose.world[data::ForearmR].p-shoulder)*weight;
  auto arm=sword_pose::solveArm({shoulder.x,shoulder.y,shoulder.z},{target.x,target.y,target.z},{pole.x,pole.y,pole.z});
  Vec elbow{arm.elbow.r,arm.elbow.f,arm.elbow.z};wrist={arm.hand.r,arm.hand.f,arm.hand.z};
  attach(pose,data::UpperArmR,shoulder,elbow,restHead(data::ForearmR));attach(pose,data::ForearmR,elbow,wrist,restHead(data::HandR));
  handRotation=mix(originalHand.q,handRotation,weight);weaponRotation=mix(originalWeapon.q,weaponRotation,weight);
 }
 pose.world[data::HandR]={wrist,handRotation};pose.world[data::Weapon]={wrist,weaponRotation};pose.bind();
}
inline void strikeGrip(hero_motion::Pose& pose,float progress){
 melee(pose,1-hero_motion::ease(progress/.12f)*hero_motion::ease((1-progress)/.20f));
}
inline void bow(hero_motion::Pose& pose){
 using namespace hero_motion;
 // Keep the stave facing forward and move the elbow inside the bow's plane.
 const Quat carry=axisAngle({0,1,0},6);
 grip(pose,hero_quiver::BowHand==data::HandL,24,mul(pose.skin[data::Spine].q,carry),{-.65f,-1,.12f});
}
}
