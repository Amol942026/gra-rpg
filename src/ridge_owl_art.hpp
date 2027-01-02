#pragma once
#include "copper_owl_rig.hpp"
inline Vector2 corpseDrawPoint(const Enemy& e,Vector2 anchor);
namespace ridge_art {
// A pair of three-toed gouges and small pieces of the surface. Both passes
// share the landing point, the approach vector and the simulation clock.
inline void talonDebris(bool front){
 for(const auto& hit:game.talonImpacts){
  const auto base=screen(hit.pos);
  if(base.x<-150||base.x>WorldW+150||base.y<-90||base.y>WorldH+180)continue;
  const float age=std::max(0.f,TalonImpact::Duration-hit.life);
  const float power=hit.stagger?.71f:1.f;
  const float fx=(hit.direction.x-hit.direction.y)*.70710678f;
  const float fy=(hit.direction.x+hit.direction.y)*.70710678f;
  auto ground=[&](float forward,float across){
   const float dx=(forward*fx+across*fy)*power,dy=(forward*fy-across*fx)*power*.5f;
   const V landing=hit.pos+V{dx/80+dy/40,dy/40-dx/80};
   const float lift=terrain_height::pixels(game.location,landing)-terrain_height::pixels(game.location,hit.pos);
   return Vector2{base.x+dx,base.y+dy-lift};
  };
  const bool snow=game.inRidge()&&!ridge::bridgeDeck(hit.pos);
  const Color crust=snow?rgb(201,211,217):rgb(188,166,135);
  const Color rock=snow?rgb(109,99,89):rgb(117,91,69);
  const Color earth=snow?rgb(53,42,38):rgb(64,46,35);
  const float marks=1-ridge::stairBlend(.62f,TalonImpact::Duration,age);
  for(int side:{-1,1}){
   if(!front){
    for(int toe=-1;toe<=1;++toe){
     const float offset=side*(14.f+toe*6);
     const Vector2 a=ground(-14+toe*2,offset*.74f);
     const Vector2 b=ground(3+(toe==0?38:29)*ridge::stairBlend(0,.09f,age),offset);
     line(a.x,a.y+1,b.x,b.y+1,Fade(crust,marks*.8f),3.7f);
     line(a.x,a.y,b.x,b.y,Fade(earth,marks),2.8f);
     line(a.x,a.y-1,b.x,b.y-1,Fade(rock,marks*.9f),1);
    }
   }
   for(int i=0;i<28;++i){
    const unsigned seed=Game::hash(i+28*(side+1),int(hit.pos.x*93+hit.pos.y*71));
    const auto unit=[&](int bit){return float((seed>>bit)&31)/31;};
    const bool chunk=i<10;
    // The leading clods must already be visible in the contact frame.
    const float elapsed=i<4?age+.018f:age-.004f*(i%6)-.04f*unit(0);
    if(elapsed<0)continue;
    const float flight=(chunk?.42f:.24f)+.23f*unit(5);
    const float t=std::min(elapsed/flight,1.f);
    const float spread=side*(14+t*(40+85*unit(10)));
    const float along=-5+15*unit(20)+t*(95*unit(15)-28);
    const auto q=ground(along,spread);
    const float radius=chunk?4+5.4f*unit(24):.8f+1.6f*unit(24);
    const float lift=4*t*(1-t)*power*(chunk?41+51*unit(0):17+31*unit(0));
    const float alpha=chunk?marks:1-ridge::stairBlend(.48f,1,t);
    if(alpha<=0)continue;
    if(!front&&chunk)diamond(q.x,q.y,radius*1.25f,radius*.48f,Fade(Ink,.53f*marks*(1-lift/110)));
    if(front!=((q.y>=base.y-2||i<4)&&t<1))continue;
    if(!chunk){diamond(q.x,q.y-lift,radius,radius*.8f,Fade(crust,alpha));continue;}
    const float angle=6*unit(18)+side*t*(2+3*unit(10));
    const float cs=std::cos(angle),sn=std::sin(angle);
    auto corner=[&](float x,float y){
     return Vector2{q.x+radius*(x*cs-y*sn),q.y-lift+radius*(y*cs+x*sn)*(.6f+.35f*std::sin(t*PI))};
    };
    const auto a=corner(-1,-.28f),b=corner(-.47f,-.86f),c=corner(.44f,-.72f),
               d=corner(1,.12f),e=corner(.34f,.78f),f=corner(-.62f,.6f);
    poly({a,b,c,d,e,f},Fade(earth,alpha));
    poly({b,c,d,corner(.24f,.32f),corner(-.62f,.14f)},Fade(rock,alpha));
    const auto edge=corner(.28f,-.17f);
    poly({a,b,edge,corner(-.62f,.14f)},Fade(rgb(145,131,110),alpha));
    if(i%3!=1)poly({a,b,c,edge,corner(-.44f,-.29f)},Fade(crust,alpha));
   }
  }
 }
}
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
   combat_markers::oval(aim.x,aim.y,30,14,rgb(199,180,139,145));
  }
 }
}
}
