#pragma once
#include "copper_owl_rig.hpp"
inline Vector2 corpseDrawPoint(const Enemy& e,Vector2 anchor);
namespace ridge_art {
// Sample the frozen impact pose so dirt stays on the terrain as the owl
// withdraws. Each foot leaves three scratches and its own fan of stones.
inline void talonDebris(bool foreground){
 if(!owl.id||!owlParts.id)return;
 for(const auto& mark:game.talonGouges){
  const float elapsed=mark.elapsed()-TalonGouge::Contact;
  if(elapsed<0)continue;
  const auto ground=screen(mark.pos);
  const float yaw=rakeYaw(mark);
  const float fx=std::sin(yaw),fy=std::cos(yaw);
  OwlState state{owlSample(copper_owl_motion::Recover,TalonGouge::Contact/ridge::OwlRecovery),yaw,0,0};
  rakePose(state,TalonGouge::Contact);
  const auto contact=owlDrawing(state);
  const bool snow=game.inRidge();
  for(int leg=0;leg<2;leg++){
   const auto tip=talonPoint(contact,leg);
   const Vector2 at{ground.x+tip.x,ground.y+tip.y-contact.anchorY};
   auto local=[&](float x,float y){return Vector2{at.x+x*fy+y*fx,at.y+(y*fy-x*fx)*ActorGroundSquash};};
   if(!foreground){
    const float fade=1-enemy_death::window(elapsed,.27f,.55f);
    const float gouge=enemy_death::window(elapsed,0,.078f);
    for(int n=-1;n<=1;n++){
     const float x=n*5.2f,end=1+gouge*(11-3*std::abs(n));
     const auto a=local(x*1.25f,-10.f+n*2.f),b=local(x*.77f,end);
     const auto c=local(x-1.6f,-2.f),d=local(x+1.6f,-2.f);
     poly({a,c,b,d},Fade(rgb(37,28,25),.92f*fade));
     line(d.x,d.y+1,b.x,b.y+1,Fade(snow?rgb(199,195,184):rgb(188,151,108),.64f*fade),1.2f);
    }
    // Fine dust clears before the heavy fragments land.
    const float u=elapsed/.35f;
    if(u<1)for(int j=0;j<5;j++){
     const float a=j*2.4f+leg*.81f;
     auto p=local(std::sin(a)*(4+u*24),std::cos(a)*(5+u*30)+8*u);
     const float lift=(18+6*std::cos(a))*u;
     const auto tint=snow?rgb(167,159,148):rgb(171,133,91);
     DrawCircleGradient(int(p.x),int(p.y-lift),6+u*16,Fade(tint,.42f*(1-u)),Fade(tint,0));
    }
   }
   for(int i=0;i<16;++i){
    // A deterministic seed for this patch only, independent of combat RNG.
    unsigned seed=unsigned(mark.owner)*4513u+i*9143u+leg*131u;
    auto unit=[&](){seed=seed*1664525u+1013904223u;return (seed>>8)*(1.f/16777216.f);};
    const float life=.22f+.27f*unit(),t=(elapsed-.04f*unit())/life;
    if(t<0||t>=1)continue;
    // Distribute around each claw, retaining a bias in the dive direction.
    // Project the whole fan onto the floor even in a strict side view.
    const float angle=i*2.399963f+leg*.9f+unit()*.43f;
    const float travel=(43.f+unit()*39.f)*(.55f+life);
    const float lateral=std::sin(angle)*travel+(leg?7.f:-7.f),forward=std::cos(angle)*travel+13.f;
    const float slip=t*(1.55f-.55f*t);
    const auto foot=local((unit()-.5f)*9.f+lateral*slip,forward*slip);
    const float height=contact_motion::sample(contact_motion::Debris,t)*life*life*254.f;
    const float radius=i%4==0?3.2f+unit()*1.6f:1.3f+unit()*1.6f;
    const float opacity=1-enemy_death::window(t,.84f,1.f);
    if(!foreground&&i%2==0)
     ellipse(foot.x,foot.y,radius*1.1f,.55f*radius,Fade(rgb(22,16,15),.4f*opacity/(1+height*.055f)));
    if(foreground!=(forward*fy-lateral*fx>0))continue;
    const float spin=unit()*6.28f+(i%2?7.f:-8.f)*t;
    const float c=std::cos(spin)*radius,s=std::sin(spin)*radius;
    auto edge=[&](float u,float v){return Vector2{foot.x+u*c-v*s,foot.y-height+u*s+v*c};};
    const auto a=edge(-1,-.41f),b=edge(.31f,-1),d=edge(1,.17f),e=edge(-.34f,.78f);
    const bool shale=snow&&i%3!=0;
    poly({a,b,d,e},Fade(shale?rgb(47,44,47):rgb(75,46,28),opacity));
    poly({a,b,d},Fade(shale?rgb(137,137,142):rgb(166,112,65),opacity));
    if(i%4==0)line(a.x,a.y,b.x,b.y,Fade(snow?rgb(210,205,186):rgb(206,160,103),.9f*opacity),1.1f);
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
   const float altitude=std::clamp(state.pose.height/165.f,0.f,1.f)*(1-state.rake);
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
