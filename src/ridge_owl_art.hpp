#pragma once
#include "copper_owl_rig.hpp"
namespace ridge_art {
inline void owlWarnings(){
 using ridge::Flight;
 if(!owl.id||!owlParts.id)return;
 for(const auto& e:game.enemies)if(e.type==CopperOwl){
  const auto state=owlState(e);
  const bool warning=e.alive&&(e.owlFlight==Flight::Rise||e.owlFlight==Flight::Above||e.owlFlight==Flight::Dive);
  const auto q=screen(e.pos);
  const float grounded=std::clamp(state.ground,0.f,1.f);
  if(grounded<1){
   const float fx=std::sin(state.yaw),fy=std::cos(state.yaw);
   const float span=(86+28*std::cos(state.pose.stroke*DEG2RAD))*(1-.38f*state.pose.fold);
   auto corner=[&](float u,float v){
    const float sideways=(u-.5f)*span,forward=(.5f-v)*62+state.pose.surge;
    return Vector2{sideways*fy+forward*fx,(forward*fy-sideways*fx)*ActorGroundSquash};
   };
   OwlDrawing stamp;stamp.count=1;
   stamp.parts[0]={&owlAirShadow,{corner(0,0),corner(1,0),corner(1,1),corner(0,1)},WHITE};
   const float altitude=std::clamp(state.pose.height/165.f,0.f,1.f);
   const int opacity=int((90-28*altitude)*(1-grounded));
   if(opacity>0)paintOwl(stamp,q.x+4*altitude,q.y,1,rgb(28,29,39,opacity));
  }
  if(grounded>0){
   const float fall=state.fallen,w=owlMix(45,116,fall),h=owlMix(13,23,fall);
   const auto at=screen(e.pos);
   const auto& c=owlContactShadow;
   DrawTexturePro(owlParts,{float(c.x),float(c.y),float(c.w),float(c.h)},
                  {at.x-std::copysign(8.f*fall,state.pose.bank),at.y-1,w,h},
                  {w*.5f,h*.5f},0,rgb(26,24,30,int(145*grounded)));
  }
  if(warning&&e.owlFlight!=Flight::Rise){
   const auto aim=screen(e.owlTarget);
   ellipseOutline(aim.x,aim.y,30,14,rgb(199,180,139,145));
  }
 }
}
}
