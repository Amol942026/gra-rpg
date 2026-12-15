#pragma once
#include "generated/eldrin_spell_motion.hpp"
#include "generated/eldrin_storm_motion.hpp"

namespace advanced_magic_art {
using eldrin_motion::sample;
constexpr auto Rain=Spell::FireRain;
constexpr float Radius=spellDefinition(Rain).radius;

inline V aimAt(const WorldHover& hit){
 if(hit.kind==HoverKind::Enemy)if(auto* e=game.findEnemy(hit.index))return e->pos-game.player;
 return worldPointerAllowed(mouse)?toWorld(mouse)-game.player:V{};
}

enum Art {Plume,Plate,Rake,Cracks,Sigil,Vortex};
inline void sprite(Art art,Vector2 p,float width,float height,float angle,float opacity,bool flip=false){
 if(!spell_art::field.id||opacity<=0||width<1||height<1)return;
 constexpr float cell=spell_art::Cell;
 const Rectangle src={float(art%3)*cell,float(art/3)*cell,flip?-cell:cell,cell};
 DrawTexturePro(spell_art::field,src,{p.x,p.y,width,height},{width*.5f,height*.5f},angle,Fade(WHITE,std::min(opacity,1.f)));
}
// Use the tip for a projectile and the foot for an explosion. Flipping the
// curling flame must also reflect its off-centre anchor.
inline void detail(storm_motion::Clip clip,Vector2 p,float size,float angle,float opacity,bool flip=false){
 using namespace storm_motion;
 const bool burst=clip>=BurstCore;
 const auto& sheet=burst?spell_art::burst:spell_art::storm;
 if(!sheet.id||opacity<=0||size<1)return;
 constexpr float cell=spell_art::Cell;
 const int cols=sheet.width/spell_art::Cell,index=burst?clip-BurstCore:int(clip);
 const float x=clip==FlameCurl?(flip?.62f:.38f):.5f;
 const float y=clip==Meteor?.90f:clip==Splash?.74f:clip==BurstCore?.76f:clip==FlameCurl?.77f:.5f;
 const Rectangle src={float(index%cols)*cell,float(index/cols)*cell,flip?-cell:cell,cell};
 DrawTexturePro(sheet,src,{p.x,p.y,size,size},{size*x,size*y},angle,Fade(WHITE,std::min(opacity,1.f)));
}
inline void floorMark(Art art,Vector2 p,float size,float spin,float opacity){
 // Spin in the plane of the ground, then project. Tilting a flat ellipse would
 // make the outline wobble vertically as the character changes direction.
 rlPushMatrix();rlTranslatef(p.x,p.y,0);rlScalef(1,.5f,1);
 sprite(art,{},size,size,spin,opacity);
 rlPopMatrix();
}
inline void glow(Vector2 p,float radius,Color color,float opacity){
 if(opacity>0)DrawCircleGradient(int(p.x),int(p.y),radius,Fade(color,opacity),Fade(color,0));
}
inline void claws(Vector2 p,float angle,float elapsed,bool critical){
 if(elapsed<0||elapsed>=EnemyImpactLife)return;
 const float t=elapsed/EnemyImpactLife,s=sample(eldrin_motion::Claw,t);
 const float side=std::cos(angle)<0?-1.f:1.f,size=(critical?79:62)*(.72f+.28f*s);
 p.x+=side*(s-.6f)*17;p.y-=12*(s-.6f);
 glow(p,30,rgb(236,28,12),.55f*(1-t));
 sprite(Rake,p,size,size,side*(15-22*s),std::min(1.f,(1-t)*1.75f),side<0);
 for(int i=0;i<5;i++){
  const float a=angle-1.6f+.61f*i;
  const float x=p.x+std::cos(a)*s*size*.57f,y=p.y+std::sin(a)*s*size*.48f;
  line(x,y,x-5*std::cos(a),y-6*std::sin(a),Fade(rgb(255,114,42),1-t),1.5f);
 }
}

// The central impact always coincides with damage. Only the surrounding
// fragments arrive slightly apart, with the sequence turning on each wave.
constexpr int RainSites=7;
struct Strike {Vector2 p;float scale,angle,dt;};
inline Strike strike(int wave,int i,float age){
 constexpr float offsets[RainSites]={0,-.076f,.097f,-.039f,.056f,-.112f,.014f};
 const int phase=i?1+(i-1+wave*5)%(RainSites-1):0;
 const float a=wave*2.39f+i*PI/3+.18f*std::sin(7.f*i+wave);
 const float d=i==0?0:Radius*(.65f+.13f*std::sin(i*4.67f+wave*2.34f));
 const auto p=screen(game.rain.center+V{std::cos(a),std::sin(a)}*d);
 return {p,i==0?1.13f:.60f+.058f*phase,a,age-float(rainHitTime(wave))-offsets[phase]};
}

inline void ground(){
 // Project the same world-space circle as the hit test, even on sloping terrain.
 const bool active=game.rain.waveDamage>0;
 if(!active&&(game.selectedSpell!=Rain||!game.knowsSpell(Rain)||game.spellRemaining(Rain)>0||
             game.mana<spellDefinition(Rain).mana||!worldPointerAllowed(mouse)))return;
 const V center=active?game.rain.center:game.rainTarget(aimAt(hovered));
 const float age=active?float(game.rainAge()):0;
 const float fade=active?std::clamp(float(RainEnd-age)*4,0.f,1.f):.68f;
 const Color gold=rgb(255,194,88);
 auto point=[&](int i){
  const float a=i*PI/48;
  return screen(center+V{std::cos(a),std::sin(a)}*Radius);
 };
 auto prev=point(0);
 for(int i=1;i<=96;i++){
  const auto next=point(i);
  const float shine=.5f+.5f*std::cos(i*PI/8-age*4);
  DrawLineEx(prev,next,1.f,Fade(gold,fade*(active?.13f+.25f*shine:.38f+.5f*shine)));
  if(i%16==0)diamond(next.x,next.y,4,2,Fade(gold,fade*(active?.45f:.98f)));
  prev=next;
 }
 if(!active)return;
 for(int wave=0;wave<RainWaves;wave++){
  const float beat=age-float(rainHitTime(wave));
  if(beat<-.12f||beat>1.16f)continue;
  for(int i=0;i<RainSites;i++){
   const auto [p,s,a,dt]=strike(wave,i,age);
   if(dt<0||dt>1.03f)continue;
   const float heat=std::min(fade,1-dt/1.03f);
   const float spread=sample(eldrin_motion::Ripple,dt/.30f);
   floorMark(Cracks,p,s*(58+79*spread),a*RAD2DEG,.98f*heat);
   glow(p,s*55,rgb(255,72,4),.37f*heat*heat);
   // A low front of fire expands across the ground before the ash rises.
   const float t=dt/spellDefinition(Rain).impactLife;
   if(t<.82f){
    const auto ring=storm_motion::at(storm_motion::HeatRing,t/.82f);
    rlPushMatrix();rlTranslatef(p.x,p.y,0);rlScalef(1,.5f,1);
    detail(storm_motion::HeatRing,{},ring.size*s*(i?.69f:1.f),a*RAD2DEG+ring.angle,
           ring.alpha*fade*(i?.58f:.91f));
    rlPopMatrix();
   }
  }
 }
}

// Draw from the tip back along the same flight path. A small change in
// heading per fragment prevents parallel streaks or detached trails.
inline void meteor(const Strike& site,float fade){
 using namespace storm_motion;
 const auto [p,s,a,dt]=site;
 const float duration=.39f+.045f*std::sin(a*4);
 const float t=1+dt/duration;
 if(t<=0||dt>.042f)return;
 const auto pose=at(Meteor,t);
 const float drift=1+.39f*std::cos(3*a);
 const Vector2 tip={p.x+pose.x*drift,p.y-pose.up};
 const float tilt=pose.angle+5*std::cos(3*a);
 const float opacity=pose.alpha*fade*std::min(1.f,1-dt/.042f);
 const float size=pose.size*s,dx=std::sin(tilt*DEG2RAD),dy=std::cos(tilt*DEG2RAD);
 const float flicker=std::sin(t*22+a*5);
 glow(p,s*46,rgb(255,112,16),.45f*t*t*opacity);
 glow({tip.x+dx*size*.28f,tip.y-dy*size*.28f},size*.72f,rgb(255,135,31),opacity*.59f);
 const float tail=size*(1.7f+.13f*flicker);
 spell_art::draw(Rain,1,{tip.x+dx*tail*.59f,tip.y-dy*tail*.59f},size*1.25f,tail,tilt,.91f*opacity);
 detail(Meteor,tip,size,tilt-5+2*flicker,opacity);
 for(int j=0;j<12;j++){
  const float u=std::fmod(t*1.8f+.618f*j,1.f);
  const float h=size*(.28f+1.66f*u),wide=size*(.16f+.15f*u);
  const float x=tip.x+dx*h+std::sin(j*3.71f+a+u)*wide,y=tip.y-dy*h;
  const float len=3+9*(1-u);
  line(x,y,x+dx*len,y-dy*len,Fade(j%3?rgb(255,171,45):rgb(255,239,157),opacity*(1-u)),j%3?1.25f:2.f);
 }
}

inline void eruption(const Strike& site,float fade,bool mirror,bool primary){
 using namespace storm_motion;
 const auto [p,s,a,dt]=site;
 if(dt<0)return;
 const float t=dt/spellDefinition(Rain).impactLife;
 const float r=s*(primary?1.f:.74f);
 const float side=mirror?-1.f:1.f;
 // Smoke rolls away from the core. Keep it behind the bright face of the flame.
 if(dt>.09f&&dt<.79f){
  const auto ash=at(AshCloud,(dt-.09f)/.70f);
  detail(AshCloud,{p.x+side*ash.x*r,p.y-ash.up*r},ash.size*r,side*ash.angle,
         ash.alpha*fade*(primary?.92f:.72f),mirror);
 }
 if(t>=1)return;
 const float flash=std::max(0.f,1-t*4.8f);
 const float power=sample(eldrin_motion::Plume,t);
 const float drift=std::sin(3*a);
 const auto core=at(BurstCore,t*(primary?1.32f:1.55f+.18f*drift));
 glow({p.x,p.y-9*r},80*r,rgb(255,87,5),(.48f*power+.40f*flash)*fade);
 // The curls peel off at different times and keep rising after the initial burst.
 auto curl=[&](float direction,float elapsed,float size){
  if(elapsed<0||elapsed>=1)return;
  const auto key=at(FlameCurl,elapsed);
  const Vector2 atBase={p.x+direction*r*key.x,p.y-r*key.up};
  detail(FlameCurl,atBase,key.size*r*size,direction*(key.angle+drift*11),fade*key.alpha,direction<0);
 };
 curl(side,t,.94f+.14f*drift);
 if(primary)curl(-side,(t-.09f)*1.21f,.82f);
 detail(BurstCore,{p.x+side*r*core.x,p.y-r*core.up},r*core.size,
        side*core.angle+drift*6,core.alpha*fade,mirror);
 const auto splash=at(Splash,t*1.35f);
 detail(Splash,{p.x,p.y-splash.up*r},r*splash.size*1.10f,0,splash.alpha*fade*.76f,!mirror);
 glow({p.x,p.y-6*r},r*43,rgb(255,245,170),fade*flash);
 // Ballistic embers: a hot leading grain with a short tangent trail. Heavier
 // fragments land first, bounce once and cool at the edge of the scorch mark.
 for(int j=0;j<(primary?25:12);j++){
  const float theta=a+j*2.4f,life=.52f+.14f*(j%4),u=t/life;
  const bool chip=(j%4==0);
  if(u>=(chip?1.38f:1.f))continue;
  const float reach=r*(61+27*std::cos(j*3.17f+a)),peak=r*(17+12*(j%5));
  const float dx=std::cos(theta)*reach,dy=std::sin(theta)*reach*.5f;
  const bool bounce=u>=1;
  const float v=bounce?(u-1)/.38f:u,height=peak*(bounce?.13f:1.f);
  const float travel=bounce?1+.16f*v:v;
  const float x=p.x+travel*dx,y=p.y+travel*dy-4*height*v*(1-v);
  const float alpha=fade*(chip?(bounce?.82f*(1-v):1-.18f*u):std::min(1.f,4*(1-u)));
  const float span=bounce?.16f:1.f;
  line(x,y,x-.055f*span*dx,y-.055f*(span*dy-4*height*(1-2*v)),
       Fade(rgb(255,88,9),alpha),chip?2.3f:1.4f);
  if(chip)diamond(x,y,3*r,2.7f*r,Fade(rgb(118,39,12),alpha));
  diamond(x,y,chip?1.8f:1.2f,chip?2.1f:1.45f,Fade(bounce?rgb(255,122,24):rgb(255,233,135),alpha));
 }
}

inline void rain(){
 if(!game.rain.waveDamage)return;
 const float age=float(game.rainAge());
 const float fade=std::clamp(float(RainEnd-age)*9,0.f,1.f);
 for(int wave=0;wave<RainWaves;wave++){
  const float beat=age-float(rainHitTime(wave));
  if(beat<-.56f||beat>.98f)continue;
  for(int i=0;i<RainSites;i++){
   const auto site=strike(wave,i,age);
   meteor(site,fade);
   eruption(site,fade,(wave+i)%2,i==0);
  }
 }
}

inline void stoneSkin(Vector2 p,bool front,float age,float fade){
 const Color teal=spell_art::tint(Spell::StoneSkin);
 const float rise=sample(eldrin_motion::Ward,age/.56f);
 const float cast=std::max(0.f,1-age/1.26f);
 if(!front){
  const float size=112+49*cast;
  glow({p.x,p.y-31},68,teal,(.10f+cast*.23f)*fade);
  floorMark(Sigil,p,size,age*18+rise*32,fade*(.65f+.35f*cast));
 }
 // Plates rise on the flanks, leaving the face and weapon readable. Loose
 // pieces circle the body on both sides of the player's depth plane.
 if(front)for(float side:{-1.f,1.f}){
  const float floatPhase=std::sin(age*3.4f+side);
  const float height=(34+16*cast+2*floatPhase)*fade;
  const Vector2 at{p.x+side*(35+9*cast+1.6f*floatPhase),p.y-(39+4*floatPhase)*rise*fade};
  glow(at,height*.76f,teal,.39f*fade);
  sprite(Plate,at,height*.9f,height,side*(15+8*cast),fade);
 }
 for(int i=0;i<7;i++){
  const float a=age*1.8f+i*2*PI/7,z=std::sin(a);
  if((z>=0)!=front)continue;
  const float x=p.x+std::cos(a)*(38+12*cast);
  const float y=p.y+z*13-(18+6*(i%3)+4*std::sin(a*2+age))*rise*fade;
  const float size=(16+7*cast+3*(i%3))*fade;
  glow({x,y},size*.67f,teal,.28f*fade);
  spell_art::draw(Spell::StoneSkin,1,{x,y},size,size,45*i+age*32,.96f*fade);
  const float drift=std::fmod(age*.91f+i*.71f,1.f);
  diamond(x+3,y-14-26*drift,1.3f,2.4f,Fade(teal,fade*std::sin(PI*drift)));
 }
}

// A pair of tapered streams sweep from the far shoulder around the waist.
// Split the curve at the hero's depth so the front never covers the face.
inline void furyStream(Vector2 p,bool front,float head,float pulse,float fade){
 constexpr int steps=22;
 Vector2 previous{};
 for(int i=0;i<=steps;i++){
  const float t=float(i)/steps;
  const float a=head-(1-t)*2.12f,depth=std::sin(a);
  const float radius=33+8*t+7*pulse;
  const float y=21-16*depth+13*std::max(0.f,-depth)+7*t+3*std::sin(3*a-head);
  const Vector2 pt={p.x+radius*std::cos(a),p.y-y};
  if(i&&(depth>=0)==front){
   const float power=t*fade,thickness=1+3*t;
   DrawLineEx(previous,pt,thickness*2.35f,Fade(rgb(184,9,24),power*.68f));
   DrawLineEx(previous,pt,thickness,Fade(rgb(255,57,23),power));
   DrawLineEx(previous,pt,thickness*.44f,Fade(rgb(255,199,112),power*power));
   if(i==steps){
    glow(pt,12,rgb(255,58,27),.72f*fade);
    diamond(pt.x,pt.y,2.4f,3.8f,Fade(rgb(255,241,192),fade));
   }
  }
  previous=pt;
 }
}

inline void fury(Vector2 p,bool front,float age,float fade){
 using namespace storm_motion;
 const float pulse=sample(eldrin_motion::Surge,.5f-.5f*std::cos(age*5.2f));
 const float cast=std::max(0.f,1-age/1.26f);
 const float phase=age*4.76f+1.25f*sample(eldrin_motion::Surge,age/.76f);
 if(!front){
  glow({p.x,p.y-29},70,rgb(255,44,16),fade*(.2f+.18f*cast+.055f*pulse));
  floorMark(Vortex,p,112+39*cast+6*pulse,age*136+23*pulse,fade*(.82f+.18f*cast));
  if(cast>0){
   const auto spirit=at(Spirit,1-cast);
   const Vector2 head={p.x+spirit.x,p.y-spirit.up};
   glow(head,61,rgb(230,23,22),.34f*spirit.alpha);
   detail(Spirit,head,spirit.size,spirit.angle,spirit.alpha);
  }
  for(float side:{-1.f,1.f}){
   const auto cut=at(Sweep,(age-(side<0?.075f:0))/.62f);
   detail(Sweep,{p.x+side*cut.x,p.y-cut.up},cut.size,side*cut.angle,cut.alpha,side<0);
  }
 }
 for(int i=0;i<8;i++){
  const float t=std::fmod(age*(1.07f+.055f*(i%3))+.618f*i,1.f);
  const float a=i*2.4f+phase*.57f+t*1.35f,z=std::sin(a);
  if((z>=0)!=front)continue;
  const auto wisp=at(Wisp,t);
  const float x=p.x+std::cos(a)*(42-7*t)+wisp.x;
  const float y=p.y+13*z-wisp.up*(1-.5f*z);
  detail(Wisp,{x,y},wisp.size*(1.1f+.34f*cast-.21f*z),wisp.angle-29*z,wisp.alpha*fade*.87f,i%2);
 }
 furyStream(p,front,phase,cast,fade);
 furyStream(p,front,phase+PI,cast,fade);
 for(int i=0;i<24;i++){
  const float t=std::fmod(age*(.78f+.054f*(i%8))+.618f*i,1.f);
  const float a=i*2.4f+phase*.55f+t*1.9f;
  if((std::sin(a)>=0)!=front)continue;
  const float x=p.x+std::cos(a)*(43-15*t);
  const float y=p.y+std::sin(a)*15-(77+11*(i%4))*t;
  const float alpha=fade*std::sin(PI*t);
  line(x,y,x+std::sin(a)*4,y+5,Fade(rgb(255,76,15),alpha),1.6f);
  diamond(x,y,1,1.8f,Fade(i%3?rgb(255,137,42):rgb(255,232,153),alpha));
 }
}
inline void aura(Vector2 p,bool front){
 if(game.dead())return;
 const double stone=game.enchantmentTime(Spell::StoneSkin),rage=game.enchantmentTime(Spell::Fury);
 if(stone>0)stoneSkin(p,front,float(EnchantmentDuration-stone),std::min(1.f,float(stone)*2.5f));
 if(rage>0)fury(p,front,float(EnchantmentDuration-rage),std::min(1.f,float(rage)*2.5f));
}
}
