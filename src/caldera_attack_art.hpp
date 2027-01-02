#pragma once
#include "generated/caldera_attack_motion.hpp"
#include "generated/drake_jet.hpp"

namespace caldera_attack_art {
enum class Clip {Cleave,Breath,Eruption,Cinder};
inline Texture2D atlas{};

inline void load(){
 if(atlas.id)return;
 atlas=LoadTexture("assets/volcano/caldera-attack-fx.png");
 if(atlas.id&&(atlas.width!=2048||atlas.height!=512)){UnloadTexture(atlas);atlas={};}
 if(atlas.id){GenTextureMipmaps(&atlas);SetTextureFilter(atlas,TEXTURE_FILTER_TRILINEAR);}
}
inline void unload(){if(atlas.id)UnloadTexture(atlas);atlas={};}

// The mouth and cone come from the same world pose as the attack. Each
// pulse reaches the perimeter, rolls upward and sheds sparks of its own.
inline void drawBreath(Vector2 mouth,Vector2 end,float footprintWidth,float elapsed,float duration){
 const float dx=end.x-mouth.x,dy=end.y-mouth.y,length=std::hypot(dx,dy);
 if(length<1.f||duration<=0)return;
 const Vector2 normal{-dy/length,dx/length};
 const float clock=63.f*std::clamp(elapsed/duration,0.f,1.f);
 const int frame=std::min(62,int(clock));
 auto mix=[&](float a,float b){return a+(b-a)*(clock-frame);};
 const auto& a=drake_jet::curve[frame];const auto& b=drake_jet::curve[frame+1];
 const float reach=mix(a.reach,b.reach),pressure=mix(a.pressure,b.pressure);
 const float lift=mix(a.lift,b.lift),light=mix(a.light,b.light);
 const float width=std::clamp(footprintWidth*.9f,48.f,std::clamp(length*1.12f+28,48.f,200.f))*(.64f+.36f*pressure);
 const auto point=[&](float t,float across,float rise){
  return Vector2{mouth.x+dx*t+normal.x*across,mouth.y+dy*t+normal.y*across-rise};
 };
 // Warm reflected light below the moving plume.
 for(int i=1;i<=3;++i){
  auto p=point(reach*i*.24f,0,-13.f);
  DrawCircleGradient(int(p.x),int(p.y),(16+width*.28f)*(.45f+.21f*i),Fade(rgb(255,111,12),.20f*light),Fade(rgb(239,54,9),0));
 }
 constexpr int strips=24;
 struct Edge {Vector2 top,bottom;float u;};
 auto jet=[&](float spread,float size,float range,float delay,Color tint){
  auto section=[&](int index){
   const float t=float(index)/strips;
   const float phase=t*11-elapsed*19+delay;
   const float wave=std::sin(phase)+.44f*std::sin(phase*1.84f-t*2);
   const float curl=width*t*(.24f*spread+.034f*wave+lift*.07f*t);
   const float h=width*size*(.84f+.16f*t+.1f*t*std::sin(phase-1.6f));
   const float u=t+t*(1-t)*.144f*std::sin(phase);
   const float rise=t*t*(6+4*wave+std::abs(spread)*8);
   return Edge{point(t*reach*range,curl-.64f*h,rise),point(t*reach*range,curl+.36f*h,rise),
               (513.5f+u*509.f)/atlas.width};
  };
  auto edge=section(0);
  const float v0=1.5f/atlas.height,v1=510.5f/atlas.height;
  rlCheckRenderBatchLimit(strips*4);rlBegin(RL_QUADS);rlSetTexture(atlas.id);
  rlColor4ub(tint.r,tint.g,tint.b,static_cast<unsigned char>(tint.a*light));
  for(int i=1;i<=strips;++i){
   const auto next=section(i);
   rlTexCoord2f(edge.u,v0);rlVertex2f(edge.top.x,edge.top.y);
   rlTexCoord2f(edge.u,v1);rlVertex2f(edge.bottom.x,edge.bottom.y);
   rlTexCoord2f(next.u,v1);rlVertex2f(next.bottom.x,next.bottom.y);
   rlTexCoord2f(next.u,v0);rlVertex2f(next.top.x,next.top.y);
   edge=next;
  }
  rlEnd();rlSetTexture(0);
 };
 jet(-1,.58f,.86f,2.1f,rgb(241,114,49,185));
 jet(1,.51f,.79f,-2.5f,rgb(255,172,78,201));
 jet(0,1,1,0,WHITE);
 BeginBlendMode(BLEND_ADDITIVE);
 jet(0,.39f,.88f,-1.7f,rgb(255,211,143,158));
 jet(.14f,.155f,.76f,.7f,rgb(255,250,201,194));
 // Spark positions are deterministic in attack time, independent of FPS.
 for(int j=0;j<44;++j){
  const float life=elapsed*(1.9f+.11f*(j%10))+.618034f*j;
  const float t=life-std::floor(life),side=std::sin(j*3.788f);
  const float drift=side*t*width*(.16f+.042f*(j%8));
  const float rise=t*t*(6.f+float(j*37%36));
  const float u=t*reach*(.65f+.045f*(j%9));
  const auto p=point(u,drift,rise),last=point(u*.96f,drift*.95f,rise*.89f);
  const float power=4*t*(1-t)*light;
  DrawLineEx(last,p,1.f+.42f*(j%3),Fade(rgb(255,99,23),power*.68f));
  DrawCircleV(p,.68f+.28f*(j%3),Fade(rgb(255,221,111),power));
 }
 native_world::endBlendMode();
}
// Wrap the painted dragon-fire material round a rotating ember. The same
// core sits between the imp's palms and leaves them as a travelling sphere.
inline constexpr float heldOrbScale=.72f;
inline void fireOrb(Vector2 at,float scale,float energy,float time,float freeFlame=1){
 if(energy<=.012f)return;
 const float radius=scale*(1.4f+10.f*std::sqrt(energy));
 const float light=std::min(1.f,energy*2.4f);
 DrawCircleGradient(int(at.x),int(at.y),radius*(1.32f+.40f*freeFlame),Fade(rgb(255,130,23),(.31f+.19f*freeFlame)*light),BLANK);
 if(atlas.id){
  constexpr int Segments=24,Rings=4;
  constexpr float tau=2*PI;
  const float spin=time*2.8f;
  rlCheckRenderBatchLimit(Segments*Rings*4);rlBegin(RL_QUADS);rlSetTexture(atlas.id);
  auto vertex=[&](int segment,int ring){
   const float a=tau*segment/Segments,t=ring/float(Rings);
   const float u=std::cos(a),v=std::sin(a);
   const float flame=std::max(0.f,std::sin(5*a-1.7f*spin)+.52f*std::sin(8*a+2.2f*spin));
   const float r=radius*t*(1+(ring==Rings?.14f:0)*flame);
   const float turn=spin+.82f*t;
   const float tx=std::cos(a+turn)*t,ty=std::sin(a+turn)*t;
   const float alpha=(ring==Rings?.15f:ring==Rings-1?.98f:1.f)*light;
   rlColor4ub(255,255,255,static_cast<unsigned char>(alpha*255));
   rlTexCoord2f((512+295+tx*110+16*std::sin(spin*.8f))/atlas.width,
                (275+ty*105+13*std::cos(spin*1.1f))/atlas.height);
   rlVertex2f(at.x+u*r,at.y+v*r);
  };
  for(int ring=0;ring<Rings;++ring)for(int i=0;i<Segments;++i){
   vertex(i,ring);vertex(i+1,ring);vertex(i+1,ring+1);vertex(i,ring+1);
  }
  rlEnd();rlSetTexture(0);
 }else{
  DrawCircleGradient(int(at.x),int(at.y),radius,Fade(rgb(255,237,139),light),Fade(rgb(248,74,12),light));
 }
 // Short incandescent threads break the rim as the charge rolls around it.
 for(int j=0;j<3;++j){
  const float start=j*2*PI/3-time*(j%2?3.4f:4.6f);
  Vector2 last{};
  for(int k=0;k<=5;++k){
   const float u=k/5.f,a=start+u*1.46f,r=radius*(.63f+.34f*u);
   Vector2 here{at.x+std::cos(a)*r,at.y+std::sin(a)*r*.92f};
   if(k)DrawLineEx(last,here,scale*(1.5f-.75f*u),Fade(rgb(255,217,99),light*(1-u*.76f)));
   last=here;
  }
 }
}

inline void impFireburst(Vector2 hit,float age){
 const float t=std::clamp(age,0.f,1.f),q=1-(1-t)*(1-t)*(1-t);
 const float flames=std::max(0.f,1-t/.81f);
 // The broad roots of seven tongues touch the hot center. Their sharp ends
 // turn outward and curl upward as the pressure gives way to rising heat.
 struct Tongue {float bearing,length,width,bend;};
 static constexpr Tongue spray[]={{-105,41,18,-15},{-56,37,16,-19},{-12,32,14,-23},
                                  {39,27,14,-19},{97,22,13,17},{151,34,16,19},{-161,38,15,16}};
 if(flames>0){
  for(const auto& l:spray){
   const float a=l.bearing*DEG2RAD,span=(.22f+.78f*q)*l.length;
   const float width=l.width*(.44f+.56f*q)*std::sqrt(flames);
   const Vector2 root{hit.x+std::cos(a)*q*11,hit.y+std::sin(a)*q*8-6*t};
   if(atlas.id)DrawTexturePro(atlas,{513,1,510,510},{root.x,root.y,span,width},
               {span*.85f,width*.54f},180+l.bearing+t*l.bend,Fade(WHITE,flames*(.8f+.2f*std::sin(a))));
   else DrawLineEx(root,{root.x+std::cos(a)*span,root.y+std::sin(a)*span},width*.4f,Fade(rgb(253,117,34),flames));
  }
  fireOrb({hit.x,hit.y-3*t},1+.65f*q,flames,1+t*2.5f);
 }
 for(int i=0;i<9;++i){
  const float a=(i*2.39996f-.61f),r=q*(17+((i*13)%27)),rise=(5+(i%3)*8)*t;
  const Vector2 at{hit.x+std::cos(a)*r,hit.y+std::sin(a)*r*.72f-rise+9*t*t};
  const float shine=std::clamp((1-t)*(1.6f-.06f*i),0.f,1.f);
  const float tail=5*(1-t);
  DrawLineEx({at.x-std::cos(a)*tail,at.y-std::sin(a)*tail*.72f+tail*.3f},at,1.5f,Fade(rgb(242,99,26),shine));
  if(i%3!=1)DrawCircleV(at,1.25f-.6f*t,Fade(rgb(255,207,107),shine));
 }
}

inline bool draw(Clip clip,Vector2 at,Vector2 size,float angle,float phase,float opacity=1,Vector2 anchor={.5f,.5f}){
 if(!atlas.id)return false;
 const auto key=caldera_attack_motion::effect(int(clip),phase);
 const float width=size.x*key.width,height=size.y*key.height;
 DrawTexturePro(atlas,{float(int(clip)*512+1),1,510,510},{at.x,at.y,width,height},
                {width*anchor.x,height*anchor.y},angle+key.angle,Fade(WHITE,std::clamp(opacity*key.opacity,0.f,1.f)));
 return true;
}
}
