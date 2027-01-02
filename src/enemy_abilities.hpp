#pragma once
// Included inside ember after V and realm IDs. Existing attack clips supply
// the poses; these profiles only schedule their anticipation/action/recovery.
enum class EnemyAbility {None,VenomFan,CopperWave,ObsidianCleave,EmberBreath,MarshRoots,LunarPollen,ShardVolley};
struct EnemyAbilityProfile {const char* name;float windup,active,recovery,cooldown,minRange,maxRange,damageScale;DamageType damageType;float duration()const{return windup+active+recovery;}};
inline constexpr float MarshRootsFirstDelay=5.4f,MarshRootsRadius=1.03f,MarshRootsHold=2.2f,MarshRootsFade=.36f;
inline constexpr EnemyAbilityProfile MarshRoots{"Więzy topieli",.92f,.30f,.50f,13.f,.65f,5.6f,0.f,DamageType::Magic};
inline constexpr EnemyAbilityProfile LunarPollen{"Pył zaćmienia",.82f,.34f,.58f,6.8f,1.45f,5.2f,1.17f,DamageType::Magic};
inline constexpr EnemyAbilityProfile ShardVolley{"Wachlarz odłamków",.78f,.56f,.62f,7.2f,1.35f,4.9f,1.20f,DamageType::Magic};
inline constexpr std::array<float,5> ShardAngles={-.54f,-.27f,0,.27f,.54f};
inline constexpr float ShardOrigin=.40f,ShardReach=5.1f,ShardThickness=.23f;
inline constexpr float ShardSpeed=(ShardReach-ShardOrigin)/ShardVolley.active;
inline constexpr float EmberBreathReach=4.8f,AreaCoverPadding=.04f,ShardCoverPadding=.05f,VenomCoverPadding=.12f;
struct PollenPatch {float ahead,radius;};
inline constexpr std::array<PollenPatch,2> PollenPatches={{{2.05f,.82f},{4.25f,1.02f}}};
inline bool insideLunarPollen(V origin,V direction,V target,float edge=0){
 for(auto patch:PollenPatches)if(distance(target,origin+direction*patch.ahead)<=patch.radius+edge)return true;
 return false;
}
inline EnemyAbility enemyAbility(int type){return type==ShardHedgehog?EnemyAbility::ShardVolley:type==EclipseMoth?EnemyAbility::LunarPollen:type==BellKeeper?EnemyAbility::CopperWave:type==10?EnemyAbility::VenomFan:type==9?EnemyAbility::CopperWave:type==16?EnemyAbility::ObsidianCleave:type==17?EnemyAbility::EmberBreath:EnemyAbility::None;}
inline const EnemyAbilityProfile& enemyAbilityProfile(int type){
 static constexpr std::array<EnemyAbilityProfile,5> values={{{"",0,0,0,3,0,0,0,DamageType::Physical},
  {"Jadowity wachlarz",.75f,.15f,.55f,6.2f,.75f,6.f,1.1f,DamageType::Magic},
  {"Miedziana fala",.85f,.58f,.7f,7.2f,.75f,3.3f,1.25f,DamageType::Physical},
  {"Rozłupujący cios",1.05f,.18f,.85f,7.8f,.75f,5.2f,1.55f,DamageType::Physical},
  {"Żarowy oddech",.95f,1.05f,.65f,7.5f,.75f,EmberBreathReach,1.05f,DamageType::Magic}}};
 static constexpr EnemyAbilityProfile toll{"Głos zatopionego dzwonu",1.15f,.85f,.65f,6.5f,.75f,4.8f,1.32f,DamageType::Magic};
 return type==ShardHedgehog?ShardVolley:type==EclipseMoth?LunarPollen:type==BellKeeper?toll:values[int(enemyAbility(type))];
}
inline bool enemyAbilityRealm(int type,WorldLocation realm){return enemyAbility(type)!=EnemyAbility::None&&enemyInfo(type).realm==realm;}
inline V rotateAbilityDirection(V p,float angle){float c=std::cos(angle),s=std::sin(angle);return {p.x*c-p.y*s,p.x*s+p.y*c};}
inline bool insideEnemyCleave(V relative,V direction,float edge=0){
 const float along=relative.x*direction.x+relative.y*direction.y;
 const float side=relative.x*direction.y-relative.y*direction.x;
 return along>=.3f-edge&&along<=5.2f+edge&&std::abs(side)<=.72f+edge;
}
inline bool insideEmberBreath(V relative,V direction,float edge=0){
 const float radius=length(relative),along=relative.x*direction.x+relative.y*direction.y;
 // Project the contact margin onto the axis of the 35-degree half-cone.
 return radius<=EmberBreathReach+edge&&(radius<.15f||along+edge*.573576f>=radius*.819152f);
}
constexpr float CopperWaveInner=.65f,CopperWaveOuter=3.4f;
// The scarab stops approaching just inside its wave. The bell carries
// over the full casting distance, beyond a circling archer.
inline float waveReach(int type){
 return type==BellKeeper?enemyAbilityProfile(type).maxRange:CopperWaveOuter;
}
inline float copperWaveRadius(float phase,float outer=CopperWaveOuter){
 return CopperWaveInner+(outer-CopperWaveInner)*std::clamp(phase,0.f,1.f);
}
// Earliest contact with an expanding annulus, including a moving hero/caster.
// Both circle boundaries have quadratic roots; endpoint-only tests tunnel.
template<class Contact>
inline float expandingWaveContact(V relative,V delta,float radius,float growth,float margin,Contact contact,
                                  float edge=0,bool last=true){
 std::array<double,6> candidates{};int count=0;candidates[count++]=0;candidates[count++]=1;
 const double x=relative.x,y=relative.y,dx=delta.x,dy=delta.y,g=growth;
 const double a=dx*dx+dy*dy-g*g;
 const double approach=x*dx+y*dy-(radius+double(margin))*g;
 auto add=[&](double t){if(t>0&&t<1)candidates[count++]=t;};
 for(double side:{-1.,1.}){
  const double r=radius+side*margin,b=x*dx+y*dy-r*g,c=x*x+y*y-r*r;
  const double disc=b*b-a*c;
  if(disc>=0){
   // Pair the large root with the product of the roots. A wave
   // and the hero can move at nearly the same radial speed.
   const double q=-b-std::copysign(std::sqrt(disc),b);
   if(a!=0)add(q/a);
   if(q!=0)add(c/q);
  }else if(side>0&&a>0){
   // Rounding can move a tangent just outside the outer circle.
   add(-b/a);
  }
 }
 for(int i=1;i<count;i++){double t=candidates[i];int j=i;while(j>0&&candidates[j-1]>t){candidates[j]=candidates[j-1];j--;}candidates[j]=t;}
 auto gap=[&](double t){
  const double u=x+dx*t,v=y+dy*t;
  return std::abs(std::sqrt(u*u+v*v)-(radius+g*t))-margin;
 };
 for(int i=0;i<count;i++){
  const double first=candidates[i],miss=gap(first);
  if(miss>1e-10){
   // Only accept a numerical near miss at closest approach or
   // the actual end of the cast, never at an arbitrary frame end.
   if(miss>edge||(first==1&&!last)||(first==0&&approach<0))continue;
  }
  const double next=i+1<count?candidates[i+1]:first;
  const float end=float(gap((first+next)*.5)<=1e-10?next:first);
  const float hit=contact(float(first),end);
  if(hit<=end)return hit;
 }
 return 2;
}
inline float expandingWaveContact(V relative,V delta,float radius,float growth,float margin){
 return expandingWaveContact(relative,delta,radius,growth,margin,[](float a,float){return a;});
}
