#pragma once
namespace ridge_art {
// The foot of the funnel lives on the same terrain sample as contact damage.
// Draw its shadow, core and far wall under the actors, then the near spray.
namespace owl_wind {
constexpr float Tau=2*PI;
constexpr float Radius=56.56854f*ridge::StormRadius;
inline float unit(float n){return n-std::floor(n);}
struct Edge {V p;float opacity;};
inline void vertex(Edge v,Color tint){
 rlColor4ub(tint.r,tint.g,tint.b,(unsigned char)std::clamp(v.opacity*tint.a,0.f,255.f));
 rlTexCoord2f(0,0);rlVertex2f(v.p.x,v.p.y);
}
inline void triangle(Edge a,Edge b,Edge c,Color tint){
 const auto u=b.p-a.p,v=c.p-a.p;
 if(u.x*v.y>u.y*v.x)std::swap(b,c);
 vertex(a,tint);vertex(b,tint);vertex(c,tint);
}
// Each streak falls off to transparent on both edges. A strip may turn
// through the projection plane several times as it coils around the core.
struct Strip {
 Edge a,b,c;
 void sample(V p,V half,float alpha,Color tint,bool first){
  Edge x{p-half,0},y{p,alpha},z{p+half,0};
  if(!first){
   triangle(a,x,y,tint);triangle(a,y,b,tint);
   triangle(b,y,z,tint);triangle(b,z,c,tint);
  }
  a=x;b=y;c=z;
 }
};
struct Funnel {
 V base;
 float age,gain,height,tilt;
 V spine(float u)const{
  return base+V{u*(tilt+8*std::sin(age*4.4f+u*5))+6*std::sin(u*6-age*5)*std::sin(PI*u),-height*u};
 }
 float width(float u)const{
  return (10+18*u+39*u*u+8*std::exp(-u*21))*(1+.064f*std::sin(10*u-age*6));
 }
 void downwash(const Enemy& e)const{
  if(age>.65f)return;
  const auto pos=screen(e.pos);
  const auto bird=owlDrawing(owlState(e));
  const float strength=gain*(1-enemy_death::window(age,.05f,.65f));
  // Gather wind from the two actual wing tips while the funnel takes shape.
  for(int index:{0,bird.count-WingBands}){
   const auto tip=owlPoint(bird.parts[index],{.85f,.28f});
   const V from{pos.x+tip.x,pos.y-bird.anchorY+tip.y};
   const float sign=tip.x<0?-1.f:1.f;
   for(int line=0;line<3;line++){
    const V end=spine(.81f-.09f*line);
    const V bend{from.x+sign*(25+line*7),end.y+28+line*3.f};
    Strip arc{};
    for(int k=0;k<=20;k++){
     const float u=k*.05f,v=1-u,fade=4*u*v;
     const V q=from*(v*v)+bend*(2*v*u)+end*(u*u);
     const V d=normalized((bend-from)*v+(end-bend)*u);
     const float wind=.62f+.38f*std::cos(u*5-age*Tau/copper_owl_motion::StormSeconds);
     arc.sample(q,V{-d.y,d.x}*(fade*(line?2.3f:7.f)),fade*strength*wind,rgb(192,225,230,180),!k);
    }
   }
  }
 }
 void core()const{
  // Dense at the tip, bright at the lip. The rolling bands below leave the
  // silhouette of a hero caught in the vortex readable against the snow.
  Strip shade{},mist{};
  for(int j=0;j<=28;++j){
   const float u=j/28.f,r=width(u),fade=gain*std::min(1.f,(1-u)*5);
   const V mid=spine(u);
   shade.sample(mid+V{r*.18f,0},{r*1.25f,0},fade,rgb(17,45,65,191),!j);
   mist.sample(mid-V{r*.33f,0},{r*.95f,0},fade,rgb(142,195,206,125),!j);
  }
 }
 void bands(bool front)const{
  for(int i=0;i<16;++i){
   const float seed=unit(i*.618034f),travel=unit(age*(.68f+.22f*seed)+seed);
   const float length=i<6?.37f:.22f,mid=travel*(1+length)-length*.5f;
   const float angle=i*3.13f+age*(6.f+3.f*seed);
   const Color tint=i<6?rgb(196,225,230,130):i%4?rgb(235,249,245,199):rgb(40,85,110,156);
   Strip ribbon{};
   for(int j=0;j<=36;++j){
    const float k=j/36.f,u=mid+(k-.5f)*length;
    const float v=std::clamp(u,0.f,1.f),r=width(v)*(.84f+.23f*seed);
    const float a=angle+k*(i<6?8.7f:5.7f),near=std::sin(a);
    const float side=std::clamp(.5f+near*(front?3.f:-3.f),0.f,1.f);
    const float taper=std::sin(k*PI)*std::clamp(std::min(u,1-u)*13,0.f,1.f);
    const float h=(i<6?12+v*8:1.6f+seed*3.f)*taper;
    const float rim=std::cos(a);
    const V q=spine(v)+V{r*rim,near*r*.32f};
    // Let the profile turn with the helix, including where it passes from
    // the near side to the far side. A vertical cross-section cuts that rim.
    const V normal{.60f*rim,-near+.13f*rim};
    ribbon.sample(q,normal*h,gain*side*taper*(.6f+.4f*std::abs(near)),tint,!j);
   }
  }
 }
 void ground(bool front)const{
  for(int i=0;i<7;i++){
   const float r=Radius*(i==0?1.f:.48f+.51f*unit(i*.472f));
   Strip rim{};
   for(int j=0;j<=30;j++){
    const float u=j/30.f,a=age*(6+i*.79f)+i*2.16f+u*(i?2.7f:Tau);
    const float visible=std::clamp(.5f+std::sin(a)*(front?4.f:-4.f),0.f,1.f);
    const float tip=i?std::sin(u*PI):1.f;
    const V dir{std::cos(a),.5f*std::sin(a)};
    rim.sample(base+dir*r,dir*(i?tip*6.f:2.2f),gain*tip*visible,
               i?rgb(213,239,239,175):rgb(254,192,109,197),!j);
   }
  }
 }
 void spray(bool front)const{
  for(int i=0;i<128;++i){
   const float seed=(Game::hash(i,73)%10007)/10007.f;
   float u=unit((Game::hash(i,31)%5743)/5743.f+age*(.57f+.49f*seed));
   const float fade=std::min(1.f,std::min(u,1-u)*7)*gain;
   const bool frost=i<40;
   if(frost)u*=.12f;
   const float a=(Game::hash(i,144)%3187)*.0019715f+age*(7.f+seed*4),sn=std::sin(a),cs=std::cos(a);
   if((sn>0)!=front)continue;
   const float r=frost?Radius*(.4f+seed*.68f):width(u)*(.88f+seed*.44f);
   const V q=spine(u)+V{r*cs,r*sn*(frost?.48f:.3f)};
   const V d=V{-sn,.32f*cs-.19f}*(.96f+seed*3.3f),w{.18f,.74f+seed*.55f};
   const Color tint=i%7?rgb(228,248,255,235):rgb(255,186,92,245);
   triangle({q-d,0},{q+w,fade},{q+d,fade},tint);
   triangle({q-d,0},{q-w,fade},{q+d,fade},tint);
  }
 }
};
// A travelling pulse leaves each wing on its power stroke. Anchor the
// stream in world space so it follows the owl's aim, including on slopes.
inline void fan(const Enemy& e,bool front){
 const float age=e.owlClock,fade=sun_wind::at(sun_wind::sit,age/ridge::GustDuration);
 if(fade<=.001f)return;
 const V aim=normalized(game.player-e.pos),side{-aim.y,aim.x};
 const auto start=screen(e.pos),end=screen(e.pos+aim*ridge::GustReach);
 const V dir=normalized({end.x-start.x,end.y-start.y}),normal{-dir.y,dir.x};
 if(length(dir)<.01f)return;
 rlCheckRenderBatchLimit(8800);
 rlBegin(RL_TRIANGLES);
 for(int i=0;i<24;i++){
  const float seed=i*2.39996f,sign=i%2==0?1.f:-1.f;
  const bool mist=i<4,flake=i>=16;
  const float span=mist?1.f:flake?.045f:.24f+.11f*std::sin(seed);
  const float speed=mist?1.f:1.45f+.21f*std::cos(seed);
  const float lead=mist?1.f:unit(age*speed+unit(i*.377f))*(1+span);
  const float phase=seed+age*3;
  const Color tint=mist?rgb(146,211,242,48):flake?rgb(233,250,255,225):rgb(204,239,255,186);
  Strip strip{};
  for(int j=0;j<=24;j++){
   const float k=j/24.f,u=std::clamp(lead-(1-k)*span,0.f,1.f);
   const float pulse=.5f+.5f*std::cos((3*age-u*1.72f)*Tau);
   const float swirl=phase+u*7.7f+(front?1.52f:0);
   const float z=(front?1:-1)*.13f+std::sin(swirl)*(.14f+.45f*u);
   const float off=sign*(.94f-.76f*std::sin(PI*.82f*u))+.42f*std::cos(swirl)*(1+u)+z;
   const auto at=screen(e.pos+aim*(ridge::GustReach*u)+side*off);
   const V center{at.x,at.y-27-12*std::cos(swirl)-9*pulse+12*u};
   const float alpha=fade*std::sin(PI*k)*enemy_death::window(u,0,.14f)*(1-enemy_death::window(u,.70f,1.f));
   const float width=mist?17+9*pulse:flake?1.7f:1.7f+1.7f*pulse;
   strip.sample(center,normal*width,alpha*(.55f+.45f*pulse),tint,j==0);
  }
 }
 rlEnd();
}
inline void draw(const Enemy& e,bool front){
 const bool rising=e.owlFlight==ridge::Flight::StormRise,settling=e.owlFlight==ridge::Flight::Settle;
 const float age=rising?e.owlClock-ridge::Lift:settling?ridge::StormDuration+e.owlClock:e.owlClock;
 const float form=enemy_death::window(age,-.48f,0);
 const float gain=form*(1-enemy_death::window(age,ridge::StormDuration,ridge::StormDuration+.36f));
 if(gain<=0)return;
 const auto q=screen(e.owlTarget);
 if(q.x<-130||q.x>WorldW+130||q.y<-40||q.y>WorldH+195)return;
 const float tilt=(e.owlStormVelocity.y-e.owlStormVelocity.x)*3.2f*gain;
 Funnel f{{q.x,q.y},age,gain,151*form*(.5f+.5f*gain),tilt};
 if(!front){
  DrawEllipse(int(q.x),int(q.y),Radius,Radius*.5f,rgb(15,38,53,int(103*gain)));
  DrawEllipse(int(q.x),int(q.y),Radius*.7f,Radius*.35f,rgb(9,25,36,int(99*gain)));
 }
 rlCheckRenderBatchLimit(12400);
 rlBegin(RL_TRIANGLES);
 f.ground(front);
 if(!front){f.core();f.downwash(e);}
 f.bands(front);
 f.spray(front);
 rlEnd();
}
}
inline void owlStorms(bool front){
 for(const auto& e:game.enemies)
  if(e.alive&&e.type==CopperOwl){
   if(e.owlFlight==ridge::Flight::Gust)owl_wind::fan(e,front);
   else if(ridge::stormPhase(e.owlFlight))owl_wind::draw(e,front);
  }
}
}
