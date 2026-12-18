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
inline constexpr float EmberBreathReach=4.8f,AreaCoverPadding=.04f,ShardCoverPadding=.05f,VenomCoverPadding=.12f;
struct PollenPatch {float ahead,radius;};
inline constexpr std::array<PollenPatch,2> PollenPatches={{{2.05f,.82f},{4.25f,1.02f}}};
inline bool insideLunarPollen(V origin,V direction,V target){
 for(auto patch:PollenPatches)if(distance(target,origin+direction*patch.ahead)<=patch.radius)return true;
 return false;
}
inline EnemyAbility enemyAbility(int type){return type==ShardHedgehog?EnemyAbility::ShardVolley:type==EclipseMoth?EnemyAbility::LunarPollen:type==BellKeeper?EnemyAbility::CopperWave:type==10?EnemyAbility::VenomFan:type==9?EnemyAbility::CopperWave:type==16?EnemyAbility::ObsidianCleave:type==17?EnemyAbility::EmberBreath:EnemyAbility::None;}
inline const EnemyAbilityProfile& enemyAbilityProfile(int type){
 static constexpr std::array<EnemyAbilityProfile,5> values={{{"",0,0,0,3,0,0,0,DamageType::Physical},
  {"Jadowity wachlarz",.75f,.15f,.55f,6.2f,.75f,6.f,1.1f,DamageType::Magic},
  {"Miedziana fala",.85f,.7f,.7f,7.2f,.75f,3.3f,1.25f,DamageType::Physical},
  {"Rozłupujący cios",1.05f,.18f,.85f,7.8f,.75f,5.2f,1.55f,DamageType::Physical},
  {"Żarowy oddech",.95f,1.05f,.65f,7.5f,.75f,EmberBreathReach,1.05f,DamageType::Magic}}};
 static constexpr EnemyAbilityProfile toll{"Głos zatopionego dzwonu",1.15f,.85f,.65f,6.5f,.75f,3.4f,1.32f,DamageType::Magic};
 return type==ShardHedgehog?ShardVolley:type==EclipseMoth?LunarPollen:type==BellKeeper?toll:values[int(enemyAbility(type))];
}
inline bool enemyAbilityRealm(int type,WorldLocation realm){return enemyAbility(type)!=EnemyAbility::None&&enemyInfo(type).realm==realm;}
inline V rotateAbilityDirection(V p,float angle){float c=std::cos(angle),s=std::sin(angle);return {p.x*c-p.y*s,p.x*s+p.y*c};}
inline bool insideEnemyCleave(V relative,V direction){float along=relative.x*direction.x+relative.y*direction.y,side=relative.x*direction.y-relative.y*direction.x;return along>=.3f&&along<=5.2f&&std::abs(side)<=.72f;}
inline bool insideEmberBreath(V relative,V direction){float radius=length(relative);return radius<=EmberBreathReach&&(radius<.15f||relative.x*direction.x+relative.y*direction.y>=radius*.819152f);}
constexpr float CopperWaveInner=.65f,CopperWaveOuter=3.4f;
inline float copperWaveRadius(float phase){return CopperWaveInner+(CopperWaveOuter-CopperWaveInner)*std::clamp(phase,0.f,1.f);}
// Earliest contact with an expanding annulus, including a moving hero/caster.
// Both circle boundaries have quadratic roots; endpoint-only tests tunnel.
inline float expandingWaveContact(V relative,V delta,float radius,float growth,float margin){
 std::array<float,6> candidates{};int count=0;candidates[count++]=0;candidates[count++]=1;
 for(float side:{-1.f,1.f}){
  float r=radius+side*margin,a=delta.x*delta.x+delta.y*delta.y-growth*growth,b=2*(relative.x*delta.x+relative.y*delta.y-r*growth),c=relative.x*relative.x+relative.y*relative.y-r*r;
  auto add=[&](float t){if(t>=0&&t<=1&&count<int(candidates.size()))candidates[count++]=t;};
  if(std::abs(a)<1e-7f){if(std::abs(b)>1e-7f)add(-c/b);}
  else{float d=b*b-4*a*c;if(d>=0){float root=std::sqrt(d);add((-b-root)/(2*a));add((-b+root)/(2*a));}}
 }
 for(int i=1;i<count;i++){float value=candidates[i];int j=i;while(j>0&&candidates[j-1]>value){candidates[j]=candidates[j-1];j--;}candidates[j]=value;}
 for(int i=0;i<count;i++){float t=candidates[i];if(std::abs(length(relative+delta*t)-(radius+growth*t))<=margin+.0001f)return t;}
 return 2;
}
