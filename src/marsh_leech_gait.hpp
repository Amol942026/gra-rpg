#pragma once
#include "animation.hpp"
#include "entity_info.hpp"
#include <array>

namespace ember::marsh_leech {
constexpr float FrontPlant=.375f;
constexpr float BiteWindup=.50f,BiteRecovery=.36f,BiteBurst=.13f,BiteSpeed=7.1f,BiteContact=1.08f;
constexpr float PaintScale=1.51f*(MarshLeechVisualHeight*.92f/66.f);
constexpr int Rings=19;

inline float ease(float value){
 const float t=std::clamp(value,0.f,1.f);
 return t*t*(3.f-2.f*t);
}

inline ActorFacing project(float forward,float lateral,ActorFacing axis){
 return {forward*axis.x-lateral*axis.y,
         ActorGroundSquash*(forward*axis.y+lateral*axis.x)};
}

inline float reach(float phase){return ease(phase/FrontPlant);}
inline float pull(float phase){return ease((phase-FrontPlant)/(1.f-FrontPlant));}

inline ActorFacing lerp(ActorFacing a,ActorFacing b,float t){
 return {a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t};
}
// Keep the fixed part of each ring in local coordinates. Evaluating a
// crawl used to repeat the power and the rest-pose sines every tick.
struct RingShape {
 float segment,body,side,amplitude;
 explicit RingShape(float s):segment(s),
  body((26.f-67.f*s+13.f*std::pow(s,3.4f))*PaintScale),
  side(4.f*std::sin(2.f*AnimationPi*s)-6.5f*s*s),
  amplitude(2.4f*std::sin(AnimationPi*s)){}
 ActorFacing at(float phase,float front,float rear)const{
  const float advance=(front*(1.f-segment)+rear*segment-phase)*MarshLeechCrawlCycle;
  return {body+advance,(side+amplitude*std::sin(2.f*AnimationPi*phase-4.f*segment))*PaintScale};
 }
};
inline ActorFacing ringLocal(float segment,float phase){
 return RingShape(segment).at(phase,reach(phase),pull(phase));
}
struct JointForm {
 RingShape shape{0};
 ActorFacing rest{};
};
inline const auto& jointForms(){
 static const auto forms=[]{
  std::array<JointForm,Rings> result{};
  for(int i=0;i<Rings;++i){
   const RingShape shape(float(i)/(Rings-1));
   result[i]={shape,shape.at(0,0,0)};
  }
  return result;
 }();
 return forms;
}

inline ActorFacing sucker(bool front,float phase,ActorFacing axis){
 const float offset=((front?reach(phase):pull(phase))-phase)*MarshLeechCrawlCycle;
 return project((front?31.f:-28.f)*PaintScale+offset,front?0.f:-6.5f*PaintScale,axis);
}

struct Grip {
 static constexpr int Samples=24;
 static constexpr float Step=3.f;
 static constexpr float MaxOffset=44.f,MaxRearReach=25.f;
 std::array<float,Samples> history{};
 int newest=0;
 float pending=0.f,yaw=0.f,rest=0.f;
 ActorFacing front{},rear{};
 ActorFacing rearPin{};
 ActorFacing offset{};
 bool active=false,registered=false;

 void trace(float heading,float distance){
  if(!registered||rest>.24f||distance>Samples*Step){
   history.fill(heading);newest=0;pending=0.f;yaw=heading;
   registered=true;
   return;
  }
  const float end=yaw+std::remainder(heading-yaw,2.f*AnimationPi);
  for(float traversed=Step-pending;traversed<=distance;traversed+=Step){
   newest=(newest+1)%Samples;
   history[newest]=yaw+(end-yaw)*(traversed/distance);
  }
  pending=std::fmod(pending+distance,Step);
  yaw=end;
 }

