#pragma once

namespace scarab_wave_art {
inline Texture2D crest{};

inline void load(){
 const char* file="assets/sprites/copper-wave-crest.png";
 if(FileExists(file))crest=LoadTexture(file);
 if(crest.id)SetTextureFilter(crest,TEXTURE_FILTER_BILINEAR);
}
inline void unload(){if(crest.id)UnloadTexture(crest);crest={};}

inline const auto Directions=[]{
 std::array<V,48> points{};
 for(int i=0;i<int(points.size());i++){
  const float angle=i*2*PI/points.size();
  points[i]={std::cos(angle),std::sin(angle)};
 }
 return points;
}();
inline void band(V center,float inner,float outer,Color inside,Color edge){
 for(int i=0;i<int(Directions.size());i++){
  const V a=Directions[i],b=Directions[(i+1)%Directions.size()];
  const Vector2 p=screen(center+a*inner),q=screen(center+a*outer);
  const Vector2 r=screen(center+b*outer),s=screen(center+b*inner);
  rlBegin(RL_TRIANGLES);
  rlColor4ub(inside.r,inside.g,inside.b,inside.a);rlVertex2f(p.x,p.y);
  rlColor4ub(edge.r,edge.g,edge.b,edge.a);rlVertex2f(r.x,r.y);rlVertex2f(q.x,q.y);
  rlVertex2f(r.x,r.y);rlColor4ub(inside.r,inside.g,inside.b,inside.a);rlVertex2f(p.x,p.y);rlVertex2f(s.x,s.y);
  rlEnd();
 }
}
inline void draw(const Enemy& e,const EnemyAbilityProfile& profile){
 const float elapsed=e.abilityAge-profile.windup;
 const Color gold=rgb(255,220,139),verdigris=rgb(80,204,182),copper=rgb(182,82,35);
 const Color sun=rgb(255,240,181);
 // Sand is drawn inward while the scarab lifts its forelegs, then flies
 // away in small ballistic arcs at the passing edge of the shockwave.
 auto grain=[&](V ray,float radius,float height,float size,Color tint){
  auto p=screen(e.pos+ray*radius);
  p.y-=height;
  DrawCircleV(p,size,tint);
 };
 if(elapsed<0){
  const float charge=enemy_death::ease(e.abilityAge/profile.windup);
  band(e.pos,CopperWaveOuter-.08f,CopperWaveOuter,Fade(gold,.18f),Fade(gold,.62f));
  const float pull=CopperWaveOuter-(CopperWaveOuter-CopperWaveInner)*charge;
  band(e.pos,std::max(.12f,pull-.36f),pull,Fade(copper,0),Fade(copper,.34f+.24f*charge));
  band(e.pos,pull,pull+.12f,Fade(gold,.69f*charge),Fade(copper,0));
  for(int i=0;i<48;i++){
   const float t=std::fmod(2*e.abilityAge+.618034f*i,1.f);
   const float r=.48f+(CopperWaveOuter-.60f)*(1-t)*(1-t);
   const auto dir=Directions[(i*19+e.id)%48];
   grain(dir,r,((i%7)+3)*t,1.f+i%3*.27f,Fade(i%6?sun:verdigris,
         (.35f+charge*.55f)*std::sin(t*PI)));
  }
  for(int n=0;n<12;n++){
   const V radial=Directions[n*4],tangent{-radial.y,radial.x};
   const Vector2 a=screen(e.pos+radial*(CopperWaveOuter-.20f)-tangent*.10f);
   const Vector2 b=screen(e.pos+radial*(CopperWaveOuter-.20f)+tangent*.10f);
   const Vector2 c=screen(e.pos+radial*(CopperWaveOuter-.40f));
   combat_markers::strokeLine(a,c,1.5f,Fade(n%3?gold:verdigris,.42f+.36f*charge));
   combat_markers::strokeLine(b,c,1.5f,Fade(n%3?gold:verdigris,.42f+.36f*charge));
   const Vector2 pin=screen(e.pos+radial*(CopperWaveOuter-.33f));
   diamond(pin.x,pin.y,1.5f,1.2f,Fade(sun,charge));
  }
  return;
 }
 const float phase=std::min(1.f,elapsed/profile.active);
 const float fade=1-enemy_death::window(elapsed,profile.active,profile.active+.38f);
 if(fade<=0)return;
 const float front=copperWaveRadius(phase),wake=std::max(.05f,front-.52f);
 // A translucent wash follows the damaging edge. The leading crest retains
 // its original width and uses the same radius as the collision sweep.
 const float wash=sun_wind::at(sun_wind::wash,phase);
 if(wash>0)band(e.pos,0,front,Fade(copper,.11f*wash),Fade(gold,.30f*wash));
 band(e.pos,wake,front-.11f,Fade(copper,0),Fade(copper,.39f*fade));
 band(e.pos,front-.11f,front,Fade(copper,.39f*fade),Fade(gold,.94f*fade));
 band(e.pos,front,front+.13f,Fade(gold,.94f*fade),Fade(gold,0));
 // The emissive lip stays on the actual damage radius. A narrow strip
 // of newly exposed sand and a dimmer trough follow immediately behind.
 band(e.pos,front-.26f,front-.08f,Fade(rgb(112,56,31),0),Fade(rgb(113,64,32),.58f*fade));
 band(e.pos,front-.063f,front+.025f,Fade(sun,.92f*fade),Fade(sun,.69f*fade));
 const float pulse=1-enemy_death::window(elapsed,.01f,.22f);
 if(pulse>0)band(e.pos,.1f,front,Fade(sun,.74f*pulse),Fade(copper,.13f*pulse));
 for(int i=0;i<96;i++){
  const float launch=(i%2?.46f:0.f)+float((i*37)%47)*.009f;
  const float life=.18f+.036f*(i%6);
  const float t=(elapsed-launch*profile.active)/life;
  if(t<=0||t>=1)continue;
  const auto dir=Directions[(i*11+e.id)%48];
  const float initial=copperWaveRadius(launch);
  const float z=4*t*(1-t)*(7+float((i*17)%24));
  const float r=initial+(.29f+.12f*(i%5))*t;
  grain(dir,r,0,1.2f,Fade(rgb(90,49,26),.38f*fade*(1-t)));
  grain(dir,r,z,.92f+(i%4)*.26f,Fade(i%3?sun:gold,fade*(1-t*t)));
 }
 const float echo=std::max(.10f,front-.40f);
 if(echo>.15f)band(e.pos,echo-.05f,echo,Fade(verdigris,.04f),Fade(verdigris,.41f*fade));
 for(int i=0;i<16;i++){
  const int direction=(i*3+e.id%3)%int(Directions.size());
  const V radial=Directions[direction],tangent{-radial.y,radial.x};
  const float ripple=.5f+.5f*std::sin(phase*7.8f+i*2.39996f);
  const Vector2 foot=screen(e.pos+radial*(front-.05f));
  if(crest.id){
   const Vector2 to=screen(e.pos+radial*(front-.05f)+tangent*.4f);
   float angle=std::atan2(to.y-foot.y,to.x-foot.x)*RAD2DEG;
   if(angle>90)angle-=180;
   if(angle<-90)angle+=180;
   const float width=std::clamp(front*13.5f,13.f,49.f),height=13+12*ripple;
   const Rectangle cell{0,0,float(crest.width),float(crest.height)};
   DrawTexturePro(crest,cell,{foot.x,foot.y,width,height},{width*.52f,height*.76f},angle*.47f,
                  Fade(WHITE,fade*(.57f+.31f*ripple)));
  }
  const Vector2 fleck=screen(e.pos+radial*(front-.20f-.18f*ripple)+tangent*.14f);
  const float rise=(5+17*ripple)*std::sin(phase*PI*.85f+.30f);
  DrawCircleV({fleck.x,fleck.y-rise},1.05f+.58f*ripple,Fade(i%4?gold:verdigris,fade*(.25f+.52f*ripple)));
 }
}
}
