#pragma once
#include "scarab_wave_art.hpp"
// Combat indicators follow the same height projection as feet and paths.
namespace enemy_ability_art {
inline bool showCastNames=true;
inline Color color(EnemyAbility ability){return ability==EnemyAbility::ShardVolley?rgb(146,199,225):ability==EnemyAbility::LunarPollen?rgb(241,201,133):ability==EnemyAbility::VenomFan?rgb(144,231,103):ability==EnemyAbility::CopperWave?rgb(242,177,103):ability==EnemyAbility::ObsidianCleave?rgb(196,175,253):rgb(255,154,69);}
inline void ring(V center,float radius,Color tint,float width=2){
 for(int i=0;i<48;i++){float a=i*2*PI/48,b=(i+1)*2*PI/48;DrawLineEx(screen(center+V{std::cos(a),std::sin(a)}*radius),screen(center+V{std::cos(b),std::sin(b)}*radius),width,tint);}
}
inline void cone(V center,V direction,float radius,float angle,Color fill,Color edge){
 Vector2 root=screen(center);for(int i=0;i<20;i++){
  V a=center+rotateAbilityDirection(direction,-angle+i*2*angle/20)*radius,b=center+rotateAbilityDirection(direction,-angle+(i+1)*2*angle/20)*radius;
  poly({root,screen(a),screen(b)},fill);DrawLineEx(screen(a),screen(b),1.8f,edge);
 }
 DrawLineEx(root,screen(center+rotateAbilityDirection(direction,-angle)*radius),1.7f,edge);DrawLineEx(root,screen(center+rotateAbilityDirection(direction,angle)*radius),1.7f,edge);
}
inline void cleave(const Enemy& e,Color fill,Color edge){
 V side{-e.abilityDirection.y*.72f,e.abilityDirection.x*.72f},a=e.pos+e.abilityDirection*.3f,b=e.pos+e.abilityDirection*5.2f;
 Vector2 p[]={screen(a-side),screen(b-side),screen(b+side),screen(a+side)};poly({p[0],p[1],p[2],p[3]},fill);for(int i=0;i<4;i++)DrawLineEx(p[i],p[(i+1)%4],2,edge);
}
inline bool breathBehind(const Enemy& e){
 return e.type==EmberDrakeType&&caldera_quadruped::pose(e.type,e.animation,-1,-1).axes.y<-.42f;
}
inline void drakeBreath(const Enemy& e);
inline void ground(){
 for(const auto& e:game.enemies){if(!e.alive||!e.abilityBusy()||!game.enemyAbilityAvailable(e))continue;
  if(e.keeperRootsCasting){
   if(e.abilityAge<MarshRoots.windup)marsh_roots_art::warning(e);
   else if(marsh_roots_art::visibleMiss(e)){
    const float elapsed=e.abilityAge-MarshRoots.windup;
    marsh_roots_art::soil(e.keeperRootsTarget,elapsed,1.f-marsh_leech::ease((elapsed-MarshRoots.active)/MarshRootsFade));
   }
   continue;
  }
  Vector2 at=screen(e.pos);if(at.x<-340||at.x>WorldW+340||at.y<-180||at.y>WorldH+300)continue;
  const auto& spec=enemyAbilityProfile(e.type);EnemyAbility ability=enemyAbility(e.type);Color tint=color(ability);float progress=std::min(1.f,e.abilityAge/spec.windup);bool warning=e.abilityAge<spec.windup,active=e.abilityAge<spec.windup+spec.active;
  float alpha=warning?.1f+.12f*progress:active?.3f:.08f;
  if(ability==EnemyAbility::ShardVolley){
   for(float angle:ShardAngles){
    const V dir=rotateAbilityDirection(e.abilityDirection,angle);
    if(warning){
     const auto end=screen(e.pos+dir*ShardReach);
     DrawLineEx(screen(e.pos+dir*ShardOrigin),end,1.1f,Fade(tint,.21f+.36f*progress));
    }else if(active){
     const float t=(e.abilityAge-spec.windup)/spec.active;
     const float reach=ShardOrigin+(ShardReach-ShardOrigin)*t;
     if(!game.clearShardRay(e.pos,dir,reach))continue;
     const V atWorld=e.pos+dir*reach;
     auto tip=screen(atWorld+dir*.16f),back=screen(atWorld-dir*.23f);
     tip.y-=12+5*std::sin(t*PI);back.y-=12+5*std::sin(t*PI);
     const Vector2 mid{(tip.x+back.x)*.5f,(tip.y+back.y)*.5f};
     const float dx=tip.x-back.x,dy=tip.y-back.y,n=std::max(1.f,std::hypot(dx,dy));
     const Vector2 a{mid.x-dy/n*2.7f,mid.y+dx/n*2.7f},b{mid.x+dy/n*2.7f,mid.y-dx/n*2.7f};
     poly({tip,a,back},rgb(188,216,226));poly({tip,back,b},rgb(86,125,158));
    }
   }
  }else if(ability==EnemyAbility::LunarPollen){
   const float after=std::max(0.f,e.abilityAge-spec.windup);
   const float opacity=warning?.32f+.56f*progress:std::max(0.f,1.f-after/.62f);
   for(auto patch:PollenPatches){
    const V patchAt=e.pos+e.abilityDirection*patch.ahead;
    ring(patchAt,patch.radius,Fade(tint,opacity),1.4f);
    for(int i=0;i<16;++i){
     const float angle=i*2.399963f+float(e.id%11)*.4f+e.abilityAge*.42f;
     const float radius=patch.radius*(.22f+.72f*float((i*7)%16)/15.f)*(warning?1.f:1.f+after*.65f);
     auto mote=screen(patchAt+V{std::cos(angle),std::sin(angle)}*radius);
     mote.y-=(warning?(1-progress)*(15+i%5):std::sin(std::min(1.f,after/.7f)*PI)*(9+i%9));
     DrawCircleV(mote,i%4==0?1.9f:1.15f,Fade(i%3?tint:rgb(207,195,244),opacity));
    }
   }
  }else if(ability==EnemyAbility::VenomFan){
   if(warning){cone(e.pos,e.abilityDirection,6,.34f,Fade(tint,alpha*.65f),Fade(tint,.7f));for(float angle:{-.28f,0.f,.28f})DrawLineEx(screen(e.pos+e.abilityDirection*.5f),screen(e.pos+rotateAbilityDirection(e.abilityDirection,angle)*6),1.3f,Fade(tint,.55f));}
  }else if(ability==EnemyAbility::CopperWave){
   if(e.type==BellKeeper){float phase=std::clamp((e.abilityAge-spec.windup)/spec.active,0.f,1.f);float radius=warning?CopperWaveOuter*(1-progress)+CopperWaveInner*progress:copperWaveRadius(phase);terrain_surface::ring(e.pos,radius,Fade(rgb(180,218,183),active?.91f:.30f));terrain_surface::ring(e.pos,radius+.11f,Fade(rgb(104,160,143),.55f));}
   else scarab_wave_art::draw(e,spec);
  }else if(ability==EnemyAbility::ObsidianCleave){
   cleave(e,Fade(tint,alpha),Fade(tint,warning?.8f:active?1.f:.18f));
   if(warning){
    for(int i=0;i<5;i++){
     Vector2 p=screen(e.pos+e.abilityDirection*(.7f+i));
     diamond(p.x,p.y,6+progress*4,3,Fade(tint,.28f+.56f*progress));
    }
   }else if(active){
    Vector2 a=screen(e.pos+e.abilityDirection*.4f),b=screen(e.pos+e.abilityDirection*5.2f);
    DrawLineEx(a,b,4,Fade(WHITE,.82f));
   }
  }else{
   if(warning||active)cone(e.pos,e.abilityDirection,4.8f,.610865f,Fade(tint,alpha),Fade(tint,warning?.8f:.45f));
   if(breathBehind(e))drakeBreath(e);
  }
 }
}
// Draw warnings after all world sprites and lighting, including tall shrines.
inline void castNames(){
 if(!showCastNames)return;
 for(const auto& e:game.enemies){
  if(!e.alive||!e.abilityBusy()||e.keeperRootsCasting||!game.enemyAbilityAvailable(e))continue;
  const auto& spec=enemyAbilityProfile(e.type);
  if(e.abilityAge>=spec.windup)continue;
  const auto at=screen(e.pos);
  const float y=at.y-enemyInfo(e.type).visualHeight-35;
  if(at.x<-110||at.x>WorldW+110||y<-24||y>WorldH)continue;
  const float width=textWidth(spec.name,15);
  rect(at.x-width/2-7,y,width+14,23,rgb(15,20,28,234));
  txt(spec.name,at.x-width/2,y+3,15,color(enemyAbility(e.type)));
 }
}
inline void glob(const VenomGlob& value){
 Vector2 p=screen(value.pos),d{(value.velocity.x-value.velocity.y)*40,(value.velocity.x+value.velocity.y)*20};float n=std::hypot(d.x,d.y);if(n<.001f)return;d.x/=n;d.y/=n;p.y-=35;
 for(int i=4;i>=1;i--)ellipse(p.x-d.x*i*4,p.y-d.y*i*4,5-i*.65f,4-i*.5f,Fade(rgb(110,199,76),.6f-i*.09f));
 ellipse(p.x,p.y,5.5f,5,rgb(118,204,69));ellipse(p.x-1,p.y-1.5f,2.7f,2.4f,rgb(225,255,159));
}
inline void breathFallback(const Enemy& e){
  for(int ray=-2;ray<=2;ray++)for(int part=0;part<8;part++){
   float angle=ray*.23f,travel=.65f+part*.53f;V world=e.pos+rotateAbilityDirection(e.abilityDirection,angle)*travel;Vector2 p=screen(world);float wave=std::sin(game.time*21+part*1.7f+ray);p.y-=36-part*2+wave*4;
   float size=5+part*.8f;Color tint=part%2?rgb(255,124,47):rgb(255,182,70);ellipse(p.x,p.y,size,size*.7f,Fade(tint,.6f));
   poly({{p.x-size*.7f,p.y},{p.x+wave*3,p.y-size*(1.7f+.2f*wave)},{p.x+size*.7f,p.y}},Fade(tint,.65f));
   if(part<5)ellipse(p.x,p.y-1,size*.4f,size*.4f,Fade(rgb(255,236,165),.65f));
  }
}
inline void drakeBreath(const Enemy& e){
 const auto& spec=enemyAbilityProfile(e.type);
 const float elapsed=e.abilityAge-spec.windup;
 const auto feet=screen(e.pos);
 const auto mouth=volcano_actors::drake_art::mouth(e,feet,e.abilityAge/spec.duration());
 const auto tip=e.pos+e.abilityDirection*4.73f;
 auto end=screen(tip);
 end.y-=std::max(26.f,(feet.y-mouth.y)*.68f);
 // Over a descending slope the ground target can project onto the jaw.
 // Keep the hot plume above the target with readable depth in that view.
 const auto flatStart=screenFlat(e.pos),flatEnd=screenFlat(tip);
 const Vector2 axis{flatEnd.x-flatStart.x,flatEnd.y-flatStart.y};
 const float axisLength=std::max(1.f,std::hypot(axis.x,axis.y));
 const float depth=((end.x-mouth.x)*axis.x+(end.y-mouth.y)*axis.y)/axisLength;
 const float correction=std::max(0.f,.55f*axisLength-depth)/axisLength;
 end.x+=axis.x*correction;end.y+=axis.y*correction;
 const float dx=end.x-mouth.x,dy=end.y-mouth.y;
 const float angle=std::atan2(dy,dx)*RAD2DEG;
 using caldera_attack_art::Clip;
 if(elapsed<0){
  const float charge=e.abilityAge/spec.windup;
  caldera_attack_art::draw(Clip::Cinder,mouth,{13+20*charge,13+14*charge},angle,charge,.12f+.68f*charge,{.64f,.5f});
 }else if(elapsed<spec.active){
  if(!caldera_attack_art::atlas.id){breathFallback(e);return;}
  const auto left=screen(e.pos+rotateAbilityDirection(e.abilityDirection,-.610865f)*4.73f);
  const auto right=screen(e.pos+rotateAbilityDirection(e.abilityDirection,.610865f)*4.73f);
  const float width=std::abs((right.y-left.y)*dx-(right.x-left.x)*dy)/std::max(1.f,std::hypot(dx,dy));
  caldera_attack_art::drawBreath(mouth,end,width,elapsed,spec.active);
 }else{
  const float fade=std::max(0.f,1-(elapsed-spec.active)/.24f);
  if(fade>0)caldera_attack_art::draw(Clip::Cinder,mouth,{24,16},angle,.72f,fade*.30f,{.64f,.5f});
 }
}
inline void air(){
 using caldera_attack_art::Clip;
 for(const auto& e:game.enemies){
  if(!e.alive)continue;
  if(e.type==VolcanoBossType&&e.eruptionWindup>0&&!volcano_actors::basalt::art.id){
   Vector2 at=screen(e.pos);float charge=1-e.eruptionWindup/.95f;
   if(at.x>-140&&at.x<WorldW+140&&at.y>-100&&at.y<WorldH+200){
    at.y-=enemyInfo(e.type).visualHeight*.56f;
    caldera_attack_art::draw(Clip::Cinder,at,{54+38*charge,40+22*charge},-72,charge,.35f+.54f*charge,{.64f,.5f});
   }
  }
  if(!e.abilityBusy())continue;
  const auto& spec=enemyAbilityProfile(e.type);
  const V direction=e.abilityDirection;
  const Vector2 origin=screen(e.pos),target=screen(e.pos+direction*4.8f);
  if(origin.x<-350||origin.x>WorldW+350||origin.y<-210||origin.y>WorldH+260)continue;
  const float angle=std::atan2(target.y-origin.y,target.x-origin.x)*RAD2DEG;
  const float elapsed=e.abilityAge-spec.windup;
  if(enemyAbility(e.type)==EnemyAbility::ObsidianCleave){
   if(elapsed<0){
    float charge=e.abilityAge/spec.windup;
    const auto socket=volcano_actors::sentinelBladePoint(e);
    const Vector2 blade{origin.x+socket.x,origin.y+socket.y};
    caldera_attack_art::draw(Clip::Cleave,blade,{44+40*charge,32+24*charge},angle-20,charge*.23f,.18f+.54f*charge);
   }else if(elapsed<.60f){
    Vector2 start=screen(e.pos+direction*.30f),end=screen(e.pos+direction*5.2f);
    Vector2 center{start.x+(end.x-start.x)*.44f,start.y+(end.y-start.y)*.44f-22};
    float travel=std::hypot(end.x-start.x,end.y-start.y);
    caldera_attack_art::draw(Clip::Cleave,center,{travel*1.05f,94},angle,elapsed/.60f);
   }
  }else if(e.type==EmberDrakeType&&!breathBehind(e))drakeBreath(e);
 }
}
}