 float lag(float distance)const{
  if(!registered||distance<=0.f)return 0.f;
  if(distance<=pending)return (history[newest]-yaw)*(distance/pending);
  const float position=std::min((distance-pending)/Step,float(Samples-2));
  const int step=int(position),a=(newest+Samples-step)%Samples,b=(a+Samples-1)%Samples;
  const float delta=history[a]+(history[b]-history[a])*(position-step)-yaw;
  constexpr float Limit=1.45f;
  return delta/std::sqrt(1.f+(delta/Limit)*(delta/Limit));
 }
};

struct Joint {ActorFacing point,local;float yaw;};
struct Spine {ActorFacing mouth;std::array<Joint,Rings> rings;};
inline ActorFacing axis(float yaw){return {std::cos(yaw),std::sin(yaw)};}

// Between render frames only the two contact points drive the grip.
// Keep the same path integral without evaluating the extra 19 joint angles.
struct Contacts {ActorFacing mouth,rear;};
inline Contacts traceContacts(const Grip& grip,float phase,float yaw,float weight,Spine* pose=nullptr){
 const auto& forms=jointForms();
 const float front=reach(phase),rear=pull(phase);
 const float f=31.f*PaintScale+(front-phase)*MarshLeechCrawlCycle*weight;
 const auto forward=axis(yaw);
 const auto mouth=project(f,0.f,forward);
 ActorFacing previous{f,0.f},point=mouth;
 float distance=0.f;
 const auto delayed=[&](float arc){
  // A section sees the heading from when the front passed that part of the trail.
  return yaw+grip.lag(std::max(0.f,arc-7.f)*.67f)*weight;
 };
 for(int i=0;i<Rings;i++){
  const auto& ring=forms[i];
  const auto local=lerp(ring.rest,ring.shape.at(phase,front,rear),weight);
  const float ds=std::hypot(local.x-previous.x,local.y-previous.y);
  const float heading=delayed(distance+.5f*ds);
  const auto travel=project(local.x-previous.x,local.y-previous.y,heading==yaw?forward:axis(heading));
  point={point.x+travel.x,point.y+travel.y};
  distance+=ds;
  if(pose)pose->rings[i]={point,local,delayed(distance)};
  previous=local;
 }
 return {mouth,point};
}

inline Spine traceSpine(const Grip& grip,float phase,float yaw,float weight){
 Spine result{};
 result.mouth=traceContacts(grip,phase,yaw,weight,&result).mouth;
 return result;
}

inline Spine follow(const Grip& grip,float phase,float yaw,float weight=1.f){
 auto result=traceSpine(grip,phase,yaw,weight);
 if(weight==0.f||(grip.rearPin.x==0.f&&grip.rearPin.y==0.f))return result;
 const auto straight=result.rings;
 for(int i=0;i<Rings;i++){
  const float reachRear=weight*ease((float(i)/(Rings-1)-.25f)/.75f);
  auto& joint=result.rings[i];
  joint.point.x+=grip.rearPin.x*reachRear;
  joint.point.y+=grip.rearPin.y*reachRear;
 }
 const auto tangent=[](const auto& rings,int i){
  const auto a=rings[std::max(0,i-1)].point,b=rings[std::min(Rings-1,i+1)].point;
  return std::atan2((a.y-b.y)/ActorGroundSquash,a.x-b.x);
 };
 for(int i=1;i<Rings;i++){
  const float turn=std::remainder(tangent(result.rings,i)-tangent(straight,i),2.f*AnimationPi);
  result.rings[i].yaw+=std::clamp(turn,-.43f,.43f);
 }
 return result;
}

inline void advance(Grip& grip,float before,float after,float oldHeading,float heading,
                    ActorFacing movement,bool moving,float dt){
 if(!moving){
  const float decay=std::exp(-10.f*std::max(dt,0.f));
  grip.offset={grip.offset.x*decay,grip.offset.y*decay};
  grip.rearPin={grip.rearPin.x*decay,grip.rearPin.y*decay};
  grip.rest+=std::max(dt,0.f);
  grip.active=false;
  return;
 }
 const auto forward=actorFacing(heading);
 if(!grip.registered){
  const auto initial=actorFacing(oldHeading);
  grip.trace(std::atan2(initial.y,initial.x),0.f);
 }
 grip.trace(std::atan2(forward.y,forward.x),std::hypot(movement.x,movement.y/ActorGroundSquash));
 grip.rest=0.f;
 const auto next=traceContacts(grip,after,grip.yaw,1.f);
 if(!grip.active){
  grip.active=true;grip.front=next.mouth;grip.rear=next.rear;
  return;
 }
 const float end=after<before?after+1.f:after;
 const auto frontTime=[](float t){return std::max(0.f,t-FrontPlant);};
 const float span=end-before;
 const float planted=span>0.f?(frontTime(std::min(end,1.f))-frontTime(before)+
     frontTime(end-1.f))/span:float(after>=FrontPlant);
 const auto rear=next.rear;
 const auto previousOffset=grip.offset;
 const float plantedRear=1.f-planted;
 // Share the rear hold between the body position and the flexible tail.
 constexpr float RearBodyShare=.64f;
 grip.offset.x-=planted*(movement.x+next.mouth.x-grip.front.x);
 grip.offset.y-=planted*(movement.y+next.mouth.y-grip.front.y);
 grip.offset.x-=plantedRear*RearBodyShare*(movement.x+rear.x-grip.rear.x);
 grip.offset.y-=plantedRear*RearBodyShare*(movement.y+rear.y-grip.rear.y);
 if(plantedRear>0.f){
  const float settle=std::exp(-2.5f*std::max(dt,0.f)*plantedRear);
  grip.offset.x*=settle;
  grip.offset.y*=settle;
 }
 // A blocked or reversing enemy cannot drag its simulated collision body.
 const float length=std::hypot(grip.offset.x,grip.offset.y/ActorGroundSquash);
 if(length>Grip::MaxOffset){
  grip.offset.x*=Grip::MaxOffset/length;
  grip.offset.y*=Grip::MaxOffset/length;
 }
 grip.rearPin.x-=plantedRear*(movement.x+grip.offset.x-previousOffset.x+rear.x-grip.rear.x);
 grip.rearPin.y-=plantedRear*(movement.y+grip.offset.y-previousOffset.y+rear.y-grip.rear.y);
 const float release=std::exp(-15.f*std::max(dt,0.f)*planted*ease((after-FrontPlant)/.20f));
 grip.rearPin.x*=release;
 grip.rearPin.y*=release;
 const float pull=std::hypot(grip.rearPin.x,grip.rearPin.y/ActorGroundSquash);
 if(pull>Grip::MaxRearReach){
  grip.rearPin.x*=Grip::MaxRearReach/pull;
  grip.rearPin.y*=Grip::MaxRearReach/pull;
 }
 grip.front=next.mouth;grip.rear=rear;
}
}
