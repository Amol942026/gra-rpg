#pragma once
#include "copper_owl_rig.hpp"
inline Vector2 corpseDrawPoint(const Enemy& e,Vector2 anchor);
namespace ridge_art {
inline void owlWarnings(){
 using ridge::Flight;
 if(!owl.id||!owlParts.id)return;
 for(const auto& e:game.enemies)if(e.type==CopperOwl){
  const auto state=owlState(e);
  const bool warning=e.alive&&(e.owlFlight==Flight::Rise||e.owlFlight==Flight::Above||e.owlFlight==Flight::Dive);
  const auto q=e.alive?screen(e.pos):corpseDrawPoint(e,screen(e.pos));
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
  // Zero alpha selects the original (white) patch in paintOwl.
  const int contactOpacity=int(145*grounded);
  if(contactOpacity>0){
   const auto tint=rgb(26,24,30,contactOpacity);
   if(state.fallSide!=0.f){
    const float fx=std::sin(state.yaw),fy=std::cos(state.yaw)*ActorGroundSquash;
    const float len=std::hypot(fx,fy),angle=std::atan2(fy,fx)*RAD2DEG;
    const float back=state.pose.backTilt,open=state.pose.wingSpread;
    const auto& c=owlContactShadow;
    auto contact=[&](float along,float across,float width,float depth,float turn,float weight){
     const Vector2 at{q.x+(along*fx+across*fy)/len,q.y+(along*fy-across*fx)/len};
     DrawTexturePro(owlParts,{float(c.x),float(c.y),float(c.w),float(c.h)},
                    {at.x,at.y,width,depth},{width*.5f,depth*.5f},angle+turn,
                    rgb(23,21,30,int(contactOpacity*weight)));
    };
    // Tight contact under the head and back, with separate tapering shadows
    // under the swept feathers. Leave the snow between the tips unobscured.
    contact(0,0,owlMix(40,74+40*len,back),owlMix(30,68,back),0,1.15f);
    contact(-29*len,0,59,48,0,.92f*back);
    for(float side:{-1.f,1.f})
     contact(18*open,side*43*open,108,37,-side*45,.89f*open*open);
   }else{
    const auto& c=owlContactShadow;
    DrawTexturePro(owlParts,{float(c.x),float(c.y),float(c.w),float(c.h)},
                   {q.x,q.y-1,45,13},{22.5f,6.5f},0,tint);
   }
  }
  if(warning&&e.owlFlight!=Flight::Rise){
   const auto aim=screen(e.owlTarget);
   ellipseOutline(aim.x,aim.y,30,14,rgb(199,180,139,145));
  }
 }
}
}
