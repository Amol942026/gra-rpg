#pragma once
#include "animation.hpp"
#include "spear_motion.hpp"
#include "spear_timing.hpp"
#include "weapon_attack_timing.hpp"
#include "sound_events.hpp"
#include "power_attack.hpp"
#include "spell_definitions.hpp"
#include "entity_info.hpp"
#include "collision_grid.hpp"
#include "marsh_footprints.hpp"
#include "marsh_leech_gait.hpp"
#include "enemy_death_motion.hpp"
#include "loot.hpp"
#include "commerce.hpp"
#include "treant_gait.hpp"
#include "guardian_gait.hpp"
#include "forest_gait.hpp"
#include "generated/spider_step.hpp"
#include "generated/sun_wind.hpp"
#include "forest_boar_motion.hpp"
#include "cinderhorn_gait.hpp"
#include "desert_motion.hpp"
#include <algorithm>
#include <cstring>
#include <cstdint>
#include <array>
#include <cmath>
#include <queue>
#include <random>
#include <string>
#include "hero_name.hpp"
#include <vector>
#include "generated/guardian_throw_data.hpp"
#include "generated/guardian_shatter_data.hpp"
#include "generated/creature_motion_data.hpp"
#include "generated/hero_hit_reaction_data.hpp"
#include "generated/hero_impact_data.hpp"
#include "generated/copper_owl_flight.hpp"

namespace ember {
constexpr int LegacyMapSize=72,PreviousMapSize=102,MapSize=144, BagSize=25, EquipSize=6;
// BagSize is the five-row viewport shared by the HUD and shop.
constexpr int InitialBagSlots=30, BagUpgradeSlots=5, DeveloperBagLimit=400;
constexpr std::array<int,3> BagUpgradePrices={200,500,1000};
constexpr int UpgradeCapacity=BagUpgradeSlots*int(BagUpgradePrices.size());
constexpr int MaxBagSlots=InitialBagSlots+UpgradeCapacity;
constexpr int MaxDeveloperBagSlots=DeveloperBagLimit+UpgradeCapacity;
constexpr int WorldExpansionRevision=2;
constexpr int RegionalEncountersPerRealm=4;
constexpr int MushroomCount=48,MushroomHealing=10;
inline std::int64_t experienceForLevel(int level){std::int64_t n=std::clamp(level,1,100000);return 100*n+2*n*(n-1);}
constexpr int WeaponWheelSize=8;
constexpr float BowNockDuration=.60f,BowMinDrawTime=.12f;
constexpr float BowDrawDuration=1.4f,BowMinRange=2,BowMaxRange=12,BowCooldown=.38f;
constexpr float MapWalkMin=1.6f,MapWalkMax=MapSize-2.6f;

constexpr float WalkSpeed=3.8f, BootsSpeed=4.3f;
constexpr float RunMultiplier=1.5f;
constexpr float EnemySightRange=6.5f,PatrolRadius=2.5f,PatrolSpeedFactor=.6f;
constexpr int BoarType=4;
constexpr float GuardianPunchWindup=36.f/60,GuardianPunchRecovery=22.f/60;
constexpr float TreantSwingWindup=47.f/60,TreantSwingRecovery=25.f/60;
inline constexpr float meleeWindup(int type){
 return type==3?GuardianPunchWindup:type==7?TreantSwingWindup:type==FireImpType?.66f:
        type==DuneJackalType?.47f:type==GlassReaperType?.68f:type==BellKeeper?1.10f:
        type==MarshLeech?marsh_leech::BiteWindup:.42f;
}
inline constexpr float meleeRecovery(int type){
 return type==3?GuardianPunchRecovery:type==7?TreantSwingRecovery:
        type==DuneJackalType?.30f:type==GlassReaperType?.42f:type==BellKeeper?.56f:
        type==MarshLeech?marsh_leech::BiteRecovery:.22f;
}
struct MeleeLunge {float duration,speed,clearance;};
inline constexpr MeleeLunge meleeLunge(int type){
 switch(type){
 case MarshLeech:return {marsh_leech::BiteBurst,marsh_leech::BiteSpeed,.025f};
 case DuneJackalType:return {.14f,5.2f,.12f};
 case CinderhornType:return {.14f,3.4f,.12f};
 default:return {};
 }
}
constexpr float BoarChargeFirstDelay=.65f,BoarChargeCooldown=4.5f,BoarChargeWindup=.55f;
constexpr float BoarChargeDuration=.7f,BoarChargeRecovery=.6f,BoarChargeSpeed=9.5f;
constexpr float BoarChargeMinRange=2.2f,BoarChargeDamageMultiplier=2.f,HeroBodyRadius=.28f;
struct ChargeProfile {float windup,duration,recovery,speed,cooldown,minRange,multiplier;};
inline constexpr ChargeProfile BoarCharge{BoarChargeWindup,BoarChargeDuration,BoarChargeRecovery,
 BoarChargeSpeed,BoarChargeCooldown,BoarChargeMinRange,BoarChargeDamageMultiplier};
inline constexpr ChargeProfile CinderhornCharge{.74f,.66f,.64f,10.2f,5.2f,2.7f,1.8f};
inline constexpr ChargeProfile IbexCharge{.72f,.48f,.78f,9.1f,6.1f,2.6f,1.46f};
inline constexpr ChargeProfile LynxPounce{.48f,.44f,.56f,9.0f,5.8f,2.05f,1.37f};
inline constexpr float IbexStridePixels=74.f,LynxStridePixels=67.f,HedgeStridePixels=33.f;
inline void advanceHighlandGait(AnimationState& state,int type,float dx,float dy,float dt,bool faceMovement){
 const float before=state.moveBlend;
 const auto previous=state.travelAxis;
 desert_motion::advance(state,dx,dy,dt,faceMovement,type==FrostLynx?LynxStridePixels:HedgeStridePixels,4.9f,TurnPlane::Ground);
 const float target=state.moving?1.f:0.f;
 const float response=(type==FrostLynx?10.f:13.f)*(state.moving?1.f:.82f);
 state.moveBlend=target+(before-target)*std::exp(-response*std::max(0.f,dt));
 if(state.moveBlend<.0001f)state.moveBlend=0;
 // Carry the current step through a turn, including a change of travel direction
 // while the head is still facing a target.
 if(state.moving&&(previous.x!=0||previous.y!=0)){
  const float angle=std::atan2(previous.y,previous.x),desired=std::atan2(state.travelAxis.y,state.travelAxis.x);
  const float next=angle+std::remainder(desired-angle,2*AnimationPi)*(1-std::exp(-13.f*dt));
  state.travelAxis={std::cos(next),std::sin(next)};
 }
}
inline constexpr const ChargeProfile& chargeProfile(int type){return type==FrostLynx?LynxPounce:type==SlateIbex?IbexCharge:type==CinderhornType?CinderhornCharge:BoarCharge;}
inline constexpr bool chargingSpecies(int type){return type==BoarType||type==CinderhornType||type==SlateIbex||type==FrostLynx;}
constexpr float MeleeRange=2.1f, SwingDuration=.32f, SwingCooldown=.46f;
// Count grazing a solid obstacle as cover, including the last few
// ulps of a stride stored in world coordinates. Apply to both sides.
constexpr float MeleeCoverPadding=.04f+.00001f, CinderRadius=.12f;
// A straight hostile shot cannot cover this distance inside any map, even
// from corner to corner. The actual stopping point is swept against its rim.
constexpr float HostileFlight=2.f*MapSize;
constexpr size_t MaxHostileShots=2048;
constexpr float CinderSpeed=7.5f, VenomSpeed=6.f;
constexpr float RollDuration=.4f, RollSpeed=7.f, RollCooldown=1.2f, RollProtection=.28f;
// The protected interval ends at 280 ms. Float countdowns for the roll and
// the incoming hit can drift apart by a few microseconds at high frame rates.
inline constexpr bool rollProtects(float age){return age+.000002f<RollProtection;}
// Subtracting frame deltas for up to 3.5 s can leave 46 microseconds at
// 20–360 Hz. Snap to the action boundary so the first free press works.
template<class Seconds> inline void tickActionTimer(Seconds& left,float dt){
 if(dt>0)left=left<=dt+.00005f?0.f:left-dt;
}
constexpr float FireballCost=10,FireballCooldown=.8f,FireballSpeed=8,FireballRange=8,ManaRegenInterval=5;
// Keep the initial value identical to the 32-bit timer stored through v64.
constexpr double VarkhorFirstDelay=2.8f;
constexpr float BoulderWindup=guardian_motion::Windup,BoulderRecovery=guardian_motion::Recovery,BoulderFirstDelay=.5f,BoulderCooldown=3.5f;
constexpr float BoulderMinRange=2.5f,BoulderMaxRange=EnemySightRange,BoulderSpeed=11.f,BoulderMinFlight=.2f;
constexpr float BoulderDamage=24,BoulderImpactRadius=.72f,BoulderRadius=.38f,GuardianBodyScale=guardian_gait::Scale,BoulderSpriteSize=76;
constexpr float BoulderKnockbackRadius=1.6f,BoulderKnockbackDuration=.48f,BoulderKnockbackDistance=1.35f;
constexpr float HeroKnockdownDuration=1.85f;
constexpr float HeroHitReactionDuration=hero_hit_reaction::data::Duration;
constexpr size_t MaxBoulders=8,MaxBoulderImpacts=24;
constexpr float BoulderImpactClock=.4f; // Preserve the v2 save clock; phase spans the longer Synfig clip.
enum class Attribute { Strength,MagicPower,Defense,MagicDefense,Vitality,Mana,Count };
constexpr int AttributeCount=int(Attribute::Count),PointsPerLevel=5;
using Attributes=std::array<int,AttributeCount>;
enum class Skill { StrongCut,PiercingArrow,Healing,Cleave,DoubleThrust,Skewer,Count };
constexpr int SkillCount=int(Skill::Count),SkillSlotCount=3,SkillPointsPerLevel=1;
using SkillRanks=std::array<int,SkillCount>;
constexpr float StrongCutCost=10,PiercingArrowCost=20,StrongCutDuration=.50f,StrongCutCooldown=1.2f,PiercingArrowCooldown=1.5f;
constexpr int CriticalChancePercent=5;
constexpr float CriticalMultiplier=2.5f,HealingCost=20,HealingAmount=30,HealingCooldown=1.f,HealingDuration=.85f;
struct SkillProfile {const char* name;const char* weaponName;const char* label;Kind weapon;int mana;float cooldown;const char* effect;};
inline constexpr std::array<SkillProfile,SkillCount> SkillProfiles{{
 {"Mocne cięcie","Miecz","CIĘCIE",Kind::Sword,10,StrongCutCooldown,"Trafia przeciwników przed bohaterem w zasięgu miecza."},
 {"Przeszywająca strzała","Łuk","STRZAŁA",Kind::Bow,20,PiercingArrowCooldown,"Przygotuj X, następnie naciągnij i puść LPM."},
 {"Leczenie","Każda broń","LECZENIE",Kind::None,20,HealingCooldown,"Przywraca do 30 HP."},
 {"Rozłupanie","Topór","ROZŁUPANIE",Kind::Axe,14,1.6f,"Szeroki cios trafia cele przed bohaterem."},
 {"Podwójne pchnięcie","Sztylet","PCHNIĘCIA",Kind::Dagger,12,1.25f,"Dwa szybkie pchnięcia w najbliższy cel."},
 {"Przebicie","Włócznia","PRZEBICIE",Kind::Spear,14,1.6f,"Długie pchnięcie przebija cele w jednej linii."}
}};
inline const SkillProfile& skillProfile(Skill skill){return SkillProfiles[int(skill)];}
inline const char* skillName(Skill skill){return skillProfile(skill).name;}
inline constexpr float SkillAxeReach=2.55f,SkillDaggerReach=1.85f;
inline constexpr float SkillDaggerSecond=14.f/60;
struct V { float x=0,y=0; V operator+(V b)const{return{x+b.x,y+b.y};} V operator-(V b)const{return{x-b.x,y-b.y};} V operator*(float s)const{return{x*s,y*s};} };
struct SpearContact {V ray;float height;};
inline float length(V v){return std::sqrt(v.x*v.x+v.y*v.y);}
inline float distance(V a,V b){return length(a-b);}
inline V normalized(V v){float n=length(v);return n>.001f?v*(1/n):V{};}
inline constexpr float EnemyImpactLife=.24f,EnchantedImpactLife=.60f;
inline constexpr float EnemyHitRecovery=.18f;
inline constexpr float enemyHitRecovery(int type){
 constexpr float marshHurt[]={.30f,.26f,.32f,.36f};
 return type==CopperOwl?.34f:marshEnemy(type)?marshHurt[type-PeatToad]:EnemyHitRecovery;
}
#include "forest_layout.hpp"
#include "tower_layout.hpp"
#include "desert_layout.hpp"
#include "volcano_layout.hpp"
#include "caldera_rifts.hpp"
#include "marsh_layout.hpp"
#include "ridge_layout.hpp"
#include "field_sites.hpp"
#include "treasure.hpp"
#include "terrain_height.hpp"
#include "volcano_roads.hpp"
#include "enemy_abilities.hpp"
enum class CobraQuest { Available, Accepted, Delivered };
enum class DawnQuest {Seeking,Returning,AtTower};
struct Ground { int id; Item value; V pos; WorldLocation location=WorldLocation::Forest; int floor=0; };
struct Prop { V pos; int type; float size; };
enum class EnemyBehavior { Idle,Patrol,Chase,Return };
inline V flankImpulse(const AnimationState& state,int side){
 const auto forward=actorFacing(state.facingInitialized?state.facingAngle:int(state.direction)*AnimationPi/4);
 const float x=forward.y*.5f,y=-forward.x*ActorGroundSquash;
 return normalized({x+y,-x+y})*float(side);
}
// Authored encounters use lower IDs. Keep test summons distinguishable in saves.
constexpr int FirstSummonedEnemyId=10000;
constexpr bool summonedEnemyId(int id){return id>=FirstSummonedEnemyId;}
struct VarkhorPunchAim {V target{};int arm=0;};
constexpr int KeeperRightHand=-1,KeeperLeftHand=1;
inline int keeperLiftArc(float across,float depth){
 // Lock the outer arc at windup, including three-quarter views. A diagonal
 // target is on the other side of the projected chest from the near shoulder.
 if(depth>.75f*std::abs(across))return -1;
 return (std::abs(across)>.0001f*std::abs(depth)?across:depth)<0.f?-1:1;
}
inline int keeperTargetLiftArc(V toHero,int hand){
 return keeperLiftArc(-hand*(toHero.x-toHero.y),(toHero.x+toHero.y)*.5f/ActorGroundSquash);
}
enum class HitSource { Ordinary, BowArrow };
struct Enemy {
 int id,type; V pos,home; float hp,maxHp; double attack=0; float flash=0,windup=0; bool alive=true; AnimationState animation{}; float strike=0;
 V recoil{};
 std::array<Item,CorpseLootSize> loot{};
 EnemyBehavior behavior=EnemyBehavior::Idle;
 V patrolGoal{};float patrolWait=0,patrolBlocked=0;unsigned patrolSequence=0;bool patrolGoalActive=false;
 double sandPrisonCd=SandPrisonInterval;float sandCastPulse=0;int sandPrisonCasts=0;
 double boulderCd=BoulderFirstDelay;float boulderWindup=0,boulderRecovery=0;V boulderTarget{};int boulderThrows=0;
 double boarChargeCd=BoarChargeFirstDelay;float boarWindup=0,boarRush=0,boarRecovery=0;
 V boarAim{},boarDirection{};bool boarHit=false;int boarCharges=0;
 bool boarBusy()const{return type==BoarType&&(boarWindup>0||boarRush>0||boarRecovery>0);}
 bool chargeBusy()const{return chargingSpecies(type)&&(boarWindup>0||boarRush>0||boarRecovery>0);}
 double eruptionCd=VarkhorFirstDelay;float eruptionWindup=0;int eruptions=0;
 VarkhorPunchAim varkhorPunch{};
 int keeperPunchSide=KeeperRightHand,keeperPunchArc=0;
 V keeperPunchAim{};
 float keeperStepPhase=0,keeperStepWeight=0;
 ridge::Flight owlFlight=ridge::Flight::Watch;
 float owlClock=0;double owlCooldown=1;V owlFrom{},owlTarget{};bool owlWhistled=false;
 // During the storm owlTarget is the funnel's ground contact, independent of the hero.
 double owlGustCd=ridge::GustDelay;
 double owlStormCd=ridge::StormDelay;float owlStormHit=0;
 float owlClockCarry=0; // Preserve the clock's sub-ULP remainder across saves.
 V owlStormVelocity{};
 // Long cooldowns must stay aligned with the shorter melee recovery.
 double keeperRootsCd=MarshRootsFirstDelay;
 bool keeperRootsCasting=false;
 V keeperRootsTarget{};
 double abilityCd=3;
 float abilityAge=-1;V abilityDirection{};int abilityMask=0,abilityCasts=0;
 float abilityAgeCarry=0; // Preserve the timing of the final pulse during a long cast.
 V hitDirection{}; // Short-lived visual impulse, independent of collision recoil.
 V deathDirection{}; // World-space impulse of the last hit, retained by the corpse.
 // The live pose is captured on a lethal hit. The presentation finishes on
 // load, while the corpse and its loot already exist at the moment of death.
 AnimationState deathMotion{};
 float deathElapsed=-1,deathAttack=0,deathAction=-1,deathSpecial=-1;
 float deathWindup=0,deathStrike=0,deathFlash=0,deathCharge=-1;
 bool deathChargeHit=false;
 marsh_leech::Grip crawlGrip{};
 // Replanning from a slightly different position can change the next hit.
 // Save the remaining route and the timers that govern rerouting and queues.
 struct Detour {
  std::vector<V> turns;
  V target{},progressFrom{};
  float progressTime=0,queueDelay=0;
  bool unreachable=false;
  // A cached zero-length search result. It can be recomputed after loading.
  bool inspected=false;
 } detour{};
 // A stride can be shorter than a screen pixel. Carry the rounding
 // error of the last addition, never the part blocked by a collision.
 V strideRemainder{};
 bool dying()const{return !alive&&deathElapsed>=0;}
 // Body, hover mask and shadow lock on the cue frame. The remaining time
 // is available to ground particles while the corpse stays still.
 float fallTimeScale()const{
  if(type==CopperOwl&&summonedEnemyId(id))
   return copper_owl_motion::FallContactSeconds/enemy_death::groundContactTime(CopperOwl);
  return 1.f;
 }
 float contactTime()const{return enemy_death::groundContactTime(type)*fallTimeScale();}
 bool corpseGrounded()const{return !alive&&(!dying()||deathElapsed>=contactTime());}
 float deathProgress()const{return dying()?std::min(1.f,deathElapsed/(enemy_death::duration(type)*fallTimeScale())):1.f;}
 int deathSide()const{
  if(deathDirection.x==0&&deathDirection.y==0)return 1;
  const float angle=animation.facingInitialized?animation.facingAngle:int(animation.direction)*AnimationPi/4;
  const auto forward=actorFacing(angle);
  const float x=deathDirection.x-deathDirection.y,y=(deathDirection.x+deathDirection.y)*.5f/ActorGroundSquash;
  const float lateral=x*forward.y-y*forward.x;
  if(std::abs(lateral)>.0001f)return lateral<0?-1:1;
  return x*forward.x+y*forward.y<0?-1:1;
 }
 int deathScreenSide()const{
  if(deathDirection.x==0&&deathDirection.y==0)return 0;
  const float x=deathDirection.x-deathDirection.y;
  // Clockwise screen rotation moves an upright sprite's top to the right.
  if(std::abs(x)>.0001f)return x<0?-1:1;
  return deathDirection.x+deathDirection.y<0?-1:1;
 }
 float volcanoAction()const{
  return abilityBusy()?abilityAction():eruptionWindup>0?1-eruptionWindup/.95f:
         windup>0?.45f*(1-windup/meleeWindup(type)):strike>0?.45f+.55f*(1-strike/meleeRecovery(type)):-1;
 }
 V hitLean()const{
  if(!alive||flash<=0)return {};
  const float age=std::clamp(1-flash/enemyHitRecovery(type),0.f,1.f);
  const bool heavy=type==3||type==11||type==18;
  const float strength=(heavy?.058f:.105f)*(1-age)*std::cos(age*AnimationPi*1.65f);
  const V projected=normalized({(hitDirection.x-hitDirection.y)*2,hitDirection.x+hitDirection.y});
  return {strength*projected.x,strength*.62f*projected.y};
 }
 bool abilityBusy()const{return abilityAge>=0&&enemyAbility(type)!=EnemyAbility::None;}
 float lunarWingPhase(float now)const{
  // Casting changes the wing stroke through the pose, without resetting its clock.
  const float clock=now*1.9f+std::fmod(id*.217f,1.f);
  return clock-std::floor(clock);
 }
 float lynxLandingFrom=.82f;
 float ridgeSpecialPose()const{
  if(type==FrostLynx){
   if(boarWindup>0)return .25f*(1-boarWindup/LynxPounce.windup);
   if(boarRush>0)return .25f+.57f*(1-boarRush/LynxPounce.duration);
   if(boarRecovery>0)return lynxLandingFrom+(1-lynxLandingFrom)*(1-boarRecovery/LynxPounce.recovery);
  }
  if(type==ShardHedgehog&&abilityBusy())return std::clamp(abilityAge/abilityProfile().duration(),0.f,1.f);
  return -1;
 }
 float ridgeAttackPhase()const{
  if(boarWindup>0)return .58f*(1-boarWindup/chargeProfile(type).windup);
  if(boarRush>0)return .66f+.18f*(1-boarRush/chargeProfile(type).duration);
  if(abilityBusy())return .62f*std::min(1.f,abilityAge/abilityProfile().windup)
                       +.38f*std::clamp((abilityAge-abilityProfile().windup)/abilityProfile().active,0.f,1.f);
  if(windup>0)return .58f*(1-windup/meleeWindup(type));
  if(strike>0)return .58f+.42f*(1-std::min(1.f,strike/meleeRecovery(type)));
  return -1;
 }
 EnemyAbility activeAbility()const{return keeperRootsCasting?EnemyAbility::MarshRoots:enemyAbility(type);}
 const EnemyAbilityProfile& abilityProfile()const{return keeperRootsCasting?MarshRoots:enemyAbilityProfile(type);}
 void endAbility(){abilityAge=-1;abilityAgeCarry=0;abilityMask=0;abilityDirection={};keeperRootsCasting=false;keeperRootsTarget={};}
 bool plantedAttack()const{
  return windup>0||strike>0||boulderWindup>0||boulderRecovery>0||eruptionWindup>0||
         sandCastPulse>0||abilityBusy()||boarWindup>0||boarRecovery>0;
 }
 float abilityAction()const{
  if(!abilityBusy())return -1;const auto& spec=abilityProfile();
  if(abilityAge<spec.windup)return .45f*abilityAge/spec.windup;
  if(abilityAge<spec.windup+spec.active)return .65f;
  return .65f+.35f*std::clamp((abilityAge-spec.windup-spec.active)/spec.recovery,0.f,1.f);
 }
 float boulderProgress()const{
  if(type!=3)return -1;
  if(boulderWindup>0)return (BoulderWindup-boulderWindup)/(BoulderWindup+BoulderRecovery);
  if(boulderRecovery>0)return (BoulderWindup+BoulderRecovery-boulderRecovery)/(BoulderWindup+BoulderRecovery);
  return -1;
 }
 float attackPose()const{
  if(abilityBusy())return abilityAge<abilityProfile().windup?-.85f*abilityAge/abilityProfile().windup:.8f;
  // Reuse the existing boar attack pose and distance-driven locomotion.
  if(type==BoarType){
   if(boarWindup>0)return .7f*(1-boarWindup/BoarChargeWindup);
   if(boarRush>0)return .9f;
   if(boarRecovery>0)return .9f*boarRecovery/BoarChargeRecovery;
  }
  float regular=windup>0?-std::clamp(1-windup/.42f,0.f,1.f):strike>0?std::sin((1-strike/.22f)*3.14159265f):0;
  return sandCastPulse>0?std::sin((1-sandCastPulse/SandCastDuration)*3.14159265f):regular;
 }
 float boarVisualPhase()const{
  using forest_boar_motion::Action;
  using forest_boar_motion::encoded;
  if(boarWindup>0)return encoded(Action::Windup,1-boarWindup/BoarChargeWindup);
  if(boarRush>0)return encoded(Action::Rush,1-boarRush/BoarChargeDuration);
  if(boarRecovery>0)return encoded(Action::Recovery,1-boarRecovery/BoarChargeRecovery);
  const float preparation=meleeWindup(BoarType),recovery=meleeRecovery(BoarType);
  if(windup>0)return encoded(Action::Melee,(preparation-windup)/(preparation+recovery));
  if(strike>0)return encoded(Action::Melee,1-strike/(preparation+recovery));
  return 0;
 }
 float heavyMeleePhase()const{
  if(type!=1&&type!=3&&type!=7)return -1;
  const float preparation=meleeWindup(type),recovery=meleeRecovery(type);
  if(windup>0)return (preparation-windup)/(preparation+recovery);
  if(strike>0)return (preparation+recovery-strike)/(preparation+recovery);
  return -1;
 }
 // Map units sized to the complete body footprint (including a wolf's muzzle
 // and tail), so separated centers also keep the rendered bodies apart.
 float radius()const{return enemyInfo(type).radius;}
 // Use the stored position so an older save part-way through a linear
 // dive resumes without a jump. Projectiles and flight follow the same arc.
 V diveAt(float ahead)const{
  if(ahead<=0)return pos;
  const float prior=ridge::diveRemaining(owlClock/ridge::Dive);
  const float next=ridge::diveRemaining((owlClock+ahead)/ridge::Dive);
  return owlTarget+(pos-owlTarget)*(prior>0?next/prior:0);
 }
 // Vertical lift in sprite pixels, read from the same flight clips as the renderer.
 float owlFlightHeight(float ahead=0)const{
  using namespace copper_owl_motion;
  const auto height=[](const Clip& clip,float t){
   const float f=std::clamp(t,0.f,1.f)*60;const int i=int(f);
   return clip[i].height+(clip[std::min(i+1,60)].height-clip[i].height)*(f-i);
  };
  const float clock=owlClock+ahead;
  const float t=clock/ridge::duration(owlFlight);
  switch(owlFlight){
  case ridge::Flight::StormRise:
  case ridge::Flight::Rise:return height(Rise,t);
  case ridge::Flight::Storm:return height(Storm,std::fmod(clock,StormSeconds)/StormSeconds);
  case ridge::Flight::Settle:return height(Settle,t);
  case ridge::Flight::Gust:return Beat.front().height*(1-sun_wind::at(sun_wind::sit,t));
  case ridge::Flight::Above:return height(High,t);
  case ridge::Flight::Dive:return height(Dive,ridge::divePose(t))*(1-ridge::plungeWeight(t));
  case ridge::Flight::Exposed:
   if(clock<ridge::StaggerLanding){
    const float d=ridge::diveFraction(pos,owlFrom,owlTarget);
    return height(Dive,ridge::divePose(d))*(1-ridge::plungeWeight(d))*(1-enemy_death::window(clock,0,ridge::StaggerLanding));
   }
   return Beat.front().height*enemy_death::window(t,ridge::StaggerTakeoff,1.f);
  case ridge::Flight::Watch:
   if(owlWhistled&&owlCooldown>ridge::OwlCooldown-ridge::OwlRecovery)
    {
    const float k=(ridge::OwlCooldown-owlCooldown)/ridge::OwlRecovery;
    return height(Recover,k)*(1-ridge::reboundWeight(k));
   }
   return Beat.front().height;
  }
  return 0;
 }
 bool highOwl(float ahead=0)const{return type==CopperOwl&&owlFlightHeight(ahead)>103.f;}
 bool owlReturning()const{return type==CopperOwl&&owlFlight==ridge::Flight::Watch&&behavior==EnemyBehavior::Return&&!patrolGoalActive;}
 bool owlOverhead()const{return type==CopperOwl&&(ridge::stormPhase(owlFlight)||owlFlight==ridge::Flight::Rise||owlFlight==ridge::Flight::Above||owlFlight==ridge::Flight::Dive||
        (owlFlight==ridge::Flight::Watch&&(behavior==EnemyBehavior::Chase||owlReturning()||(owlWhistled&&owlCooldown>ridge::OwlCooldown-ridge::OwlRecovery))));}
 int damage()const{return enemyInfo(type).attack;}
 int defense()const{return type==CopperOwl&&owlFlight==ridge::Flight::Exposed?5:enemyInfo(type).defense;}
 int magicDefense()const{return type==CopperOwl&&owlFlight==ridge::Flight::Exposed?4:enemyInfo(type).magicDefense;}
 DamageType attackType()const{return enemyInfo(type).attackType;}
};
struct FieldState {std::vector<Enemy> enemies;std::vector<Prop> props;std::vector<Ground> forage;};
struct Effect { V pos; std::string text; float life; int color; bool damageNumber=false,critical=false;float height=75; };
enum class ImpactMaterial {Spark,Stone,Bark,Slime,Bone,Sand,Shell,Ember,Fur,Armor};
inline constexpr ImpactMaterial impactMaterial(int type){
 switch(type){
 case MarshLeech:case PeatToad:case 0:return ImpactMaterial::Slime;
 case ShardHedgehog:return ImpactMaterial::Stone;
 case EclipseMoth:return ImpactMaterial::Shell;
 case 2:return ImpactMaterial::Bone;
 case 3:case 12:case 16:return ImpactMaterial::Stone;
 case BellKeeper:case 7:case SporekinType:return ImpactMaterial::Bark;
 case DesertBossType:case DuneEyeType:return ImpactMaterial::Sand;
 case 5:case 8:case 9:case 10:case 13:return ImpactMaterial::Shell;
 case 14:case 15:case 17:case 18:case CinderhornType:return ImpactMaterial::Ember;
 case FrostLynx:case SlateIbex:case 1:case 4:case DuneJackalType:return ImpactMaterial::Fur;
 case CopperOwl:case GlassReaperType:return ImpactMaterial::Armor;
 default:return ImpactMaterial::Spark;
 }
}
struct CombatImpact {
 V pos,direction;float height,life;DamageType type;bool critical;ImpactMaterial material;
 int owlId=-1; // Follow the moving breast through recoil and the start of a fall.
 Kind ammunition=Kind::None; // Captured at launch, independent of the current quiver.
 bool fury=false; // Snapshot the damage bonus at impact, even on the last tick.
};
struct DuneDust {
 V pos,drift;float life;unsigned seed,grains;
 float age()const{return std::clamp(1-life/desert_motion::DuneDustDuration,0.f,1.f);}
 V center()const{const float remaining=1-age();return pos+drift*(1-remaining*remaining);}
};
// A tile coordinate near the far corner has much coarser spacing than
// the distance flown in one update. Carry the rounding loss into the
// next step so repeated short steps still follow the same ray.
struct FlightRemainder {
 V offset{};
 float range=0;
 // A velocity multiplied by many small frame times should still describe
 // a straight ray. Round only the world position, not every displacement.
 void translate(V& pos,V velocity,double seconds){
  auto axis=[seconds](float& x,float& carry,float v){
   const double next=double(x)+carry+double(v)*seconds;
   x=float(next);carry=float(next-x);
  };
  axis(pos.x,offset.x,velocity.x);axis(pos.y,offset.y,velocity.y);
 }
 void advanceTime(V& pos,float& remaining,V velocity,float speed,double seconds){
  translate(pos,velocity,seconds);
  consume(remaining,double(speed)*seconds);
 }
 void consume(float& remaining,double spent){
  const double left=double(remaining)+range-spent;
  remaining=float(left);
  range=float(left-remaining);
 }
};
struct Fireball { V pos,velocity;float remaining=FireballRange,damage=0;bool critical=false;Spell spell=Spell::Fireball;float age=0;FlightRemainder flight{};std::vector<int> clearing{}; };
struct WeaponBinding { Kind kind=Kind::None;int tier=0; };
struct Arrow {
 V pos,velocity;float remaining,damage;bool piercing=false;int maxTargets=1;std::vector<int> hitIds{};bool critical=false,power=false;
 struct Launch {float charge=-1,phase=0,moving=0,idleTime=0,facing=0;Kind bow=Kind::Bow;} launch{};
 float risePerTile=0,travelled=0;
 Kind ammunition=Kind::Arrow;
 FlightRemainder flight{};
 std::vector<int> clearing{};
 static float flightHeight(float distance,float rise){return 35.f+distance*rise;}
 float heightAt(float ahead=0)const{return flightHeight(travelled+ahead,risePerTile);}
};
struct PierceFlash {V pos;float life=.26f;};
struct Explosion {
 V pos;float life=.35f;Spell spell=Spell::Fireball;
 float cinderHandWeight=-1,cinderFacing=0;
 bool wraith=false;
 int fanBurst=0; // 1 venom, 2 ice
};
struct CinderBolt {
 V pos,velocity;float remaining=HostileFlight,damage=0;int owner=0;
 float aimRange=0,castFacing=0;
 FlightRemainder flight{};
 float flown()const{return std::max(0.f,HostileFlight-remaining);}
 float handWeight()const{
  // Reserve enough flight for the hands to recede, even at point blank.
  return std::clamp(1-flown()/std::max(2.05f,aimRange-.42f),0.f,1.f);
 }
};
struct FanBolt {
 V pos,velocity;float remaining=HostileFlight,damage=0;int owner=0;FlightRemainder flight{};
 int volley=0;bool spent=false;
};
struct LavaFissure {V pos;float age=0,delay=.95f,damage=48;int owner=VolcanoBossId;bool struck=false;};
struct Boulder {V origin,target,pos;float age=0,duration=1,height=0,startHeight=0,damage=BoulderDamage;int owner=-1;};
struct TalonImpact {
 V pos,direction;
 static constexpr float Duration=1.16f;
 float life=Duration;
 bool stagger=false;
};
struct BoulderImpact {V pos;float life=BoulderImpactClock;float progress()const{return std::clamp(1-life/BoulderImpactClock,0.f,1.f);}};
struct BoulderSocket {V ground;float height;};
inline float segmentCircle(V start,V delta,V center,float radius){
 V offset=start-center;float c=offset.x*offset.x+offset.y*offset.y-radius*radius;
 if(c<=0)return 0;
 float a=delta.x*delta.x+delta.y*delta.y;if(a<.0000001f)return 2;
 float b=offset.x*delta.x+offset.y*delta.y,discriminant=b*b-a*c;
 if(discriminant<0)return 2;
 float t=(-b-std::sqrt(discriminant))/a;return t>=0&&t<=1?t:2;
}
// Closing a float range counter at 20–360 Hz can leave 0.000035 tiles.
// Sweep the last fraction now, without ever testing past the endpoint.
inline float projectileTravel(float remaining,V velocity,float dt){
 const float step=length(velocity)*std::max(0.f,dt);
 return step>0&&remaining-step<=.00005f?remaining:step;
}
// Conservative broad phase: keep the original exact circle test near edges.
inline bool outsideCircleBounds(V delta,float radius){return std::abs(delta.x)>radius+.0001f||std::abs(delta.y)>radius+.0001f;}
#include "scenery_collision.hpp"
enum class Place { None,Bag,Equip,Ground,Corpse,Forage,Chest };
struct Slot { Place place=Place::None; int index=-1; int owner=-1; };
enum class DamageSource { Monster, Boss };
inline DamageSource enemyAttackSource(int type){return enemyBoss(type)?DamageSource::Boss:DamageSource::Monster;}

struct Game {
 std::string heroName=DefaultHeroName;
 Difficulty difficulty=Difficulty::Normal;
 Enemy makeEnemy(int id,int type,V pos)const{
  const float health=difficultyRules(difficulty).health(enemyInfo(type).health);
  Enemy e{id,type,pos,pos,health,health};
  // Only the opening delay changes. Later volleys use the full cooldown.
  if(type==EclipseMoth||type==ShardHedgehog)e.abilityCd=0.75f;
  else if(type==SandCobraType)e.abilityCd=0.85f;
  else if(type==EmberDrakeType)e.abilityCd=1.05f;
  return e;
 }
 int enemyDefense(const Enemy& enemy,DamageType type)const{
  return difficultyRules(difficulty).defense(type==DamageType::Magic?enemy.magicDefense():enemy.defense());
 }
 int worldExpansionVersion=WorldExpansionRevision;
 std::array<TreasureChest,TreasureCount> chests{};int openedChest=-1;
 template<std::size_t N>static int lootCount(const std::array<Item,N>& loot){
  return int(std::count_if(loot.begin(),loot.end(),[](const Item& i){return !i.empty();}));
 }
 TreasureChest* findChest(int id){for(auto& c:chests)if(c.id==id&&c.location==location)return &c;return nullptr;}
 const TreasureChest* findChest(int id)const{for(const auto& c:chests)if(c.id==id&&c.location==location)return &c;return nullptr;}
 bool chestReachable(int id)const{auto* c=findChest(id);return c&&distance(player,c->pos)<=ChestUseRange;}
 // A loot panel can stay open while a hit takes control away. Check again
 // when moving its contents, especially a shard that starts a tower return.
 bool canUseFieldObject()const{
  return !inTower()&&!dead()&&!allocationRequired&&!storyBlocked()&&!rolling()&&!heroImmobilized()&&!knockedBack();
 }
 bool portalReachable(V at)const{return canUseFieldObject()&&distance(player,at)<=2.8f;}
 bool openChest(int id){
  auto* chest=findChest(id);
  if(!chest||!canUseFieldObject())return false;
  if(!chestReachable(id)){say("Podejdź do skrzyni (maks. 2,5 pola).");return false;}
  if(!chest->opened){
   chest->lidTimeLeft=ChestOpenTime;
   sound(Cue::ChestOpen,chest->pos);
  }
  cancelBow();openedCorpse=-1;openedChest=id;chest->opened=true;
  say(lootCount(chest->loot)?"Skrzynia otwarta.":"Skrzynia jest pusta.");return true;
 }
 bool openNearestChest(){
  int id=-1;float nearest=ChestUseRange;
  for(const auto& c:chests)if(c.location==location){float d=distance(player,c.pos);if(d<=nearest){nearest=d;id=c.id;}}
  return id>=0&&openChest(id);
 }
 std::array<bool,FountainCount> fountainUsed{};
 std::array<float,FountainCount> fountainDrain{};
 std::array<bool,FountainCount> volcanoFountainUsed{};
 std::array<float,FountainCount> volcanoFountainDrain{};
 std::array<bool,FountainCount> marshFountainUsed{};
 std::array<float,FountainCount> marshFountainDrain{};
 bool hasFountains()const{return inDesert()||inVolcano()||inMarsh();}
 const auto& fountains()const{if(inMarsh())return marsh::Fountains;return inVolcano()?VolcanoFountains:DesertFountains;}
 bool fountainSpent(int id)const{if(inMarsh())return marshFountainUsed[id];return (inVolcano()?volcanoFountainUsed:fountainUsed)[id];}
 float fountainDraining(int id)const{if(inMarsh())return marshFountainDrain[id];return (inVolcano()?volcanoFountainDrain:fountainDrain)[id];}
 const char* fountainLabel(int id)const{return inMarsh()?(id==0?"Fontanna many":"Fontanna zdrowia"):fountainName(id);}
 bool fountainResourceFull(int id)const{return id==0?mana>=maxMana():hp>=maxHp();}
 bool useFountain(int id){
  if(!hasFountains()||id<0||id>=FountainCount||!canUseFieldObject())return false;
  if(distance(player,fountains()[id])>FountainUseRange){say("Podejdź do fontanny (maks. 2,5 pola).");return false;}
  if(fountainSpent(id)){say("Źródło zostało wyczerpane. Pozostała sucha misa.");return false;}
  if(fountainResourceFull(id)){say(id==0?"Mana jest już pełna. Źródło zachowuje moc.":"Zdrowie jest już pełne. Źródło zachowuje moc.");return false;}
  auto& used=inMarsh()?marshFountainUsed:(inVolcano()?volcanoFountainUsed:fountainUsed);
  auto& drain=inMarsh()?marshFountainDrain:(inVolcano()?volcanoFountainDrain:fountainDrain);
  cancelBow();used[id]=true;drain[id]=FountainDrainDuration;
  if(id==0){mana=float(maxMana());manaRegenTime=0;}else{hp=float(maxHp());healingPulse=HealingDuration;}
  sound(id==0?Cue::FountainMana:Cue::FountainHealth,fountains()[id]);
  if(inMarsh())say(id==0?"Fontanna many odnowiła całą manę. Źródło wyschło.":"Fontanna zdrowia odnowiła całe zdrowie. Źródło wyschło.");
  else say(id==0?"Błękitna Pieczęć odnowiła całą manę. Źródło wyschło.":"Szkarłatny Świt odnowił całe zdrowie. Źródło wyschło.");
  return true;
 }
 bool useNearestFountain(){
  if(!hasFountains())return false;int id=-1;float nearest=FountainUseRange;
  for(int i=0;i<FountainCount;i++){float d=distance(player,fountains()[i]);if(d<=nearest){id=i;nearest=d;}}
  if(id<0)return false;useFountain(id);return true; // Consume E even on a dry/full source.
 }
 void clearFountainSites(){
  auto clear=[](std::vector<Prop>& list){list.erase(std::remove_if(list.begin(),list.end(),[](const Prop& p){return nearDesertFountain(p.pos,propRadius(p.type)+1.f);}),list.end());};
  if(fieldLocation==WorldLocation::Desert)clear(props);else clear(desertState.props);
 }
 std::mt19937 rng{12593},combatRng{12593};
 // Separate attack rolls from loot: one independent 5% roll per successful attack.
 bool rollCritical(){return std::uniform_int_distribution<int>(1,100)(combatRng)<=CriticalChancePercent;}
 V player=ForestArrival,facing{0,-1};
 AnimationState animation{};
 std::vector<Item> bag=std::vector<Item>(InitialBagSlots);std::array<Item,EquipSize> equipment{};
 std::vector<Ground> ground,forage;std::vector<Enemy> enemies;std::vector<Prop> props;std::vector<Effect> effects;
 std::vector<CombatImpact> combatImpacts;
 std::vector<DuneDust> duneDust;
 std::array<WeaponBinding,WeaponWheelSize> weaponWheel{};
 Kind selectedAmmo=Kind::Arrow;
 std::vector<Arrow> arrows;bool bowDrawing=false,bowReleaseQueued=false;
 // Negative time covers reaching for and nocking the arrow. Tension starts at zero.
 float bowDrawTime=0,bowReleaseTime=0,lastBowCharge=0,bowRisePerTile=0;V bowAim{0,-1};
 Item heldAttackWeapon{};float heldAttackTime=0;
 bool lastBowPower=false;
 std::vector<Fireball> fireballs;std::vector<Explosion> explosions;
 std::vector<TalonImpact> talonImpacts;
 std::vector<Boulder> boulders;std::vector<BoulderImpact> boulderImpacts;
 Attributes attributes{};int attributePoints=0;bool allocationRequired=false;
 SkillRanks skillRanks{};int skillPoints=0;
 std::array<bool,SkillSlotCount> skillAssigned{{true,true,true}};
 std::array<float,SkillCount-SkillSlotCount> weaponSkillCds{};
 std::array<Kind,DefaultPotions.size()> potionAssigned=DefaultPotions;
 float healingCd=0,healingPulse=0;
 float strongCutCd=0,piercingArrowCd=0,meleeDuration=SwingDuration;bool swingStrong=false,piercingArrowArmed=false,lastBowPiercing=false;
 std::vector<PierceFlash> pierceFlashes;
 Spell selectedSpell=Spell::None;double manaRegenTime=0;unsigned learnedSpells=0;float spellCooldownTotal=FireballCooldown;
 std::vector<SoundEvent> sounds;float stepDistance=0;
 void sound(Cue cue,V position){if(sounds.size()<64)sounds.push_back({cue,position.x,position.y});}
 float attackCooldownTotal=SwingCooldown;
 static constexpr float SpellGestureDuration=.60f;
 float spellGesture=0; // Visual flourish only. Actual spells have their own clocks.
 float spellGestureProgress()const{
  return spellGesture>0&&!dead()&&!inTower()&&!rolling()&&!heroImmobilized()&&!knockedBack()
      &&!guarding()&&!bowDrawing&&!holdingMelee()&&swing<=0?1-spellGesture/SpellGestureDuration:-1.f;
 }
 float hp=100,mana=100,attackCd=0,spellCd=0,potionCd=0,swing=0,hurt=0,time=0;
 float rollRemaining=0,rollCd=0;V rollDirection{};
 // Only roundoff from an unobstructed stride. Never carry a distance
 // denied by a wall through to the next walk, sprint or roll.
 V travelRemainder{};
 V heroHitDirection{};float heroHitReactionRemaining=0;
 float hitReactionProgress()const{
  return heroHitReactionRemaining>0?1-heroHitReactionRemaining/HeroHitReactionDuration:-1;
 }
 void clearHeroHitReaction(){heroHitDirection={};heroHitReactionRemaining=0;}
 V heroKnockback{};float heroKnockbackRemaining=0;
 float heroKnockdownRemaining=0,heroKnockdownFacing=0;
 void clearHeroKnockback(){heroKnockback={};heroKnockbackRemaining=heroKnockdownRemaining=heroKnockdownFacing=0;}
 bool knockedBack()const{return heroKnockbackRemaining>0||heroKnockdownRemaining>0;}
 float knockdownProgress()const{return heroKnockdownRemaining>0?std::clamp(1-heroKnockdownRemaining/HeroKnockdownDuration,0.f,1.f):-1;}
 float knockdownFacingAngle()const{
  V away=normalized(heroKnockback);if(length(away)<.001f)return heroKnockdownFacing;
  float target=std::atan2(-(away.x+away.y)*.5f,-(away.x-away.y));
  float t=std::clamp((HeroKnockdownDuration-heroKnockdownRemaining)/.12f,0.f,1.f);t=t*t*(3-2*t);
  return heroKnockdownFacing+std::remainder(target-heroKnockdownFacing,6.28318530718f)*t;
 }
 float sandPrisonRemaining=0;
 bool sandTrapped()const{return sandPrisonRemaining>0;}
 void clearSandPrison(){sandPrisonRemaining=0;}
 float marshRootsRemaining=0; // Includes the short retreat after movement is restored.
 V marshRootsAnchor{};
 bool rootBound()const{return marshRootsRemaining>MarshRootsFade;}
 bool heroImmobilized()const{return sandTrapped()||rootBound();}
 float immobilizedTime()const{return std::max(sandPrisonRemaining,marshRootsRemaining-MarshRootsFade);}
 void clearMarshRoots(){marshRootsRemaining=0;marshRootsAnchor={};}
 void bindMarshRoots(){
  marshRootsRemaining=MarshRootsHold+MarshRootsFade;
  marshRootsAnchor=player;
  cancelBow();rollRemaining=0;swing=0;swingStrong=false;
  clearHeroKnockback();
  animation.moving=false;animation.moveBlend=0;animation.stopSprint();stepDistance=0;
  say("Więzy topieli! Korzenie blokują ruch i ataki.");
 }
 void imprisonInSand(Enemy& caster){
  if(dead()||(!inDesert()&&!testSummon(caster.id))||!caster.alive||caster.type!=DesertBossType)return;
  sandPrisonRemaining=SandPrisonDuration;cancelBow();rollRemaining=0;swing=0;swingStrong=false;
  animation.moving=false;animation.stopSprint();stepDistance=0;
  caster.sandCastPulse=SandCastDuration;caster.animation.face(player.x-caster.pos.x,player.y-caster.pos.y);
  caster.sandPrisonCasts++;sound(Cue::DunePrison,player);
  say("Piaskowe więzienie! Ruch i ataki zablokowane na 3 sekundy.");
 }
 int level=1;std::int64_t xp=0;int kills=0,nextGround=1;bool bossDead=false;
 bool developerSession=false; // Test sessions use separate save slots.
 int merchantArrows=MerchantArrowCapacity;
 WorldLocation location=WorldLocation::Forest;DawnQuest dawnQuest=DawnQuest::Seeking;
 CobraQuest cobraQuest=CobraQuest::Available;
 int towerFloor=0,towerRuneMask=0;std::int64_t gold=0;
 bool towerReturnPending=false,desertBossDead=false,desertCreated=false;int collectedFragments=0;
 WorldLocation fieldLocation=WorldLocation::Forest;FieldState forestState,desertState,volcanoState,marshState,ridgeState;
 ridge::Light ridgeLight{};
 std::array<float,3> ridgeMelt{};
 std::array<float,3> ridgeMirrorTurnAt{{-1000,-1000,-1000}},ridgeMirrorFrom{};
 bool ridgeCreated=false,owlFreed=false;
 bool marshCreated=false,marshBossDead=false;
 bool volcanoCreated=false,volcanoBossDead=false;
 int volcanoSceneryVersion=0;
 std::vector<CinderBolt> cinders;std::vector<LavaFissure> fissures;
 std::vector<FanBolt> venomGlobs,shardBolts;
 bool inTower()const{return location==WorldLocation::MageTower;}
 bool testSummon(int id)const{return developerSession&&!inTower()&&summonedEnemyId(id);}
 bool storyBlocked()const{return dawnQuest==DawnQuest::Returning;}
 int dawnFragments()const{return std::max(collectedFragments,dawnQuest==DawnQuest::Seeking?0:1);}
 // Read-only narrative facts: defeating a guardian and taking its shard are
 // separate events. Inspect both the active field and saved off-screen corpses.
 bool dawnShardUnclaimed(WorldLocation realm)const{
  const auto& bodies=realm==fieldLocation?enemies:realm==WorldLocation::Forest?forestState.enemies:realm==WorldLocation::Desert?desertState.enemies:realm==WorldLocation::Swamp?marshState.enemies:realm==WorldLocation::Ridge?ridgeState.enemies:volcanoState.enemies;
  int guardian=realm==WorldLocation::Forest?3:realm==WorldLocation::Desert?DesertBossType:realm==WorldLocation::Swamp?BellKeeper:realm==WorldLocation::Ridge?CopperOwl:VolcanoBossType;
  for(const auto& body:bodies)if(body.type==guardian&&!body.alive)for(const auto& value:body.loot)if(value.kind==Kind::DawnShard&&!value.empty())return true;
  return false;
 }
 bool recoveredDawnPart(int index)const{return index>=0&&index<dawnFragments()&&!dawnShardUnclaimed(index==0?WorldLocation::Forest:index==1?WorldLocation::Desert:index==2?WorldLocation::Volcano:index==3?WorldLocation::Swamp:WorldLocation::Ridge);}
 int recoveredDawnFragments()const{int count=0;for(int i=0;i<dawnFragments();i++)count+=recoveredDawnPart(i);return count;}
 bool inDesert()const{return location==WorldLocation::Desert;}
 bool inRidge()const{return location==WorldLocation::Ridge;}
 bool inMarsh()const{return location==WorldLocation::Swamp;}
 bool inVolcano()const{return location==WorldLocation::Volcano;}
 const char* currentRegion()const{return fieldRegion(location,player).name;}
 using LocalGrid=CollisionGrid<MapSize>;
 SceneryIndex sceneryIndex;
 #include "combat_timing.hpp"
 #include "advanced_magic.hpp"
 #include "speed_shrine.hpp"
 #include "realm_decorations.hpp"
 #include "volcano_system.hpp"
 #include "desert_system.hpp"
 #include "marsh_system.hpp"
 #include "ridge_system.hpp"
 #include "regional_enemy_spawns.hpp"
 // Samir leaves with the caravan when the second shard is collected.
 // The guardian may be defeated while the shard is still on the ground.
 bool charmerVisiting()const{return dawnFragments()==1;}
 const auto& furnishings()const{return towerFurnishings(towerFloor,charmerVisiting());}
 bool mageReachable()const{return towerUseAllowed()&&towerFloor==0&&distance(player,MagePosition)<=MageTalkRange;}
 bool takeTowerReturn(){bool pending=towerReturnPending;towerReturnPending=false;return pending;}
 // A trip ends the encounter. Keep health, loot and cooldowns, but never let
 // a suspended field land a previously telegraphed attack on arrival.
 void cancelEnemyAttacks(){
  cancelEnemyAbilities();
  cancelVolcanoAttacks();
  cancelCharges();
  boulders.clear();boulderImpacts.clear();talonImpacts.clear();
  clearHeroHitReaction();
  clearHeroKnockback();
  for(auto& e:enemies){
   if(e.boulderWindup>0||e.boulderRecovery>0)e.boulderCd=std::max(e.boulderCd,double(BoulderFirstDelay));
   e.boulderWindup=e.boulderRecovery=0;
   if(!e.alive)continue;
   e.windup=e.strike=e.sandCastPulse=0;
   e.varkhorPunch={};e.keeperPunchAim={};
   if(e.type==CopperOwl&&e.owlFlight!=ridge::Flight::Watch&&e.owlFlight!=ridge::Flight::Exposed){
    e.owlFlight=ridge::Flight::Watch;e.owlClock=e.owlClockCarry=0;e.owlWhistled=false;
    e.owlFrom=e.owlTarget=e.pos;e.owlStormVelocity={};e.owlStormHit=0;
    e.owlCooldown=std::max(e.owlCooldown,double(ridge::OwlCooldown));
    e.owlStormCd=std::max(e.owlStormCd,double(ridge::StormDelay));
    e.owlGustCd=std::max(e.owlGustCd,double(ridge::GustDelay));
   }
  }
 }
 void finishFieldInteractions(){
  for(auto& chest:chests)chest.lidTimeLeft=0;
  for(auto& kind:shrines)for(auto& shrine:kind)shrine.pulseLeft=0;
 }
 void enterMageTower(){
  finishFieldInteractions();
  settleEnemyDeaths();
  cancelEnemyAttacks();
  travelRemainder={};
  resetShieldGuard();clearSandPrison();duneDust.clear();location=WorldLocation::MageTower;towerFloor=0;player=TowerArrival;facing=normalized(MagePosition-player);animation={};animation.face(facing.x,facing.y);
  cancelBow();closeCorpse();rollRemaining=rollCd=swing=attackCd=spellCd=hurt=stepDistance=0;
  rain={};arrows.clear();fireballs.clear();explosions.clear();effects.clear();combatImpacts.clear();pierceFlashes.clear();sounds.clear();healingPulse=0;
 }
 void finishTowerReturn(){if(inTower()&&dawnQuest==DawnQuest::Returning){dawnQuest=DawnQuest::AtTower;say("Wieża Eldrina. Podejdź do maga i naciśnij E lub PPM, aby porozmawiać.");}}
 int openedCorpse=-1;
 std::string message="Ruiny czekają. PPM na ciele potwora otwiera jego łup.";float messageTime=8;
 // A complete save supplies its own occupants, loot, equipment and scenery.
 // Keep the normal member defaults for fields absent from older archives.
 struct RestoreFromSave {};
 explicit Game(RestoreFromSave){}
 explicit Game(unsigned seed=12593,Difficulty choice=Difficulty::Normal):difficulty(choice),rng(seed),combatRng(seed){
  shrineSeed=seed;
  chests=makeTreasure(seed,difficulty);
  equipment[0]=item(Kind::Sword);equipment[3]=item(Kind::Armor);
  bag[0]=item(Kind::Health,0,5);bag[1]=item(Kind::Mana,0,3);bag[2]=item(Kind::Shield);bag[3]=item(Kind::Boots);bag[4]=item(Kind::Bow);bag[5]=item(Kind::Arrow,0,20);
  weaponWheel[0]={Kind::Sword,0};weaponWheel[1]={Kind::Bow,0};
  auto spawn=[&](int id,int type,V pos){enemies.push_back(makeEnemy(id,type,pos));enemies.back().patrolWait=.3f+(hash(id,17)%1000)*.0015f;};
  for(size_t i=0;i<ForestSpawns.size();i++)spawn(i<13?int(i):int(i)+1,ForestSpawns[i].type,ForestSpawns[i].pos);
  spawn(13,3,ForestGuardian);
  for(int x=2;x<MapSize-2;x++)for(int y=2;y<MapSize-2;y++){
   unsigned h=hash(x,y);V p{float(x),float(y)};ForestZone zone=forestZone(p);
   int density=zone==ForestZone::Ruins?17:zone==ForestZone::Wolves?14:zone==ForestZone::Heart?10:zone==ForestZone::Trail?16:12;
   if(h%density!=0||onPath(x,y)||forestClearing(p)||nearTreasure(p,WorldLocation::Forest)||nearFieldSite(WorldLocation::Forest,p,2.4f))continue;
   bool near=false;for(auto&e:enemies)if(distance(p,e.home)<2.2f)near=true;
   const int mixed[]={0,4,5,0,4,5,1,2},birches[]={4,4,4,5,4,0,1,2},pines[]={0,0,0,0,5,0,1,2},oaks[]={5,5,0,5,5,4,1,2};
   const int* varieties=zone==ForestZone::Birches||zone==ForestZone::Grove?birches:zone==ForestZone::Wolves?pines:zone==ForestZone::Heart?oaks:mixed;
   if(!near)props.push_back({p,varieties[(h>>8)%8],.8f+(h%6)*.09f});
  }
  props.push_back({{19,4},3,1});props.push_back({{23,4},3,1});props.push_back({{19,7},3,1});props.push_back({{23,7},3,1});
  for(int i=0;i<8;i++){float angle=(i+.5f)*2*3.14159265f/8;props.push_back({ForestRitualCircle+V{std::cos(angle),std::sin(angle)}*4.1f,3,.85f+i%3*.08f});}
  for(V p:{V{42,6},V{46,6},V{37,60},V{41,60}})props.push_back({p,3,.8f});
  props.push_back({ForestThreshold,13,.83f});
  plantMushrooms(seed);
  const size_t guardianIndex=enemies.size()-1;
  addRegionalEnemies(WorldLocation::Forest,enemies,props,forage);
  std::rotate(enemies.begin()+guardianIndex,enemies.begin()+guardianIndex+1,enemies.end());
  addRealmDecorations(WorldLocation::Forest);
  refreshForestScenery();
  placeShrines();
 }
 // The campaign equips the travelling pair before the prologue. A loaded
 // character keeps the exact inventory and footwear from the save.
 static Game newAdventure(unsigned seed,Difficulty choice){
  Game hero(seed,choice);
  hero.equipment[4]=hero.bag[3];
  hero.bag[3]=hero.bag[4];hero.bag[4]=hero.bag[5];hero.bag[5]={};
  return hero;
 }
 void plantMushrooms(unsigned seed){
  // A separate generator keeps gathering independent from monster drop rolls.
  std::mt19937 plants(seed^0x6d757368u);std::uniform_real_distribution<float> coordinate(3.f,MapSize-4.f);
  for(int attempt=0;attempt<10000&&int(forage.size())<MushroomCount;attempt++){
   V pos{coordinate(plants),coordinate(plants)};
   if(!walkable(pos)||nearTreasure(pos,WorldLocation::Forest,1.5f)||onPath(int(std::round(pos.x)),int(std::round(pos.y)))||distance(pos,player)<3.5f)continue;
   bool clear=true;for(const auto& p:props)if(distance(pos,p.pos)<std::max(2.2f,propRadius(p.type)+.8f))clear=false;
   for(const auto& e:enemies)if(distance(pos,e.home)<1.4f)clear=false;
   for(const auto& mushroom:forage)if(distance(pos,mushroom.pos)<2.2f)clear=false;
   if(clear)forage.push_back({int(forage.size())+1,item(Kind::Mushroom),pos});
  }
 }
 void limitForestForage(){
  // Keep the same first 48 seeded plants and their collected state. Existing
  // saves lose only surplus wild plants, never items in the player's bag.
  auto trim=[](std::vector<Ground>& plants){plants.erase(std::remove_if(plants.begin(),plants.end(),[](const Ground& g){return g.id>MushroomCount;}),plants.end());};
  if(fieldLocation==WorldLocation::Forest)trim(forage);
  trim(forestState.forage);
 }
 static unsigned hash(int x,int y){unsigned n=unsigned(x)*374761393u+unsigned(y)*668265263u+8713u;n=(n^(n>>13))*1274126177u;return n^(n>>16);}
 #include "forest_scenery.hpp"
 #include "world_expansion.hpp"
 static bool onPath(int x,int y){return forestPath({float(x),float(y)});}
 static const char* region(V pos){return fieldRegion(WorldLocation::Forest,pos).name;}
 int attribute(Attribute a)const{return attributes[int(a)];}
 // DEV uses the resource attributes of an evenly developed character at this level.
 int developerResourceFloor()const{return developerSession?(level-1)*PointsPerLevel/AttributeCount:0;}
 int maxHp(int extra=0)const{return 100+std::max(attribute(Attribute::Vitality)+extra,developerResourceFloor())*10;}
 // Armor can leave fractional HP. Keep combat text and the HUD on the same
 // integer scale, reserving zero for an actual defeat.
 int displayedHp()const{return hp<=0?0:std::max(1,int(hp));}
 int maxMana(int extra=0)const{return 100+(equipment[2].empty()?0:bookMana(equipment[2].kind))+std::max(attribute(Attribute::Mana)+extra,developerResourceFloor())*5;}
 void addCombatImpact(const CombatImpact& impact){
  if(combatImpacts.size()==64)combatImpacts.erase(combatImpacts.begin());
  combatImpacts.push_back(impact);
 }
 bool shieldHeld=false;
 bool guarding()const{
  return shieldHeld&&shieldDurability(equipment[2])>0&&!dead()&&!inTower()&&!storyBlocked()&&!allocationRequired&&
         !rolling()&&!knockedBack()&&!heroImmobilized()&&swing<=0&&!bowDrawing;
 }
 void resetShieldGuard(){
  shieldHeld=false;
  animation.shieldRaise=animation.shieldRecoil=0;
 }
 void offhandChanged(){
  resetShieldGuard();
  if(mana>=maxMana()){mana=float(maxMana());manaRegenTime=0;}
 }
 bool holdShield(V aim){
  if(!shieldDurability(equipment[2])||dead()||inTower()||storyBlocked()||allocationRequired)return false;
  if(!shieldHeld)cancelBow();
  shieldHeld=true;
  if(guarding())aimMelee(aim);
  return true;
 }
 void advanceShieldGuard(float dt){
  if(dead()||inTower()||!shieldDurability(equipment[2])){resetShieldGuard();return;}
  animation.shieldRaise=std::clamp(animation.shieldRaise+(guarding()?dt/.17f:-dt/.14f),0.f,1.f);
  animation.shieldRecoil=std::max(0.f,animation.shieldRecoil-dt/.20f);
  if(swing>0||bowDrawing||rolling()||knockedBack())animation.shieldRaise=animation.shieldRecoil=0;
 }
 void deflectStrike(V at){
  Item& shield=equipment[2];
  const bool broken=++shield.shieldWear>=shieldCapacity(shield.kind);
  animation.shieldRecoil=1;
  addCombatImpact({at+facing*.42f,facing,53.f,hero_impact::data::Duration,DamageType::Physical,false,ImpactMaterial::Armor});
  sound(broken?Cue::StoneHit:Cue::ChitinHit,at);
  // Keep the text above the raised rim and the head, also on rapid multi-hit attacks.
  constexpr int guardColor=5;
  auto previous=std::find_if(effects.begin(),effects.end(),[](const Effect& fx){return fx.color==guardColor;});
  Effect notice{at,broken?"TARCZA PĘKŁA":"BLOK",.95f,guardColor,false,false,114.f};
  if(previous==effects.end())effects.push_back(std::move(notice));
  else *previous=std::move(notice);
  if(broken){
   shield={};resetShieldGuard();
   say("Tarcza pękła po ostatnim bloku.");
  }
 }
 void takeMonsterDamage(float damage,V at,float hurtDuration=0,V away={},DamageType type=DamageType::Physical,DamageSource source=DamageSource::Monster,ImpactTime when={}){
  if(dead()||damage<=0)return;
  if(source==DamageSource::Monster&&guardAt(when)){deflectStrike(at);return;}
  const int before=displayedHp();
  if(!developerSession){
   hp=std::max(0.f,hp-damage);
   if(hurtDuration>0)hurt=hurtDuration;
  }
  const V recoil=normalized(away);
  // Several enemies can finish a committed strike in the step that earned a level.
  // Death must always lead to the defeat screen, even after the level-up heal.
  if(dead()){clearHeroHitReaction();allocationRequired=false;cancelBow();}
  else if(!knockedBack()&&length(recoil)>.5f){
   heroHitDirection=recoil;
   heroHitReactionRemaining=HeroHitReactionDuration;
  }
  V direction=length(recoil)>.5f?recoil:normalized(facing)*-1;
  if(length(direction)<.5f)direction={1,0};
  addCombatImpact({at-direction*.10f,direction,48.f,hero_impact::data::Duration,type,false,ImpactMaterial::Armor});
  sound(dead()?Cue::Death:Cue::Hurt,at);
  const int lost=before-displayedHp();
  effects.push_back({at,lost>0?"-"+std::to_string(lost):"TRAFIENIE",.8f,4});
 }
 int damage(int extraStrength=0)const{
  // Unarmed strikes always start at two, even in the level-up preview.
  return equipment[0].empty()?2:8+(attribute(Attribute::Strength)+extraStrength)*2+power(equipment[0])+power(equipment[5]);
 }
 int magicDamage(int extra=0)const{return 28+(attribute(Attribute::MagicPower)+extra)*3;}
 float defense(int extraPoints=0,ImpactTime when={})const{
  int armor=attribute(Attribute::Defense)+extraPoints;
  for(int i=1;i<5;i++)armor+=power(equipment[i]);
  // Keep fractional armor through mitigation, including changes to worn gear.
  const bool gift=when.step?when.active(when.step->defense):defenseSeconds>0;
  const bool skin=when.step?when.active(when.step->skin):enchantmentTime(Spell::StoneSkin)>0;
  return armor*(1.f+(gift?ShrineBonus:0.f)+(skin?EnchantmentBonus:0.f));
 }
 int magicDefense(int extra=0)const{return attribute(Attribute::MagicDefense)+extra;}
 bool distribute(const Attributes& points){
  if(dead()||!allocationRequired||attributePoints<=0)return false;
  int total=0;for(int point:points){if(point<0||point>attributePoints)return false;total+=point;}
  if(total!=attributePoints)return false;
  int oldHp=maxHp(),oldMana=maxMana();
  for(int i=0;i<AttributeCount;i++)attributes[i]+=points[i];
  hp=std::min(float(maxHp()),hp+maxHp()-oldHp);mana=std::min(float(maxMana()),mana+maxMana()-oldMana);
  attributePoints=0;allocationRequired=skillPoints>0;say(allocationRequired?"Statystyki rozdane. Wybierz umiejętność.":"Punkty rozdane. Wyprawa trwa dalej.");return true;
 }
 bool knowsSpell(Spell spell)const{return validSpell(spell)&&(learnedSpells&spellBit(spell))!=0;}
 bool chooseSpell(Spell choice){if(choice!=Spell::None&&!knowsSpell(choice))return false;selectedSpell=choice;return true;}
 int spellDamage(Spell spell)const{return validSpell(spell)?int(std::lround(magicDamage()*spellDefinition(spell).multiplier)):0;}
 bool spellLessonsUnlocked()const{return bossDead;}
 LearnSpellResult spellLessonStatus(Spell spell)const{
  if(!validSpell(spell))return LearnSpellResult::Invalid;
  if(!spellLessonsUnlocked()||!mageReachable())return LearnSpellResult::Unavailable;
  if(knowsSpell(spell))return LearnSpellResult::AlreadyKnown;
  return goldBalance()<spellDefinition(spell).price?LearnSpellResult::NotEnoughGold:LearnSpellResult::Success;
 }
 LearnSpellResult learnSpell(Spell spell){
  auto status=spellLessonStatus(spell);if(status!=LearnSpellResult::Success){say(learnSpellMessage(status));return status;}
  auto result=bag;std::int64_t cost=spellDefinition(spell).price,fromWallet=std::min(gold,cost),wallet=gold-fromWallet;cost-=fromWallet;
  for(auto& value:result)if(value.kind==Kind::Gold&&!value.empty()&&cost>0){int used=int(std::min(cost,std::int64_t(value.count)));value.count-=used;cost-=used;if(value.empty())value={};}
  if(cost)return LearnSpellResult::NotEnoughGold;
  bag=result;gold=wallet;learnedSpells|=spellBit(spell);selectedSpell=spell;cancelBow();sound(Cue::SpellLearn,player);say(learnSpellMessage(LearnSpellResult::Success));return LearnSpellResult::Success;
 }
 bool dead()const{return hp<=0;}
 bool rolling()const{return rollRemaining>0;}
 bool combatFacingActive()const{return guarding()||holdingMelee()||bowDrawing||bowReleaseTime>0||swing>0;}
 void aimMelee(V aim){
  if(length(aim)<.001f)return;
  facing=normalized(aim);
  animation.face(facing.x,facing.y);
 }
 // The recovery belongs to the attack that started it, even after changing weapons.
 void beginAttackCooldown(float seconds){spellGesture=0;attackCd=attackCooldownTotal=seconds;}
 float attackCooldownFraction()const{return std::clamp(attackCd/attackCooldownTotal,0.f,1.f);}
 float swingProgress()const{return swing>0?std::clamp(1-swing/meleeDuration,0.f,1.f):-1.f;}
 float rollProgress()const{return rolling()?1-rollRemaining/RollDuration:-1.f;}
 bool startRoll(V input){
  if(heroImmobilized()||knockedBack()||dead()||allocationRequired||storyBlocked()||rolling()||rollCd>0)return false;
  const V directions[]={{1,-1},{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1},{0,-1}};
  travelRemainder={};
  rollDirection=normalized(length(input)>.001f?input:directions[int(animation.direction)]);
  facing=rollDirection;animation.face(facing.x,facing.y);animation.moving=false;animation.stopSprint();
  cancelBow();rollRemaining=RollDuration;rollCd=RollCooldown;swing=0;sound(Cue::Roll,player);return true;
 }
 void say(std::string s){message=s;messageTime=4;}
 // Ground slots use stable IDs. Do not retain an empty save entry for every
 // pickup. Forage and containers have their own persistent slot layouts.
 void discardEmptyGround(){
  ground.erase(std::remove_if(ground.begin(),ground.end(),[](const Ground& g){return g.value.empty();}),ground.end());
 }
 void addGround(Item i,V p){ground.push_back({nextGround++,i,p,location,towerFloor});}
 Enemy* findCorpse(int id){if(id<0)return nullptr;for(auto& e:enemies)if(e.id==id&&!e.alive)return &e;return nullptr;}
 const Enemy* findCorpse(int id)const{if(id<0)return nullptr;for(const auto& e:enemies)if(e.id==id&&!e.alive)return &e;return nullptr;}
 bool corpseReachable(const Enemy& body)const{
  return !inTower()&&!body.alive&&!(body.type==CopperOwl&&body.dying())&&distance(player,body.pos)<=2.5f;
 }
 bool corpseReachable(int id)const{const Enemy* body=findCorpse(id);return body&&corpseReachable(*body);}
 bool openCorpse(int id){
  if(!canUseFieldObject())return false;
  const Enemy* body=findCorpse(id);
  if(!body)return false;
  if(!corpseReachable(*body)){
   if(body->type==CopperOwl)say(body->dying()?"Zaczekaj, aż Sowa osiądzie.":"Podejdź do Sowy (maks. 2,5 pola).");
   else say("Podejdź do ciała (maks. 2,5 pola).");
   return false;
  }
  cancelBow();openedChest=-1;openedCorpse=id;sound(Cue::Ui,player);return true;
 }
 void closeCorpse(){openedCorpse=-1;openedChest=-1;}
 Item* get(Slot s){
  if(s.place==Place::Chest){auto* c=findChest(s.owner);return c&&c->opened&&s.index>=0&&s.index<ChestLootSize?&c->loot[s.index]:nullptr;}
  if(s.place==Place::Bag&&s.index>=0&&s.index<int(bag.size()))return &bag[s.index];if(s.place==Place::Equip&&s.index>=0&&s.index<EquipSize)return &equipment[s.index];if(s.place==Place::Forage&&!inTower())for(auto&g:forage)if(g.id==s.index)return &g.value;if(s.place==Place::Ground)for(auto&g:ground)if(g.id==s.index&&groundVisible(g))return &g.value;if(s.place==Place::Corpse&&!inTower()&&s.index>=0&&s.index<CorpseLootSize)if(Enemy* e=findCorpse(s.owner))return &e->loot[s.index];return nullptr;
 }
 bool reachable(Slot s)const{if(s.place==Place::Chest)return openedChest==s.owner&&chestReachable(s.owner);if(s.place==Place::Corpse)return corpseReachable(s.owner);if(s.place==Place::Forage){if(inTower())return false;for(const auto&g:forage)if(g.id==s.index)return distance(player,g.pos)<=2.5f;return false;}if(s.place!=Place::Ground)return true;for(const auto&g:ground)if(g.id==s.index&&groundVisible(g))return distance(player,g.pos)<=2.5f;return false;}
 static bool accepts(Slot s,Item i){
  if(i.empty())return true;
  if(dawnArtifact(i.kind))return s.place==Place::Bag||(i.kind==Kind::DawnShard&&s.place==Place::Corpse);
  return s.place!=Place::Equip||gearSlot(i.kind)==s.index;
 }
 bool newDawnFragment(Slot source,Item value)const{
  const Enemy* body=source.place==Place::Corpse?findCorpse(source.owner):nullptr;
  return value.kind==Kind::DawnShard&&!value.empty()&&body&&
   ((location==WorldLocation::Forest&&body->type==3&&dawnFragments()<1)||(inDesert()&&body->type==DesertBossType&&dawnFragments()<2)||(inVolcano()&&body->type==VolcanoBossType&&dawnFragments()<3)||(inMarsh()&&body->type==BellKeeper&&dawnFragments()<4)||(inRidge()&&body->type==CopperOwl&&dawnFragments()<5));
 }
 void completeDawnFragmentPickup(){
  collectedFragments=inRidge()?5:inMarsh()?4:inVolcano()?3:inDesert()?2:1;dawnQuest=DawnQuest::Returning;towerReturnPending=true;cancelBow();say(inRidge()?"Piąty odłamek odzyskany. W oknie wieży płonie światło Eldrina.":inMarsh()?"Odłamek Dzwonnika odzyskany. Eldrin przywołuje cię do wieży…":inVolcano()?"Odłamek Varkhora odzyskany. Eldrin przywołuje cię do wieży…":inDesert()?"Odłamek Żywej Wydmy odzyskany. Eldrin przywołuje cię do wieży…":"Pierwszy odłamek Serca Świtu odzyskany. Eldrin przywołuje cię do wieży…");
 }
 // Older inventories can have one slot per dragged trophy. Fill the
 // earliest stack of that material, keeping all other positions intact.
 void consolidateMaterials(){
  std::array<Item*,ItemKindCount> tail{};
  for(auto& slot:bag)if(!slot.empty()&&material(slot.kind)&&slot.count<=99){
   Item*& previous=tail[int(slot.kind)];
   if(previous){
    int n=std::min(slot.count,99-previous->count);
    previous->count+=n;slot.count-=n;
    if(!slot.count){slot={};continue;}
   }
   previous=&slot;
  }
 }
 // A boss can leave several backpack stacks in one loot slot. The source is
 // outside the pack. Materials fill existing stacks before the chosen free slot.
 static bool packItems(std::vector<Item>& pack,Item& source,Item* firstEmpty=nullptr){
  if(source.empty())return false;
  const int before=source.count;
  const bool stack=stackable(source.kind);
  auto fill=[&](Item& target){
   if(target.empty()){target=source;target.count=0;}
   const int n=std::min(source.count,(stack?99:1)-target.count);
   target.count+=n;source.count-=n;
  };
  if(firstEmpty&&!material(source.kind))fill(*firstEmpty);
  if(stack&&source.count)for(auto& target:pack){
   if(!target.empty()&&target.kind==source.kind&&(material(source.kind)||target.tier==source.tier)&&target.count<99)fill(target);
   if(!source.count)break;
  }
  if(firstEmpty&&source.count&&firstEmpty->empty())fill(*firstEmpty);
  if(source.count)for(auto& target:pack)if(target.empty()){
   fill(target);if(!source.count)break;
  }
  if(!source.count)source={};
  return source.count!=before;
 }
 struct TransferPlan {
  enum Action {Reject,Merge,Distribute,Swap};
  Action action=Reject;
  bool allowed()const{return action!=Reject;}
  const char* reason=nullptr;
  int spare=-1;
 };
 // The drag preview and the actual drop both check the live contents.
 // In particular a swap has to fit in both directions.
 TransferPlan planTransfer(Slot from,Slot to){
  if(dead()||allocationRequired||storyBlocked()||to.place==Place::Corpse||to.place==Place::Forage||to.place==Place::Chest)return {};
  const Item* a=get(from);const Item* b=get(to);
  if(!a||!b||a==b||a->empty())return {};
  const bool container=from.place==Place::Corpse||from.place==Place::Chest;
  if(container&&!canUseFieldObject())return {};
  const bool equipLoot=container&&to.place==Place::Equip;
  const bool merge=stackable(a->kind)&&a->kind==b->kind&&(material(a->kind)||a->tier==b->tier);
  if(container||from.place==Place::Forage){
   if(from.place==Place::Corpse&&openedCorpse!=from.owner)return {};
   if(!equipLoot&&(to.place!=Place::Bag||(!b->empty()&&!merge)))
    return {TransferPlan::Reject,"Przeciągnij łup do plecaka lub na pasujący slot sprzętu."};
  }
  if(!reachable(from)||!reachable(to))return {TransferPlan::Reject,"Podejdź bliżej przedmiotu (maks. 2,5 pola)."};
  // Any backpack cell is a pickup target. Never return its occupant to the floor.
  if(from.place==Place::Ground&&to.place==Place::Bag){
   if(stowTarget().place==Place::None)return {TransferPlan::Reject,"Brak miejsca w plecaku."};
   return {TransferPlan::Distribute};
  }
  if(!accepts(to,*a)||!accepts(from,*b))return {TransferPlan::Reject,"Ten przedmiot nie pasuje do wybranego miejsca."};
  if(equipLoot&&!b->empty()){
   for(int i=0;i<int(bag.size());i++)if(bag[i].empty())return {TransferPlan::Swap,nullptr,i};
   return {TransferPlan::Reject,"Brak miejsca w plecaku na zdejmowany sprzęt."};
  }
  if(merge){
   if(b->count>=99)return {TransferPlan::Reject,"Ten stos jest już pełny."};
   return {TransferPlan::Merge};
  }
  if(to.place==Place::Bag&&from.place!=Place::Bag&&stackable(a->kind)&&(a->count>99||(material(a->kind)&&b->empty()))){
   if(!b->empty())return {TransferPlan::Reject,"Przeciągnij ten stos na wolne pole w plecaku."};
   return {TransferPlan::Distribute};
  }
  // Old saves can hold oversized stacks. A reverse swap must obey the
  // same bag limit as dragging that ground stack onto an occupied cell.
  if(from.place==Place::Bag&&to.place==Place::Ground&&stackable(b->kind)&&b->count>99)
   return {TransferPlan::Reject,"Przeciągnij ten stos na wolne pole w plecaku."};
  return {TransferPlan::Swap};
 }
 bool transfer(Slot from,Slot to){
  const auto plan=planTransfer(from,to);
  if(!plan.allowed()){if(plan.reason)say(plan.reason);return false;}
  Item* a=get(from);Item* b=get(to);
  const bool collectingShard=to.place==Place::Bag&&newDawnFragment(from,*a);
  if(plan.spare>=0){bag[plan.spare]=*b;*b={};}
  if(plan.action==TransferPlan::Merge){
   const int n=std::min(a->count,99-b->count);
   b->count+=n;a->count-=n;if(a->count==0)*a={};
  }else if(plan.action==TransferPlan::Distribute){
   packItems(bag,*a,from.place==Place::Ground?nullptr:b);
  }else std::swap(*a,*b);
  if(from.place==Place::Ground&&a->empty())discardEmptyGround();
  if((from.place==Place::Equip&&from.index==2)||(to.place==Place::Equip&&to.index==2))offhandChanged();
  const bool weaponChanged=(to.place==Place::Equip&&to.index==0)||(from.place==Place::Equip&&from.index==0);
  if(weaponChanged){cancelBow();swing=0;swingStrong=false;}
  sound(weaponChanged?Cue::WeaponEquip:to.place==Place::Equip||from.place==Place::Equip?Cue::Equip:to.place==Place::Ground?Cue::Drop:Cue::Pickup,player);
  if(collectingShard)completeDawnFragmentPickup();
  else say(to.place==Place::Equip?"Ekwipunek założony. Statystyki zaktualizowane.":"Przedmiot przeniesiony.");return true;
 }
 Slot stowTarget()const{
  for(int i=0;i<int(bag.size());++i)if(bag[i].empty())return {Place::Bag,i};
  return {};
 }
 bool quickTransfer(Slot source){
  if(dead()||allocationRequired||storyBlocked())return false;
  Item* value=get(source);if(!value||value->empty())return false;
  if(source.place==Place::Equip){
   const auto target=stowTarget();
   if(target.place==Place::Bag)return transfer(source,target);
   say("Brak miejsca w plecaku.");return false;
  }
  if(source.place==Place::Bag&&isAmmo(value->kind))return selectAmmo(value->kind);
  if(source.place==Place::Bag){int slot=gearSlot(value->kind);return slot>=0&&transfer(source,{Place::Equip,slot});}
  if(!canUseFieldObject()||(source.place!=Place::Corpse&&source.place!=Place::Chest))return false;
  if(source.place==Place::Corpse&&openedCorpse!=source.owner)return false;
  if(!reachable(source)){say("Podejdź bliżej, aby podnieść przedmiot.");return false;}
  const bool fragment=newDawnFragment(source,*value);
  if(!packItems(bag,*value)){say("Brak miejsca w plecaku.");return false;}
  sound(Cue::Pickup,player);
  if(fragment)completeDawnFragmentPickup();
  else say(value->empty()?"Przedmiot przeniesiony.":"Plecak pełny. Część łupu pozostała do zebrania.");
  return true;
 }
 bool takeAllLoot(){
  if(!canUseFieldObject())return false;
  Place place=Place::None;int owner=-1,count=0;
  if(auto* chest=findChest(openedChest)){if(!chest->opened)return false;place=Place::Chest;owner=chest->id;count=ChestLootSize;}
  else if(auto* body=findCorpse(openedCorpse)){place=Place::Corpse;owner=body->id;count=CorpseLootSize;}
  else return false;
  auto reject=[&](const char* message){say(message);sound(Cue::Reject,player);return false;};
  if(!reachable({place,0,owner}))return reject("Podejdź bliżej, aby zebrać łup (maks. 2,5 pola).");
  // Plan the whole collection first: a full backpack must leave every source
  // slot intact, including quest fragments and already partially filled stacks.
  auto result=bag;bool any=false,fragment=false;
  for(int slot=0;slot<count;slot++){
   Slot source{place,slot,owner};const Item* value=get(source);if(!value||value->empty())continue;
   any=true;fragment=fragment||newDawnFragment(source,*value);
   Item remaining=*value;packItems(result,remaining);
   if(!remaining.empty())return reject("Brak miejsca w plecaku na cały łup. Zwolnij miejsce i spróbuj ponownie.");
  }
  if(!any){say("Nie ma już nic do zebrania.");return false;}
  bag=result;for(int slot=0;slot<count;slot++)if(Item* value=get({place,slot,owner}))*value={};
  cancelBow();sound(Cue::Pickup,player);
  if(fragment)completeDawnFragmentPickup();else say("Zebrano cały łup do plecaka.");
  return true;
 }
 static constexpr float DropRange=2.5f;
 bool canDropAt(V p)const{return distance(player,p)<=DropRange&&walkable(p);}
 // Quote the reachable capacity rather than offering a quantity that could
 // only be partly delivered. Legacy ground piles can exceed one bag stack.
 int stackRoom(Item value)const{
  if(stowTarget().place==Place::None)return 0;
  int room=0;
  for(auto it:bag){
   if(it.empty())room+=99;
   else if(it.kind==value.kind&&(material(value.kind)||it.tier==value.tier))room+=std::max(0,99-it.count);
  }
  return room;
 }
 bool takeGroundStack(Slot source,Slot destination,int count){
  if(source.place!=Place::Ground||dead()||allocationRequired||storyBlocked()||!reachable(source))return false;
  auto* value=get(source);
  if(!value||value->empty()||!stackable(value->kind)||count<1||count>value->count)return false;
  if((destination.place!=Place::Bag&&destination.place!=Place::Equip)||!get(destination))return false;
  const auto kind=value->kind;
  Item portion=*value;portion.count=count;
  auto result=bag;
  if(count>stackRoom(*value)||!packItems(result,portion)||!portion.empty()){
   say("Brak miejsca w plecaku.");return false;
  }
  bag.swap(result);
  value->count-=count;
  if(!value->count){*value={};discardEmptyGround();}
  if(destination.place==Place::Equip&&isAmmo(kind))selectAmmo(kind);
  sound(Cue::Pickup,player);say("Przedmiot podniesiony.");return true;
 }
 bool drop(Slot from,V p,int count=-1,Slot pile={}){
  Item* a=get(from);
  if(a&&dawnArtifact(a->kind)){say("Serce Świtu jest zbyt cenne, by je porzucić.");return false;}
  if(from.place==Place::Corpse||from.place==Place::Forage||from.place==Place::Chest||dead()||allocationRequired||storyBlocked()||!a||a->empty())return false;
  if(count==-1)count=a->count;
  if(count<1||count>a->count||(count<a->count&&(!stackable(a->kind)||from.place==Place::Ground)))return false;
  if(!reachable(from)||!canDropAt(p)){
   say("Odłóż przedmiot bliżej postaci, na wolne pole.");return false;
  }
  if(from.place==Place::Equip&&from.index==0){cancelBow();swing=0;swingStrong=false;}
  if(from.place==Place::Ground){
   for(auto& entry:ground)if(entry.id==from.index){entry.pos=p;break;}
  }else{
   Item copy=*a;copy.count=count;
   if(pile.place==Place::Ground){
    auto* target=get(pile);
    if(!target||target->kind!=a->kind||!stackable(a->kind)||(!material(a->kind)&&target->tier!=a->tier)||
       !reachable(pile)||target->count>99-count)return false;
    target->count+=count;
   }else addGround(copy,p);
   a->count-=count;if(!a->count)*a={};
   if(from.place==Place::Equip&&from.index==2)offhandChanged();
  }
  sound(Cue::Drop,p);say("Przedmiot odłożony na ziemię.");return true;
 }
 bool use(Slot s){if(s.place==Place::Forage){say("Najpierw zbierz grzyb do plecaka.");return false;}Item* a=get(s);if(s.place==Place::Corpse||s.place==Place::Chest||dead()||allocationRequired||storyBlocked()||potionCd>0||!a||a->empty()||!reachable(s))return false;
  bool mushroom=a->kind==Kind::Mushroom;
  const bool magic=a->kind==Kind::Mana;
  if(!mushroom&&!magic&&a->kind!=Kind::Health)return false;
  float& resource=magic?mana:hp;
  const float cap=magic?maxMana():maxHp();
  if(resource>=cap){say(magic?"Mana jest już pełna.":"Zdrowie jest już pełne.");return false;}
  const int before=magic?int(mana):displayedHp();
  resource=std::min(cap,resource+(mushroom?MushroomHealing:magic?35:50));
  if(magic&&resource>=cap)manaRegenTime=0;
  const int restored=(magic?int(mana):displayedHp())-before;
  effects.push_back({player,"+"+std::to_string(restored)+(magic?" MP":" HP"),1.3f,magic?2:1});
  if(--a->count<=0){
   *a={};
   if(s.place==Place::Ground)discardEmptyGround();
  }
  potionCd=.65f;sound(Cue::Potion,player);say(mushroom?"Zjedzono borowika. Odzyskano zdrowie.":"Wypito miksturę.");return true;
 }
 #include "tower_system.hpp"
 #include "trade_system.hpp"
 #include "skill_system.hpp"
 #include "weapon_system.hpp"
 #include "spear_system.hpp"
 #include "power_attack_system.hpp"
 bool potion(Kind k){
  for(int i=0;i<int(bag.size());i++)if(bag[i].kind==k&&!bag[i].empty())return use({Place::Bag,i});
  say("Brak mikstury w plecaku.");return false;
 }
 template<class Visit> void visitFootprints(V middle,V half,bool feet,Visit visit)const{
  if(inTower()){anyTowerContact(towerFloor,visit,charmerVisiting());return;}
  // The oasis stops feet but not arrows. Stairs have round posts that
  // the hero can skirt, while missiles still use the full structure test.
  if(feet&&inDesert())visit(DesertOasis,OasisRadius);
  // Uprights on the far side are circles, like the stair posts. The
  // near side also has a strut and is swept as solid ground below.
  if(feet&&inRidge()&&ridge::nearBridgeLanding(middle,half.x+half.y))
   for(const auto& post:ridge::bridgePosts())if(!post.front())visit(post.center,ridge::BridgePostRadius);
  if(feet&&inRidge()&&middle.x>35&&middle.x<52&&middle.y>81&&middle.y<102)
   for(int i=0;i<4;i++)visit(ridge::stairPost(i),ridge::StairPostRadius);
  for(int k=0;k<ShrineCount;k++)if(const auto* s=shrine(k))visit(s->pos,ShrineRadius);
  for(const auto& chest:chests)if(chest.location==location)visit(chest.pos,ChestRadius);
  if(hasFountains())for(V at:fountains())visit(at,FountainRadius);
  auto list=sceneryIndex.candidates(middle,std::max(half.x,half.y));
  for(int i=list.next(0);i<int(props.size());i=list.next(i+1)){
   const auto& prop=props[i];
   if(prop.type==RidgeRefuge&&inRidge())continue;
   const float reach=propCollisionReach(prop);
   if(std::abs(prop.pos.x-middle.x)>half.x+reach||std::abs(prop.pos.y-middle.y)>half.y+reach)continue;
   if(anyPropContact(prop,visit))break;
  }
 }
 template<class Circle>
 FootprintHit footprintSweep(V start,V delta,float pad,bool heroStep,Circle circle)const{
  FootprintHit first;
  const V middle=start+delta*.5f;
  const V half={std::abs(delta.x)*.5f+pad+.0001f,std::abs(delta.y)*.5f+pad+.0001f};
  auto visit=[&](V at,float radius){
   if(std::abs(at.x-middle.x)>half.x+radius||std::abs(at.y-middle.y)>half.y+radius)return false;
   const V offset=start-at;
   const float inward=-(offset.x*delta.x+offset.y*delta.y);
   const float reach=radius+pad;
   if(heroStep&&inward<=0){
    // Even a tangent can round one ulp inwards at the end of a roll.
    // Keep an existing contact free to move away from the support.
    const float end=distance(start+delta,at);
    if(end>reach||end>=distance(start,at))return false;
    first={0,at,reach};return true;
   }
   float t=circle(start,delta,at,reach);
   // A rounded endpoint may land just inside an almost tangent circle
   // even when the ray misses. Do not lose travel past the tangent.
   if(heroStep&&t>1&&distance(start+delta,at)<=reach)
    t=std::min(1.f,inward/(delta.x*delta.x+delta.y*delta.y));
   if(t<first.fraction)first={t,at,reach};
   return first.fraction==0;
  };
  visitFootprints(middle,half,heroStep,visit);
  return first;
 }
 FootprintHit footprintContact(V start,V delta,float pad,bool heroStep=false)const{
  return footprintSweep(start,delta,pad,heroStep,segmentCircle);
 }
 // First solid contact along the whole step. Water, lava and gaps affect
 // footing only. Keep the same obstacle footprints for both sides of combat.
 template<class Circle=decltype(&segmentCircle)>
 float solidContact(V start,V delta,float pad,Circle circle=segmentCircle)const{
  if(inTower())return 2;
  const float first=footprintSweep(start,delta,pad,false,circle).fraction;
  return inRidge()?std::min(first,ridgeStructureContact(ridgeLight,start,delta,pad,circle)):first;
 }
 float shotObstruction(V start,V velocity,float padding,bool last=true,V carry={},double seconds=1)const{
  // Resolve the fractional starting position relative to the obstacle,
  // before projection. Adding the carry to the endpoint alone bends the ray.
  return solidContact(start,velocity*float(seconds),padding,[=](V from,V,V center,float radius){
   return shotContact(from-center,velocity,radius,last,carry,seconds);
  });
 }
 // Test the same normalized ray the projectile will actually follow.
 bool clearIncomingRay(V from,V target,float speed,float padding)const{
  const V delta=target-from;
  const float d=length(delta);
  const V velocity=d>0?delta*(1/d)*speed:V{};
  return shotObstruction(from,velocity,padding,true,{},d/speed)>1;
 }
 bool blockedGround(V p,float radius)const{
  return (inRidge()&&ridgeLight.blocked(p,radius))||
         (inMarsh()&&marsh::deep(p,radius))||(inVolcano()&&(volcanoLava(p,radius)||caldera_rifts::blocked(p,radius)));
 }
 // Sweep the body between two samples, including the thin wedge where
 // a bridge joins a bank. A dry destination alone is not sufficient.
 float groundInterior(V from,V delta,float radius)const{
  auto blocked=[&](V p,float extra){return blockedGround(p,radius+extra);};
  if(!inRidge())return interiorContact(from,delta,blocked);
  if(ridgeLight.acrossDeck(from,delta,radius))return 2;
  if(ridge::dot(delta,delta)<.25f)return interiorContact(from,delta,blocked);
  // A queue repeatedly tests the same long segment along the very
  // edge of the bridge, sometimes thousands of subdivisions per test.
  // Only terrain depends on this key. Live neighbours and props are
  // still checked on every approach, outside this function.
  struct Crossing {
   V from,delta;
   float radius,hit;
   unsigned seals;
  };
  static thread_local std::array<Crossing,256> recent{};
  auto bits=[](float x){
   std::uint32_t value;
   static_assert(sizeof(value)==sizeof(x));
   std::memcpy(&value,&x,sizeof(value));return value;
  };
  const auto tag=(bits(from.x)*37u+bits(from.y))*53u+bits(delta.x)*17u+bits(delta.y)+bits(radius);
  auto& slot=recent[(tag*2654435761u)>>24];
  const unsigned seals=unsigned(ridgeLight.steps)+2u*ridgeLight.gate+4u*ridgeLight.vault;
  if(slot.from.x==from.x&&slot.from.y==from.y&&slot.delta.x==delta.x&&slot.delta.y==delta.y&&
     slot.radius==radius&&slot.seals==seals)return slot.hit;
  const float hit=interiorContact(from,delta,blocked,[&](V part,V stride){
   // Allow for rounding a subsegment back into world coordinates.
   return ridgeLight.acrossDeck(part,stride,radius+.00005f);
  });
  slot={from,delta,radius,hit,seals};
  return hit;
 }
 bool groundStepBlocked(V from,V to,float radius)const{
  if(!inRidge()&&!inMarsh()&&!(inVolcano()&&(lavaStepPossible(from,to,radius)||caldera_rifts::possible(from,to,radius))))return false;
  if(blockedGround(to,radius))return true;
  if(from.x==to.x&&from.y==to.y)return false;
  if(inVolcano()&&radius==0){
   if(caldera_rifts::crossesLip(from,to))return true;
   if(!possibleLava(from.x,to.x,0))return false;
  }
  return groundInterior(from,to-from,radius)<=1;
 }
 bool heroTerrainClear(V p)const{
  if(inTower())return towerGroundClear(p,towerFloor);
  return p.x>=MapWalkMin&&p.y>=MapWalkMin&&p.x<=MapWalkMax&&p.y<=MapWalkMax&&
         !blockedGround(p,HeroBodyRadius)&&(!inDesert()||!desertWater(p,HeroBodyRadius));
 }
 bool walkable(V p)const{
  if(inTower())return towerWalkable(p,towerFloor,charmerVisiting());
  if(!heroTerrainClear(p))return false;
  if(shrineBlocks(p,HeroBodyRadius))return false;
  if(hasFountains())for(V f:fountains())if(distance(p,f)<FountainRadius+HeroBodyRadius)return false;
  for(const auto& c:chests)if(c.location==location&&distance(p,c.pos)<ChestRadius+HeroBodyRadius)return false;
  auto list=sceneryIndex.candidates(p,HeroBodyRadius);
  for(int i=list.next(0);i<int(props.size());i=list.next(i+1)){
   const auto& q=props[i];
   if(q.type==RidgeRefuge&&inRidge())continue;
   if(propBlocks(q,p,HeroBodyRadius))return false;
  }
  return true;
 }
 float elevation(V p)const{return terrain_height::height(location,p);}
 float surfaceDistance(V a,V b)const{return terrain_height::surfaceDistance(location,a,b);}
 // Round obstacles are swept separately so a glancing blow can slide
 // along their edge. Stop at a narrow inlet even if the far end is dry.
 float heroGroundContact(V from,V stride,bool sweptUprights=false,float lip=HeroBodyRadius)const{
  const V to=from+stride;
  if(!inTower()&&(to.x<MapWalkMin||to.y<MapWalkMin||to.x>MapWalkMax||to.y>MapWalkMax))return 1;
  if(location==WorldLocation::Forest||inDesert())return 2;
  if(inVolcano()&&!lavaStepPossible(from,to,HeroBodyRadius)&&!caldera_rifts::possible(from,to,lip))return 2;
  auto blocked=[&](V p,float margin){
   if(inTower())return !towerGroundClear(p,towerFloor,margin);
   const float pad=HeroBodyRadius+margin;
   if(inRidge())return ridgeLight.barrierBlocked(p,pad,pad,sweptUprights)||ridge::outsideLand(p,.12f+pad);
   if(inVolcano())return volcanoLava(p,pad)||caldera_rifts::blocked(p,lip+margin);
   return inMarsh()&&marsh::deep(p,pad);
  };
  if(blocked(to,0))return 1;
  if(inRidge()&&ridgeLight.acrossDeck(from,stride,HeroBodyRadius))return 2;
  return interiorContact(from,stride,blocked);
 }
 // A convex edge can block both component steps at once. Follow the
 // part of the input tangent to the edge, including the round timbers
 // at the bridge ends. Do not bend movement across a narrow inlet.
 V bankStep(V start,V at,V rest,float lip)const{
  V normal{};
  bool causeway=false,road=false,rift=false;
  const bool post=inRidge()&&ridge::bridgePostDistance(at,HeroBodyRadius,&normal)<HeroBodyRadius+.0005f;
  auto margin=[&](V p){
   return inRidge()?ridge::margin(p)-(.12f+HeroBodyRadius):marsh::shore(p)+.55f-HeroBodyRadius;
  };
  if(inVolcano()){
   normal=lavaBankNormal(at,HeroBodyRadius,.0005f);
   if(normal.x==0&&normal.y==0){
    rift=true;
    normal=caldera_rifts::lipNormal(at,lip+.0005f);
   }
   if(normal.x==0&&normal.y==0)return at;
  }else if(!post){
   const float gap=margin(at);
   if(gap>std::max(.0005f,1.7f*length(rest)))return at;
   V gradient{};
   if(inMarsh()&&marsh::causewayShore(at,gradient,road)==marsh::shore(at)){
    causeway=true;
    normal=normalized(gradient);
   }else if(inRidge()&&1.58f-ridge::bridge(at)>=gap+.12f+HeroBodyRadius-.00001f){
    const V axis=ridge::BridgeB-ridge::BridgeA;
    normal=normalized(ridge::BridgeA+axis*ridge::along(at,ridge::BridgeA,ridge::BridgeB)-at);
   }else{
    // Use a wider derivative away from corners. At a junction the
    // opposite sample can belong to a different bank.
    auto slope=[&](V axis){
     const V wide=axis*.004f;
     const float a=margin(at+wide),b=margin(at-wide);
     if(std::abs(a+b-2*gap)<.000065f)return (a-b)*125.f;
     const V near=axis*.00022f;
     return (margin(at+near)-margin(at-near))*(.5f/.00022f);
    };
    normal=normalized(V{slope({1,0}),slope({0,1})});
   }
  }
  // Follow the tangent halfway along a curved lip. Integrating just
  // the initial tangent loses a different amount on each long slide.
  float inward=-ridge::dot(normal,rest);
  if(inward>0&&(causeway||(inVolcano()&&!rift))){
   const V mid=at+(rest+normal*inward)*.5f;
   V next{};
   if(inVolcano())next=lavaBankNormal(mid,HeroBodyRadius,.001f);
   else{
    bool alongRoad;
    marsh::causewayShore(mid,next,alongRoad);
    next=alongRoad==road?normalized(next):V{};
   }
   if(ridge::dot(normal,next)>.995f){
    normal=next;
    inward=-ridge::dot(normal,rest);
   }
  }
  // Rounding the closest point on a diagonal timber can put adjacent
  // samples on opposite sides of its boundary. Keep the outward part
  // of a grazing stride and make room for the whole chord below.
  const V tangent=rest+normal*(post?std::max(0.f,inward):inward);
  if(length(tangent)<.00001f)return at;
  auto clear=[&](V next){
   return walkable(next)&&heroGroundContact(start,next-start,false,lip)>1&&
          footprintContact(at,next-at,HeroBodyRadius,true).fraction>1;
  };
  if(post&&inward>0){
   // Integrate the arc on a rounded end, just like a tree trunk. At the
   // joint the other timber can still block it, so test the full path.
   constexpr float beam=ridge::BridgePostRadius+HeroBodyRadius;
   constexpr float brace=ridge::BridgeBraceRadius+HeroBodyRadius;
   for(const auto& p:ridge::bridgePosts())if(p.front()){
    for(const auto& cap:{FootprintHit{0,p.center,beam},FootprintHit{0,p.base,beam},FootprintHit{0,p.brace,brace}}){
     if(distance(at,cap.center)>cap.radius+.0001f)continue;
     const V next=cap.slide(at,rest);
     if((next.x!=at.x||next.y!=at.y)&&clear(next))return next;
    }
   }
  }
  // A shallow bend and float rounding can put the first sample of
  // the sweep back on the wet side, even when both ends are dry.
  const float span=length(rest);
  const float allowed=std::max(0.f,inward)+.06f*span;
  constexpr float firstInset=.000035f;
  for(float inset:{firstInset,.00014f,.00045f,.0015f,.0045f}){
   V slide=tangent+normal*std::min(inset,allowed);
   // The remaining part of an input can be shorter than the
   // dead zone used for facing. Keep that fraction of the stride.
   const float run=length(slide);
   if(run>span)slide=slide*(span/run);
   const V next=at+slide;
   if(!clear(next)){
    // A solid prop can intercept the slide even if the input
    // itself would hit water first. Keep the path up to that contact.
    if(!inVolcano()&&inset==firstInset){
     const auto edge=footprintContact(at,slide,HeroBodyRadius,true);
     if(edge.fraction>0&&edge.fraction<=1){
      const V near=at+slide*std::max(0.f,edge.fraction-.00003f/length(slide));
      if(clear(near)&&(near.x!=at.x||near.y!=at.y))return near;
     }
    }
    // Two lips or a bridge post and its brace can meet within
    // one stride. Turn at the join and keep the unused step.
    V second{};
    if(rift&&caldera_rifts::blocked(next,lip))second=caldera_rifts::lipNormal(next,lip);
    if(post&&ridge::bridgePostDistance(next,HeroBodyRadius,&second)>=HeroBodyRadius)second={};
    if(ridge::dot(normal,second)<.995f&&ridge::dot(second,slide)<0&&ridge::dot(second,rest)<0){
     float a=0,b=1;
     for(int k=0;k<11;k++){
      const float t=(a+b)*.5f;
      const V p=at+slide*t;
      if(post?ridge::bridgePostBlocked(p,HeroBodyRadius):caldera_rifts::blocked(p,lip))b=t;else a=t;
     }
     const V join=at+slide*a;
     const V left=rest*(1-a);
     const V end=join+left+second*(.000025f-ridge::dot(left,second));
     if(clear(join)&&clear(end)&&heroGroundContact(join,end-join,false,lip)>1&&
        footprintContact(join,end-join,HeroBodyRadius,true).fraction>1)return end;
    }
    continue;
   }
   // The end of a raised trail and the dry bank overlap. At the join
   // the rest of the input may already point away from the water.
   if(causeway&&marsh::nearCausewayJoin(at,span,HeroBodyRadius)){
    const auto onOtherBank=[&](V p){
     const float other=road?marsh::poolShore(p):marsh::CausewayRadius-marsh::road(p);
     return other>=HeroBodyRadius-.55f;
    };
    if(!onOtherBank(at)&&onOtherBank(next)){
     float a=0,b=1;
     for(int k=0;k<11;k++){
      const float t=(a+b)*.5f;
      if(onOtherBank(at+slide*t))b=t;else a=t;
     }
     const V join=at+slide*b;
     const V end=join+rest*(1-b);
     if(clear(join)&&walkable(end)&&heroGroundContact(join,end-join,false,lip)>1&&
        footprintContact(join,end-join,HeroBodyRadius,true).fraction>1)return end;
    }
   }
   return next;
  }
  return at;
 }
 // The clearance around a stairwell ends in a quarter-circle. Follow
 // that arc into the flat railing instead of testing two blocked axes.
 V stairSlide(V at,V rest)const{
  for(int side:{1,-1}){
   if(!stairPresent(side))continue;
   const V base=towerStairBase(side);
   const auto box=towerStairFootprint(side);
   const auto nearest=[&](V p){
    const V q=p-base;
    return base+V{std::clamp(q.x,box.left,box.right),std::clamp(q.y,-box.halfWidth,box.halfWidth)};
   };
   const V center=nearest(at),normal=at-center;
   if(normal.x==0||normal.y==0||length(normal)>TowerStairPlayerRadius+.0003f)continue;
   V next=FootprintHit{0,center,TowerStairPlayerRadius}.slide(at,rest);
   // Once the corner is behind us, keep the full clearance to the wall.
   const V foot=nearest(next),offset=next-foot;
   if(length(offset)<TowerStairPlayerRadius+.00002f)
    next=foot+normalized(offset)*(TowerStairPlayerRadius+.00002f);
   if(walkable(next)&&footprintContact(at,next-at,0,true).fraction>1)return next;
  }
  return at;
 }
 V travelEnd(V from,V delta,terrain_height::Travel travel=terrain_height::Travel::Surface,V* remainder=nullptr)const{
  if(delta.x==0&&delta.y==0)return from;
  const float span=length(delta);
  constexpr float rounding=HeroBodyRadius+.07f;
  // Keep the hero on basalt even between two simulation samples on
  // a rounded lip. A 50 ms sprint can cover .42 tiles. At .35
  // radius the inside of its chord still clears the .28 footprint.
  // Leave older saves and knockbacks in the inner margin free to move.
  auto support=[&](V at,float inner){
   float outside=rounding;
   if(!caldera_rifts::blocked(at,outside))return outside;
   for(int k=0;k<8;k++){
    const float r=.5f*(inner+outside);
    if(caldera_rifts::blocked(at,r))outside=r;else inner=r;
   }
   return inner;
  };
  float lip=inVolcano()?support(from,HeroBodyRadius):HeroBodyRadius;
  auto legal=[&](V at){
   return walkable(at)&&(lip==HeroBodyRadius||!caldera_rifts::blocked(at,lip));
  };
  float limit=inTower()||rolling()?.08f:.12f;
  if(inRidge()&&travel==terrain_height::Travel::Surface&&span>.02f&&ridge::nearLanding(from,span))limit=.02f;
  // Following the curved brink with a long axis slide would lose some
  // legal diagonal travel, delaying pursuit near the roost or the lava.
  // Keep the full chord test between two dry ends at a narrow inlet.
  if((inRidge()||inMarsh()||inVolcano())&&travel==terrain_height::Travel::Surface&&span>(inRidge()?.0025f:.012f)){
   const V terrainStep=terrain_height::playerStep(location,from,delta);
   if(inVolcano()||span>limit?heroGroundContact(from,terrainStep,false,lip)<=1:!heroTerrainClear(from+terrainStep)){
    limit=.012f;
    // At a trail junction the supporting bank can change within one
    // slide. Only refine the short steps where both edges are in reach.
    if(inRidge()&&span<=.5f){
     float second;
     const float first=ridge::landMargin(from,&second);
     constexpr float edge=.12f+HeroBodyRadius;
     if(first<edge+1.6f*span&&second>edge-1.6f*span)limit=.0025f;
    }
   }
  }
  // The curved bank and the end of a causeway can support different
  // halves of one step, even with both ends on dry land. Refine only
  // a crossing that touches the water at that join.
  if(inMarsh()&&travel==terrain_height::Travel::Surface&&span>.0025f&&span<=.5f&&
     marsh::nearCausewayJoin(from,span,HeroBodyRadius)&&heroGroundContact(from,delta)<=1)limit=.0025f;
  const int steps=std::max(1,int(std::ceil(span/limit)));
  const V step=delta*(1.f/steps);
  auto pace=[&](V at,V delta){return travel==terrain_height::Travel::Surface?terrain_height::playerStep(location,at,delta):delta;};
  for(int i=0;i<steps;i++){
   if(inVolcano()&&lip<rounding&&i)lip=support(from,lip);
   // Even an ordinary walk can lose a fraction of a tile at high
   // update rates. Recover just the rounding of the previous step.
   const V intent=pace(from,step);
   V carry=remainder?*remainder:V{};
   const V stride=intent+carry;
   if(remainder)*remainder={};
   const V end=from+stride;
   const float ground=heroGroundContact(from,stride,true,lip);
   // The stored end can round one component away at the tail of a
   // roll. Check the segment that the hero will actually occupy.
   const V stepOnMap=end-from;
   const auto hit=footprintContact(from,stepOnMap,inTower()?0.f:HeroBodyRadius,true);
   if(hit.fraction>1){
    if(ground>1){
     if(remainder)*remainder=stride-(end-from);
     from=end;continue;
    }
   }else if(ground>1||inRidge()||inMarsh()){
    const V slide=hit.slide(from,intent,&carry);
    if(walkable(slide)&&heroGroundContact(from,slide-from,true,lip)>1){
     if(remainder)*remainder=carry;
     if(slide.x==from.x&&slide.y==from.y&&(!remainder||(carry.x==0&&carry.y==0)))break;
     from=slide;continue;
    }
    // A second support can stop the slide before its intended end.
    // Follow the first support up to the join, instead of selecting
    // an arbitrary coordinate axis to squeeze through their bases.
    if((inMarsh()||inRidge()||inTower())&&!walkable(slide)){
     V blocked=slide;
     V nearest=from;
     float a=hit.fraction,b=1;
     for(int n=0;n<12;n++){
      const float t=(a+b)*.5f;
      const V q=FootprintHit{hit.fraction/t,hit.center,hit.radius}.slide(from,stride*t);
      if(walkable(q)&&heroGroundContact(from,q-from)>1){a=t;nearest=q;}
      else{b=t;blocked=q;}
     }
     if(ground>1||distance(nearest,from)>.0001f){
      if(!inTower()&&nearest.x==from.x&&nearest.y==from.y)break;
      // The join may be reached near the beginning of a stride.
      // Let the next support guide the remaining part of that stride.
      const V rest=stride*(1-a);
      from=nearest;
      if(length(rest)>.0001f){
       FootprintHit next;
       if(inTower()){
        // The hearth is a row of overlapping supports. A straight sweep
        // from their join can hit the old one immediately. Use the circle
        // entered by the actual arc, with its built-in player clearance.
        anyTowerContact(towerFloor,[&](V at,float radius){
         if(distance(blocked,at)>=radius)return false;
         next={0,at,radius};return true;
        },charmerVisiting());
       }else next=footprintContact(from,rest,HeroBodyRadius,true);
       if(next.fraction<=1){
        const V around=next.slide(from,rest);
        if(walkable(around)&&heroGroundContact(from,around-from)>1)from=around;
       }
      }
      continue;
     }
    }
   }
   // Keep the walkable part of a blocked stride. Trying the full X and Y
   // amounts first could turn a head-on stop into a sideways step.
   const V start=from;
   float lo=0,hi=std::min(1.f,ground);
   constexpr float inset=1.f/512;
   if(hi>inset&&legal(start+stride*inset)){
    while(hi-lo>inset){
     const float t=(lo+hi)*.5f;
     if(legal(start+stride*t))lo=t;else hi=t;
    }
    from=start+stride*lo;
   }
   if(inTower()&&ground<=1&&hit.fraction>1){
    const V next=stairSlide(from,stride*(1-lo));
    if(next.x!=from.x||next.y!=from.y){from=next;continue;}
   }
   // An exact axis and an almost identical diagonal must follow the
   // same sloping bank. Only the two-axis fallback needs both components.
   if((inRidge()||inMarsh()||inVolcano())&&ground<=1){
    const V next=bankStep(start,from,pace(from,step*(1-lo)),lip);
    if(next.x!=from.x||next.y!=from.y){from=next;continue;}
   }
   if(step.x!=0&&step.y!=0){
    const V rest=step*(1-lo);
    auto axis=[&](V amount){
     const V part=pace(from,amount);
     const V candidate=from+part;
     // Two clear axis steps can still put the player straight across
     // a narrow inlet. The chord of this stride must stay on dry ground.
     if(walkable(candidate)&&heroGroundContact(from,part,false,lip)>1&&
        (ground>1||heroGroundContact(start,candidate-start,false,lip)>1))from=candidate;
     else if(!inTower()&&ground<=1&&heroTerrainClear(candidate)){
      // Along the map border the full axis step can end inside a
      // second obstacle. Keep the free path up to that support.
      const V run=candidate-from;
      const auto edge=footprintContact(from,run,HeroBodyRadius,true);
      if(edge.fraction>0&&edge.fraction<=1){
       const V near=from+run*std::max(0.f,edge.fraction-.00002f/length(run));
       if(walkable(near)&&heroGroundContact(start,near-start,false,lip)>1)from=near;
      }
     }
    };
    axis({rest.x,0});axis({0,rest.y});
   }
   if(from.x==start.x&&from.y==start.y)break;
  }
  return from;
 }
 void move(V delta,bool turn=true,terrain_height::Travel travel=terrain_height::Travel::Surface){
  if(heroImmobilized())return;
  player=travelEnd(player,delta,travel,&travelRemainder);
  if(turn&&length(delta)>.001f&&!combatFacingActive())facing=normalized(delta);
 }
 bool canSprintNow()const{return !guarding()&&!bowDrawing&&!holdingMelee()&&!spearActive();}
 float walkDistance(float dt,float walkTime,bool canSprint,bool running,float* endSpeed=nullptr)const{
  const auto pace=canSprint?animation.sprintStep(running,walkTime):AnimationState::SprintStep{};
  const auto speed=[&](float blend){
   return (equipment[4].empty()||equipment[4].kind==Kind::ScoutBoots?WalkSpeed:BootsSpeed)*(1+(RunMultiplier-1)*blend)
          *(bowDrawing?.55f:spearActive()?.62f:1.f);
  };
  // Target prediction needs the instantaneous pace at the whistle.
  if(endSpeed)*endSpeed=walkTime>0?speed(pace.end)*(effectTimeLeft(speedSeconds-dt)>0?1+ShrineBonus:1):0;
  // Only walking time at the end of this tick can benefit, including a partial final tick.
  const float boosted=float(std::clamp(speedSeconds-(dt-walkTime),0.,double(walkTime)));
  return (walkTime+boosted*ShrineBonus)*speed(pace.average);
 }
 void advanceHeroHitReaction(float dt){
  if(heroHitReactionRemaining<=0||dt<=0)return;
  heroHitReactionRemaining=std::max(0.f,heroHitReactionRemaining-dt);
  if(heroHitReactionRemaining<.00001f)clearHeroHitReaction();
 }
 Enemy* findEnemy(int id){for(auto&e:enemies)if(e.id==id&&e.alive)return &e;return nullptr;}
 float volcanoSpecialPose(const Enemy& e)const{
  if(e.type==VolcanoBossType){
   if(e.eruptionWindup>0)return (VarkhorFirstFissure-e.eruptionWindup)/VarkhorEruptionGesture;
   for(const auto& fissure:fissures)if(fissure.owner==e.id&&fissure.age<VarkhorEruptionGesture)return fissure.age/VarkhorEruptionGesture;
  }
  return e.abilityBusy()?e.abilityAge/e.abilityProfile().duration():-1.f;
 }
 void beginEnemyDeath(Enemy& e,float previousFlash){
  e.deathMotion=e.animation;e.deathDirection=e.hitDirection;e.deathElapsed=0;
  e.deathAttack=e.attackPose();e.deathWindup=e.windup;e.deathStrike=e.strike;e.deathFlash=previousFlash;
  if(e.type==CopperOwl){
   e.deathAction=ridge::diveFraction(e.pos,e.owlFrom,e.owlTarget);
   e.owlFrom=e.pos;
   e.owlTarget=testSummon(e.id)?summonedOwlLanding(e.pos,player):inRidge()?ridge::Roost:e.pos;
  }else if(ridgeResident(e.type)){
   e.deathAction=e.ridgeAttackPhase();
   e.deathSpecial=e.type==EclipseMoth?e.lunarWingPhase(time):e.ridgeSpecialPose();
  }else if(e.type>=VolcanoFirstType&&e.type<=VolcanoBossType){
   e.deathAction=e.volcanoAction();e.deathSpecial=volcanoSpecialPose(e);
  }else{
   e.deathAction=e.type==BoarType?e.boarVisualPhase():newDesertEnemy(e.type)?e.volcanoAction():
                 regionalEnemy(e.type)?e.abilityAction():e.heavyMeleePhase();
   e.deathSpecial=(e.type==CopperScarabType||e.type==SandCobraType)&&e.abilityBusy()?e.abilityAge:e.boulderProgress();
  }
  if(e.type==CinderhornType&&e.chargeBusy()){
   using namespace forest_boar_motion;
   const auto& charge=chargeProfile(e.type);
   if(e.boarWindup>0)e.deathCharge=encoded(Action::Windup,1-e.boarWindup/charge.windup);
   else if(e.boarRush>0)e.deathCharge=encoded(Action::Rush,1-e.boarRush/charge.duration);
   else if(e.boarRecovery>0)e.deathCharge=encoded(Action::Recovery,1-e.boarRecovery/charge.recovery);
   e.deathChargeHit=e.boarHit;
  }
 }
 void advanceEnemyDeaths(float dt){
  const float step=std::clamp(dt,0.f,.05f);
  for(auto& e:enemies)if(e.dying()){
   const float before=e.deathElapsed,contact=e.contactTime();
   e.deathElapsed+=step;
   if(e.type==CopperOwl){
    const float t=enemy_death::ease(e.deathElapsed/contact);
    e.pos=e.deathElapsed>=contact?e.owlTarget:e.owlFrom+(e.owlTarget-e.owlFrom)*t;
   }
   if(before<contact&&e.deathElapsed>=contact)sound(enemyFallCue(e.type),e.pos);
   if(e.deathElapsed>=enemy_death::endTime(e.type)*e.fallTimeScale())e.deathElapsed=-1;
  }
 }
 void settleEnemyDeaths(){for(auto& e:enemies)if(e.dying()){if(e.type==CopperOwl)e.pos=e.owlTarget;e.deathElapsed=-1;}}
 void duneFootfalls(const Enemy& e,V previous,float oldPhase,float dt){
  if(!e.animation.moving||dt<=0)return;
  const V movement=e.pos-previous,travel=normalized(movement);
  const auto forward=actorFacing(e.animation.facingInitialized?e.animation.facingAngle:int(e.animation.direction)*AnimationPi/4);
  const float phase=e.animation.phase;
  const float advanced=phase-oldPhase+(phase<oldPhase?1.f:0.f);
  if(advanced<=0)return;
  constexpr std::size_t emittersPerStep=1+std::size(desert_motion::DuneDustRim);
  constexpr std::size_t DustLimit=4*emittersPerStep;
  for(int leg=0;leg<6&&duneDust.size()+emittersPerStep<=DustLimit;leg++){
   const float start=oldPhase+leg/6.f,next=std::floor(start)+1;
   if(next>start+advanced)continue;
   const float fraction=std::clamp((next-start)/advanced,0.f,1.f);
   const V support=previous+movement*fraction;
   const float life=desert_motion::DuneDustDuration-dt*(1-fraction);
   int emitter=0;
   const auto emit=[&](desert_motion::DuneFoot foot,unsigned grains){
    const float sx=foot.right*forward.y+foot.forward*forward.x;
    const float sy=(foot.forward*forward.y-foot.right*forward.x)*ActorGroundSquash;
    const V offset{sx/80+sy/40,sy/40-sx/80};
    const V outward=normalized(offset);
    const V at=support+offset;
    const unsigned seed=hash(e.id*7+leg,int(at.x*21+at.y*39)+977*emitter++);
    duneDust.push_back({at,outward*1.12f-travel*.24f,life,seed,grains});
   };
   emit(desert_motion::duneFoot(leg,e.animation.moveBlend),desert_motion::DuneDustGrains);
   // The body compresses the sand around its whole base with each footfall.
   for(const auto rim:desert_motion::DuneDustRim)emit(rim,desert_motion::DuneRimGrains);
  }
 }
 void hit(Enemy& e,float amount,DamageType type=DamageType::Physical,bool critical=false,V direction={},HitSource source=HitSource::Ordinary,Kind ammunition=Kind::None,ImpactTime when={},const V* contactPoint=nullptr){
  if(!e.alive||(source!=HitSource::BowArrow&&e.highOwl()))return;
  const V at=targetAt(e,when);
  direction=normalized(length(direction)>.001f?direction:at-player);
  if(length(direction)<.001f)direction=normalized(facing);
  if(length(direction)<.001f)direction={1,0};
  e.hitDirection=direction;
  const float airborne=e.highOwl()?65.f+e.owlFlightHeight():0.f;
  const Kind arrow=source==HitSource::BowArrow?ammunition:Kind::None;
  addCombatImpact({at-direction*(e.radius()*.34f),direction,airborne>0?airborne:enemyInfo(e.type).visualHeight*.47f,
                   specialArrow(arrow)?EnchantedImpactLife:EnemyImpactLife,type,critical,impactMaterial(e.type),
                   e.type==CopperOwl?e.id:-1,arrow,type==DamageType::Physical&&furyActive(when)});
  // Multiply the armor-reduced normal hit, so a critical is exactly +150%.
  amount=damageAfterArmor(amount,enemyDefense(e,type))*(critical?CriticalMultiplier:1.f);
  // One bonus at impact, including ammunition, charge, skills and criticals.
  if(type==DamageType::Physical)amount*=attackMultiplier(when);
  const float previousFlash=e.flash;
  e.hp-=amount;e.flash=enemyHitRecovery(e.type);
  if(e.type==CopperOwl&&when.step&&when.step->targets.starts){
   // A swept shot lands inside an already resolved stride. Stop the low
   // approach at contact and count recoil from that instant, not frame end.
   const auto& targets=when.step->targets;
   const float after=std::max(0.f,targets.duration-when.elapsed);
   tickActionTimer(e.flash,after);
   if(targets.starts[&e-enemies.data()].takeoffPending&&after>0){
    e.pos=at;e.strideRemainder={};
   }
  }
  float lift=0;for(const auto& effect:effects)if(effect.damageNumber&&distance(effect.pos,at)<.1f)lift=std::max(lift,effect.height-enemyInfo(e.type).visualHeight+24);
  effects.push_back({at,std::to_string(int(std::round(amount))),critical?1.25f:.95f,0,true,critical,std::max(enemyInfo(e.type).visualHeight+18,airborne+30)+std::min(lift,90.f)});
  sound(enemyHitCue(e.type),at);
  if(e.hp>0){
   if(source==HitSource::BowArrow||type==DamageType::Magic)noticeRangedHit(e,at,contactPoint);
   return;
  }
  e.pos=at; // A fatal interruption ends the charge here, before moveEnemies.
  beginEnemyDeath(e,previousFlash);
  sound(enemyDyingCue(e.type),e.pos);
  e.alive=false;e.hp=0;e.animation.moving=false;e.windup=e.strike=e.flash=e.boulderWindup=e.boulderRecovery=0;e.recoil={};e.patrolGoalActive=false;e.behavior=EnemyBehavior::Idle;
  e.boarWindup=e.boarRush=e.boarRecovery=0;e.boarDirection=e.boarAim={};e.boarHit=false;e.eruptionWindup=0;
  e.endAbility(); // A bolt already released survives its caster.
  fissures.erase(std::remove_if(fissures.begin(),fissures.end(),[&](const auto& b){return b.owner==e.id;}),fissures.end());
  boulders.erase(std::remove_if(boulders.begin(),boulders.end(),[&](const Boulder& b){return b.owner==e.id;}),boulders.end());
  if(enemyBoss(e.type))sound(Cue::Victory,e.pos);
  kills++;
  xp+=enemyInfo(e.type).experience;
  e.loot=rollEnemyLoot(e.type,rng,location,difficulty);
  // Each newly cleared route to the next realm brings one shipment.
  // The saved boss flags prevent duplicate deliveries on revisits.
  auto restock=[&](bool& cleared){
   if(!cleared)merchantArrows=MerchantArrowCapacity;
   cleared=true;
  };
  if(testSummon(e.id)){for(auto& drop:e.loot)if(drop.kind==Kind::DawnShard)drop={};}
  else if(e.type==3){bossDead=true;say("Kamienny Strażnik pokonany! PPM na ciele: łup i część Serca Świtu.");}
  else if(e.type==DesertBossType){restock(desertBossDead);say("Żywa Wydma rozsypała się! PPM: łup i druga część Serca Świtu.");}
  else if(e.type==CopperOwl){owlFreed=true;say("Cień opuścił Sowę. Ostatni odłamek czeka pod kopułą obserwatorium.");}
  else if(e.type==BellKeeper){restock(marshBossDead);say("Dzwonnik Topieli pokonany. Zbierz czwartą część Serca z jego szczątków.");}
  else if(e.type==VolcanoBossType){restock(volcanoBossDead);say("Varkhor pokonany! PPM na ciele: trzecia część Serca Świtu.");}
  while(xp>=experienceForLevel(level)){xp-=experienceForLevel(level);level++;attributePoints+=PointsPerLevel;skillPoints+=SkillPointsPerLevel;allocationRequired=true;cancelBow();hp=float(maxHp());mana=float(maxMana());manaRegenTime=0;sound(Cue::LevelUp,player);effects.push_back({player,"NOWY POZIOM",2,3});}
 }
 bool attack(V aim={}){
  if(guarding())return false;
  if(heroImmobilized()||knockedBack()||dead()||allocationRequired||storyBlocked()||inTower()||rolling()||attackCd>0||archetype(equipment[0].kind)==Kind::Bow)return false;
  aimMelee(aim);
  const Kind weapon=archetype(equipment[0].kind);
  if(weapon==Kind::None){
   faceThrust();animation.swordStow=0;beginAttackCooldown(.50f);
   meleeDuration=swing=PunchDuration;swingStrong=false;sound(Cue::Swing,player);return true;
  }
  if(weapon==Kind::Spear)return startSpear();
  if(weapon==Kind::Axe||weapon==Kind::Dagger)return startAxeOrDagger(weapon);
  animation.swordStow=0;beginAttackCooldown(SwingCooldown);meleeDuration=SwingDuration;swingStrong=false;swing=SwingDuration;sound(Cue::Swing,player);
  hitMeleeArea(player,float(damage()));
  return true;
 }
 void hitMeleeArea(V origin,float amount,ImpactTime when={}){
  // Short weapon swings land in front.
  // Keep the same attack roll and damage for the whole sweep, even on level-up.
  const bool critical=rollCritical();
  const V axis=normalized(facing);
  for(auto& enemy:enemies)if(enemy.alive){
   const V offset=targetAt(enemy,when)-origin;
   if(offset.x*axis.x+offset.y*axis.y < -ImpactEdge)continue;
   if(length(offset)<=MeleeRange+ImpactEdge&&weaponContactBlock(origin,offset,MeleeCoverPadding)>1)hitWeapon(enemy,amount,critical,offset,when);
  }
 }
 bool spell(V aim={}){
  if(guarding())return false;
  if(heroImmobilized()||knockedBack()||dead()||allocationRequired||storyBlocked()||inTower()||rolling()||spellRemaining(selectedSpell)>0||bowDrawing)return false;
  if(!knowsSpell(selectedSpell)){say("Najpierw poznaj zaklęcie u Eldrina. K otwiera księgę czarów.");sound(Cue::Reject,player);return false;}
  const auto& definition=spellDefinition(selectedSpell);
  if(mana<definition.mana){say(std::string(definition.name)+" — potrzebujesz "+std::to_string(int(definition.mana))+" many.");sound(Cue::Reject,player);return false;}
  cancelMeleeHold();swing=0;swingStrong=false;mana-=definition.mana;
  spellGesture=SpellGestureDuration;
  if(!projectileSpell(selectedSpell)){castAdvanced(selectedSpell,aim);return true;}
  const V directions[]={{1,-1},{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1},{0,-1}};
  V direction=normalized(length(aim)>.001f?aim:directions[int(animation.direction)]);
  spellCd=spellCooldownTotal=definition.cooldown;facing=direction;animation.face(direction.x,direction.y);
  fireballs.push_back({player,direction*definition.speed,definition.range,float(spellDamage(selectedSpell)),rollCritical(),selectedSpell});
  sound(selectedSpell==Spell::IceShard?Cue::IceCast:selectedSpell==Spell::LightningOrb?Cue::LightningCast:Cue::FireballCast,player);return true;
 }
 void explode(V position,float amount,bool critical=false,Spell spell=Spell::Fireball,ImpactTime when={},
              const Enemy* struck=nullptr){
  const bool ice=spell==Spell::IceShard,lightning=spell==Spell::LightningOrb;
  sound(ice?Cue::IceImpact:lightning?Cue::LightningImpact:Cue::FireballImpact,position);
  explosions.push_back({position,spellDefinition(spell).impactLife,spell});
  damageSpellArea(spell,position,amount,critical,ice?Cue::IceHit:lightning?Cue::LightningHit:Cue::FireballHit,when,struck);
 }
 #include "projectile_system.hpp"
 float incomingDamage(float amount,DamageType type,ImpactTime when={})const{
  // Resolve once on impact, including saved projectiles, charges and fixed-damage spells.
  const float mitigated=damageAfterArmor(amount,type==DamageType::Magic?magicDefense():defense(0,when));
  return difficultyRules(difficulty).damage(mitigated);
 }
 // Mark cells near fixed interactions once per crowd update or route.
 // The expansion includes every body and the full reach of any local
 // edge. Near a marked cell we always use the exact contact tests.
 struct SiteCells {
  static constexpr int Width=8,Side=(MapSize+Width-1)/Width;
  static_assert(Side<=32);
  std::array<std::uint32_t,Side> rows{};
  static int cell(float x){return std::clamp(int(x/Width),0,Side-1);}
  void include(V p,float r){
   const int x0=cell(p.x-r),x1=cell(p.x+r),y1=cell(p.y+r);
   const std::uint32_t columns=(~0u<<x0)&(~0u>>(31-x1));
   for(int y=cell(p.y-r);y<=y1;++y)rows[y]|=columns;
  }
  bool contains(V p)const{return (rows[cell(p.y)]&(1u<<cell(p.x)))!=0;}
 };
 SiteCells contactSites(float reach)const{
  SiteCells sites;
  if(inDesert())sites.include(DesertOasis,OasisRadius+reach);
  if(hasFountains())for(V f:fountains())sites.include(f,FountainRadius+reach);
  for(const auto& c:chests)if(c.location==location)sites.include(c.pos,ChestRadius+reach);
  for(int k=0;k<ShrineCount;k++)if(const auto* site=shrine(k))sites.include(site->pos,ShrineRadius+reach);
  return sites;
 }
 #include "enemy_ai.hpp"
 #include "boar_charge.hpp"
 #include "enemy_ability_system.hpp"
 #include "guardian_boulder.hpp"
 bool windClear(V p,float radius,bool solidHero)const{
  return (!solidHero||distance(p,player)>=radius+HeroBodyRadius)&&enemyPositionClear(p,radius,0);
 }
 float constrainEnemy(Enemy& e,const LocalGrid* obstacles=nullptr,const V* lastSafe=nullptr,const SiteCells* sites=nullptr,bool solidHero=false){
  const float radius=e.radius();
  V before=e.pos;
  auto fitBounds=[&]{
   e.pos.x=std::clamp(e.pos.x,MapWalkMin+radius,MapWalkMax-radius);
   e.pos.y=std::clamp(e.pos.y,MapWalkMin+radius,MapWalkMax-radius);
  };
  fitBounds();
  float correction=distance(before,e.pos);
  auto separate=[&](V center,float r){
   V delta=e.pos-center;const float clearance=radius+r+EnemySeparation;
   if(outsideCircleBounds(delta,clearance))return false;
   const float d=length(delta);
   if(d<clearance){
    correction=std::max(correction,clearance-d);
    e.pos=center+(d>.00001f?delta*(1/d):V{1,0})*clearance;
   }
   return false; // Continue with the remaining supports.
  };
  if(solidHero)separate(player,HeroBodyRadius);
  if(!sites||sites->contains(e.pos)){
   if(inDesert()&&desertWater(e.pos,radius)){V d=e.pos-DesertOasis;float n=length(d);float gap=OasisRadius+radius+EnemySeparation;correction=std::max(correction,gap-n);e.pos=DesertOasis+normalized(n>.0001f?d:V{1,0})*gap;}
   if(hasFountains())for(V f:fountains()){V d=e.pos-f;float n=length(d),gap=FountainRadius+radius+EnemySeparation;if(n<gap){correction=std::max(correction,gap-n);e.pos=f+normalized(n>.00001f?d:V{1,0})*gap;}}
   for(const auto& c:chests)if(c.location==location)separate(c.pos,ChestRadius);
   for(int k=0;k<ShrineCount;k++)if(const auto* s=shrine(k))separate(s->pos,ShrineRadius);
  }
  auto nearby=obstacles?obstacles->at(e.pos.x,e.pos.y):LocalGrid::Cursor{};
  const V start=e.pos;
  for(int i=nearby.next(0);i<int(props.size());i=nearby.next(i+1,e.pos.x!=start.x||e.pos.y!=start.y)){
   const auto& p=props[i];
   if(p.type==RidgeRefuge&&inRidge())continue;
   if(!outsideCircleBounds(e.pos-p.pos,radius+propCollisionReach(p)+EnemySeparation))anyPropContact(p,separate);
  }
  if(inRidge()){
   correction=std::max(correction,ridge::separateRefuge(e.pos,radius));
   correction=std::max(correction,ridge::separateBridgePosts(e.pos,radius));
  }
  // Projecting off scenery can put a foot just beyond the field. Even a
  // subpixel overrun would make the next load relocate the whole body.
  if(correction>0)fitBounds();
  // The separation margin is for moving contacts. Do not shift a legal
  // resting pose on the first frame after landing or loading a save.
  if(correction>0&&lastSafe&&before.x==lastSafe->x&&before.y==lastSafe->y&&
     windClear(before,radius,solidHero)){
   e.pos=before;return 0;
  }
  if((correction>0||!obstacles)&&blockedGround(e.pos,radius)){
   // A pier can push the body into water. The pre-correction point may
   // already overlap that pier, so restore the position BEFORE the move.
   if(lastSafe&&windClear(*lastSafe,radius,solidHero))e.pos=*lastSafe;
   else repairFooting(e.pos,[&](V at){return enemyPositionClear(at,radius);});
   correction=std::max(correction,distance(before,e.pos));
  }
  return correction;
 }
 void moveEnemies(float dt,const std::vector<V>& desired,const V* heroBefore=nullptr,bool wasRolling=false,float rollElapsed=0,CombatStep* combat=nullptr,
                  StrideStart* starts=nullptr,V seenStride={},bool solidHero=false){
  // Short steps stop fast enemies passing through one another between frames.
  const int steps=enemyMoveSteps(dt);
  const float step=dt/steps;
  const V heroFrom=heroBefore?*heroBefore:player,heroEnd=player;
  if(enemies.empty())return;
  float reach=.004f;
  int charges=0;
  for(const auto& e:enemies)if(e.alive){
   reach=std::max(reach,e.radius()+.004f);
   if(e.boarRush>0||e.boarWindup>0)++charges;
  }
  std::vector<RushSweep> rushes;
  const float damping=std::exp(-10.f*step);
  SceneryIndex::Scope field(sceneryIndex,props);
  const SiteCells sites=contactSites(reach);
  // Scratch belongs to the calling thread, never to a game or save file.
  // The separation loop rebuilds the grid before the first lookup.
  struct MovementBuffers {
   LocalGrid grid;
   std::vector<V> positions;
   std::vector<unsigned char> flags;
  };
  static thread_local MovementBuffers buffers;
  auto& crowd=buffers.grid;
  const auto* obstacles=reach<=SceneryIndex::StepPadding?&sceneryIndex.steps:
                        reach<=SceneryIndex::Padding?&sceneryIndex.cells:nullptr;
  auto& substepStart=buffers.positions;
  auto& recheck=buffers.flags;
  substepStart.resize(enemies.size());
  recheck.assign(enemies.size(),0);
  for(int sub=0;sub<steps;sub++){
   const V from=heroFrom+(heroEnd-heroFrom)*(float(sub)/steps);
   const V to=heroFrom+(heroEnd-heroFrom)*(float(sub+1)/steps);
   if(charges>1)prepareRushSweeps(rushes,step,from,to,wasRolling,rollElapsed+sub*step,combat,sub*step,starts);
   size_t nextRush=0;
   for(size_t i=0;i<enemies.size();i++){
    auto& e=enemies[i];if(!e.alive)continue;
    const V beforeStep=substepStart[i]=e.pos;
    // Tiny residuals otherwise persist as subnormals for the rest of the map.
    e.recoil=e.recoil*damping;
    if(std::abs(e.recoil.x)<1.e-15f)e.recoil.x=0;
    if(std::abs(e.recoil.y)<1.e-15f)e.recoil.y=0;
    if(e.owlOverhead())continue;
    const bool charging=e.chargeBusy();
    if(charging){
     const float stop=nextRush<rushes.size()&&rushes[nextRush].body==&e?rushes[nextRush++].obstacle:-1;
     if(!starts||!starts[i].committedAtEnd)advanceCharge(e,step,from,to,wasRolling,rollElapsed+sub*step,combat,sub*step,stop,seenStride);
    }
    if(!charging||(starts&&starts[i].windDriven)){
     const V delta=terrain_height::step(location,e.pos,(desired[i]+e.recoil)*step);
     if(delta.x!=0||delta.y!=0){
      const V stride=delta+e.strideRemainder;
      e.pos=beforeStep+stride;
      e.strideRemainder=stride-(e.pos-beforeStep);
     }
    }
    const bool stopAtBank=starts&&starts[i].stopAtBank;
    // Keep a couple of coordinate rounding units on the dry side.
    // Otherwise a subsequent tangential step can touch water at just
    // one rounded midpoint and spuriously slide along one axis.
    const float footing=e.radius()+.00002f;
    if(groundStepBlocked(beforeStep,e.pos,e.radius())||
       (stopAtBank&&blockedGround(e.pos,footing))){
     e.strideRemainder={};
     const V attempted=e.pos;
     e.pos=beforeStep;
     // An airborne actor can touch down somewhere a ground body cannot fit.
     if(blockedGround(beforeStep,e.radius()))repairFooting(e.pos,[&](V at){return enemyPositionClear(at,e.radius());});
     else if(stopAtBank){
      starts[i].reachedBank=true;
      // Finish the dry part of a bite or recovery step, including
      // its fractional carry. A sideways slide here would send the
      // attacker around the bank even though it is already in reach.
      const V stride=attempted-beforeStep;
      float a=0,b=1;
      const float span=length(stride);
      while(span*(b-a)>.000005f){
       const float t=(a+b)*.5f;
       const V at=beforeStep+stride*t;
       if(blockedGround(at,footing)||groundStepBlocked(beforeStep,at,e.radius()))b=t;
       else{a=t;e.pos=at;}
      }
      if(span*a<ImpactEdge)e.pos=beforeStep;
     }
     else if(!charging&&!e.plantedAttack()&&length(desired[i])>0){
      // Keep the legal component of a step skimming a bank or a bridge lip.
      // A substep may touch a corner between two samples of the planned leg.
      V x{attempted.x,beforeStep.y},y{beforeStep.x,attempted.y};
      if(std::abs(attempted.y-beforeStep.y)>std::abs(attempted.x-beforeStep.x))std::swap(x,y);
      if(!groundStepBlocked(beforeStep,x,e.radius()))e.pos=x;
      else if(!groundStepBlocked(beforeStep,y,e.radius()))e.pos=y;
     }
    }
    recheck[i]=constrainEnemy(e,obstacles,&beforeStep,&sites,solidHero)>0;
   }
   // Resolve the whole crowd, including stationary/winding-up enemies. Recheck
   // scenery on each pass so another monster cannot push a body into a tree.
   constexpr int fullPasses=24,settlePasses=8;
   // Rolling one body back can create a new contact with a neighbour
   // already checked. A chain may run backwards through the whole pack.
   const int maxPasses=fullPasses+std::max(settlePasses,int(enemies.size())+1);
   for(int pass=0;pass<maxPasses;pass++){
    // At a pinch the extra breathing room may not fit. Once settling,
    // keep legal contacts in place instead of repeatedly pushing a
    // restored pair back together to recover the optional .002 margin.
    const bool settling=pass>=fullPasses;
    bool restored=false;
    float overlap=0;
    bool stale=false;
    crowd.clear();
    for(int j=int(enemies.size())-1;j>=0;--j){
     const auto& b=enemies[j];
     if(b.alive&&!b.owlOverhead())crowd.insert(j,b.pos.x,b.pos.y,b.radius()+reach);
    }
    for(int i=0;i<int(enemies.size());i++){
     auto& a=enemies[i];if(!a.alive||a.owlOverhead())continue;
     const V from=a.pos;
     auto nearby=crowd.at(from.x,from.y);
     // A change of cell for the query affects this row only. A change
     // to a later body can affect every subsequent row of the pass.
     auto next=[&](int first){
      return nearby.next(first,stale||!LocalGrid::sameCell(from.x,from.y,a.pos.x,a.pos.y));
     };
     for(int j=next(i+1);j<int(enemies.size());j=next(j+1)){
      auto& b=enemies[j];if(!b.alive||b.owlOverhead())continue;
      V delta=a.pos-b.pos;float clearance=a.radius()+b.radius()+(settling?0.f:EnemySeparation);
      if(outsideCircleBounds(delta,clearance))continue;
      float d=length(delta);
      if(d>=clearance)continue;
      recheck[i]=recheck[j]=1;
      const V old=b.pos;
      // Stable fallback also separates creatures spawned at identical positions.
      float angle=float(hash(std::min(a.id,b.id),std::max(a.id,b.id))%6283)*.001f;
      V normal=d>.00001f?delta*(1/d):V{std::cos(angle),std::sin(angle)};
      if(d<=.00001f&&a.id>b.id)normal=normal*-1;
      // Creatures closing on the same hero press past each other. A planted
      // attacker yields less, and that contact must not inject repeated recoil.
      const bool pressing=a.behavior==EnemyBehavior::Chase&&b.behavior==EnemyBehavior::Chase&&
                          !a.chargeBusy()&&!b.chargeBusy();
      // Opposite static obstacles can undo the separation on every
      // pass. Reject only that pair's blocked substep, leaving passes
      // for neighbours. Never restore an already overlapping spawn.
      if(settling&&distance(substepStart[i],substepStart[j])>=clearance){
       overlap=std::max(overlap,clearance-d);
       // Penetration may be microscopic even if the rollback is a full
       // lunge step. Always recheck earlier pairs from their new positions.
       a.pos=substepStart[i];b.pos=substepStart[j];restored=stale=true;continue;
      }
      float invA=(pressing&&a.plantedAttack()?.18f:1.f)/(a.radius()*a.radius());
      float invB=(pressing&&b.plantedAttack()?.18f:1.f)/(b.radius()*b.radius());
      float shareA=invA/(invA+invB),shareB=1-shareA,depth=clearance-d;
      overlap=std::max(overlap,depth);
      // The bank can stop either body. Give the other body the remaining
      // displacement rather than pushing a stationary creature off the map.
      const V nextA=a.pos+normal*(depth*shareA),nextB=b.pos-normal*(depth*shareB);
      // If both spots are pinned against opposite banks or posts, a
      // purely radial correction can be illegal on both sides. A tangent
      // still preserves the whole normal separation. Try short slides
      // only for that constrained pair, before the next crowd pass.
      auto separatePinned=[&]{
       const V tangent{-normal.y,normal.x};
       for(float slope:{.5f,-.5f,1.f,-1.f,2.f,-2.f}){
        const V push=normal*depth+tangent*std::clamp(slope*depth,-.05f,.05f);
        const V slideA=a.pos+push*shareA,slideB=b.pos-push*shareB;
        if(!blockedGround(slideA,a.radius())&&!blockedGround(slideB,b.radius())){
         a.pos=slideA;b.pos=slideB;return;
        }
        if(!blockedGround(a.pos+push,a.radius())){a.pos=a.pos+push;return;}
        if(!blockedGround(b.pos-push,b.radius())){b.pos=b.pos-push;return;}
       }
      };
      if(blockedGround(nextA,a.radius())){
       const V full=b.pos-normal*depth;
       if(!blockedGround(full,b.radius()))b.pos=full;else separatePinned();
      }else if(blockedGround(nextB,b.radius())){
       const V full=a.pos+normal*depth;
       if(!blockedGround(full,a.radius()))a.pos=full;else separatePinned();
      }else{a.pos=nextA;b.pos=nextB;}
      if(!stale&&!LocalGrid::sameBounds(old.x,old.y,b.pos.x,b.pos.y,b.radius()+reach))stale=true;
      V relative=desired[i]+a.recoil-desired[j]-b.recoil;
      float closing=relative.x*normal.x+relative.y*normal.y;
      if(!pressing&&closing<-.05f){
       const float impulse=-closing*1.18f;
       a.recoil=a.recoil+normal*(impulse*shareA);
       b.recoil=b.recoil-normal*(impulse*shareB);
       for(Enemy* e:{&a,&b}){float speed=length(e->recoil);if(speed>4)e->recoil=e->recoil*(4/speed);}
      }
     }
    }
    for(size_t i=0;i<enemies.size();i++){
     auto& e=enemies[i];
     // Scenery is fixed during the substep. Only bodies nudged by the
     // crowd or still settling against scenery need another sweep.
     if(!e.alive||e.owlOverhead()||!recheck[i])continue;
     const V before=e.pos;
     const float correction=constrainEnemy(e,obstacles,&substepStart[i],&sites,solidHero);
     recheck[i]=correction>0;
     if(settling&&correction>0&&windClear(before,e.radius(),solidHero)){
      e.pos=before;continue;
     }
     overlap=std::max(overlap,correction);
     // Solving the last trunk can leave a foot inside the first one.
     if(settling&&correction>.0001f&&!windClear(e.pos,e.radius(),solidHero)&&
        windClear(substepStart[i],e.radius(),solidHero)){
      e.pos=substepStart[i];restored=true;
     }
    }
    if(!restored&&(overlap<.0001f||pass+1>=fullPasses+settlePasses))break;
   }
  }
 }
 // Let the renderer see the first frame of an impact, even if the rest
 // of the simulation advances again after contact in this same update.
 void advanceFrameEffects(float dt){
  advanceHeroHitReaction(dt);
  auto age=[](auto& list,float seconds){
   for(auto& effect:list)effect.life-=seconds;
   list.erase(std::remove_if(list.begin(),list.end(),[](const auto& effect){return effect.life<=0;}),list.end());
  };
  age(pierceFlashes,dt);age(effects,dt);age(combatImpacts,dt);age(duneDust,dt);
  age(talonImpacts,dt);age(explosions,dt);age(boulderImpacts,dt*(BoulderImpactClock/guardian_break::Duration));
 }
 void beginWindup(Enemy& e){
  e.detour.turns.clear();
  const V toHero=player-e.pos;
  if(e.type==BellKeeper){
   // The isometric camera projects world X - Y onto horizontal screen space.
   // Choose once so a dodge across the boss cannot swap hands mid-swing.
   const float across=toHero.x-toHero.y;
   if(std::abs(across)>.0001f)e.keeperPunchSide=across<0.f?KeeperLeftHand:KeeperRightHand;
   e.keeperPunchArc=keeperTargetLiftArc(toHero,e.keeperPunchSide);
   e.keeperPunchAim=toHero;
   e.keeperStepPhase=e.animation.phase;
   e.keeperStepWeight=e.animation.moveBlend;
  }
  faceEnemyTowards(e,toHero);e.attack=enemyInfo(e.type).cooldown;e.windup=meleeWindup(e.type);
  if(e.type==VolcanoBossType)e.varkhorPunch={player,toHero.x-toHero.y<-.08f?4:5};
 }
 void advanceAttackHold(float dt){
  // Keep the hold meter, release and queued tap on the same simulation
  // frame when float additions fall a few microseconds short of a mark.
  auto snapHold=[dt](float elapsed,float mark){
   return dt>0&&elapsed<mark&&mark-elapsed<=.00001f?mark:elapsed;
  };
  if(bowDrawing){
   if(!canReleaseBow())cancelBow();
   else{
    const bool nocking=bowDrawTime<0;
    const float limit=bowReleaseQueued?BowMinDrawTime:BowDrawDuration;
    bowDrawTime=std::min(limit,snapHold(bowDrawTime+dt,limit));
    if(nocking){
     bowDrawTime=snapHold(bowDrawTime,0);
     if(bowDrawTime>=0)sound(Cue::BowDraw,player);
    }
    bowDrawTime=snapHold(bowDrawTime,BowMinDrawTime);
    bowDrawTime=snapHold(bowDrawTime,PowerHoldTime);
   }
  }
  if(holdingMelee()&&canHoldAttack())heldAttackTime=std::min(PowerHoldTime,snapHold(heldAttackTime+dt,PowerHoldTime));
  else cancelMeleeHold();
 }
 // attackPressed is a single press event, never a held button.
 enum class HoldTiming { Simulation, Sampled };
 void update(float dt,V input,bool attackPressed,bool running=false,HoldTiming hold=HoldTiming::Simulation){
  advanceEnemyDeaths(dt);
  if(allocationRequired||storyBlocked())return;
  SceneryIndex::Scope field(sceneryIndex,props,!inTower()&&!dead());
  const float frame=std::clamp(dt,0.f,.05f);
  float remaining=frame;
  advanceFrameEffects(remaining);
  int approaches=0;
  do{
   const float step=combatWindow(remaining,input,running,approaches);
   updateStep(step,input,attackPressed,running,hold);
   remaining-=step;
   attackPressed=false;
  }while(remaining>0&&!allocationRequired&&!storyBlocked()&&!dead());
  // Only a player input starts the shared projectile spell cooldown.
  // Charge it once for the simulated part of this frame. Rounding each
  // extra movement slice around cover can otherwise reject the next cast.
  tickActionTimer(spellCd,frame-remaining);
 }
 void updateStep(float dt,V input,bool attackPressed,bool running,HoldTiming hold){
  time+=dt;
  auto combat=beginCombatStep();
  const MeleeStep melee{swing,dt,player,animation,&combat};
  auto tick=[dt](float& v){v=std::max(0.f,v-dt);};
  auto cooldown=[dt](float& left){tickActionTimer(left,dt);};
  cooldown(attackCd);cooldown(potionCd);cooldown(rollCd);
  cooldown(strongCutCd);cooldown(piercingArrowCd);cooldown(healingCd);
  for(float& cd:weaponSkillCds)cooldown(cd);
  tick(hurt);tick(messageTime);tick(bowReleaseTime);tick(healingPulse);
  for(auto& chest:chests)if(chest.lidTimeLeft>0)tick(chest.lidTimeLeft);
  if(const int field=regionIndex(location);field>=0)for(auto& kind:shrines)tick(kind[field].pulseLeft);
  advanceShieldGuard(dt);
  if(inDesert())for(auto& drain:fountainDrain)tick(drain);
  if(inVolcano())for(auto& drain:volcanoFountainDrain)tick(drain);
  if(inMarsh())for(auto& drain:marshFountainDrain)tick(drain);
  if(inRidge())advanceSolarIce(dt);
  if(dead()){rain={};cancelEnemyAttacks();clearSandPrison();cancelBow();animation.moving=false;animation.stopSprint();rollRemaining=0;closeCorpse();return;}
  // Escape, a stun or a change of weapon can still interrupt a hold
  // whose elapsed time was already accounted for at the input boundary.
  advanceAttackHold(hold==HoldTiming::Simulation?dt:0);
  const bool wasRolling=rolling(),wasKnockedBack=knockedBack();const float rollElapsed=RollDuration-rollRemaining;
  const V before=player;
  combat.travelFrom=travelRemainder;
  // Both timers must describe the start of the slice when applying the impulse.
  const float boundTime=immobilizedTime();
  const float knockTime=updateHeroKnockback(dt);
  float walkTime=std::max(0.f,dt-std::max(boundTime,knockTime));
  cooldown(sandPrisonRemaining);
  cooldown(marshRootsRemaining);
  // The roots still retract visually after their hold ends.
  if(dt>0&&rootBound()&&marshRootsRemaining<=MarshRootsFade+.00005f)marshRootsRemaining=MarshRootsFade;
  if(marshRootsRemaining<=0)clearMarshRoots();
  // Compose the wind with the intended displacement before collision. Even
  // a roll cannot pass through the bird between two simulation samples.
  const Enemy* gust=nullptr;
  if(inRidge()||developerSession)for(auto& owl:enemies)if(owl.alive&&owl.type==CopperOwl){
   if(owl.owlFlight==ridge::Flight::Watch&&owl.owlGustCd<=ContactEpsilon&&owl.owlStormCd>ContactEpsilon&&
      canFanWings(owl,before))beginOwlFlight(owl,before);
   if(owl.owlFlight==ridge::Flight::Gust&&owlFlightLane(owl.pos,player)&&
      (!gust||distance(owl.pos,player)<distance(gust->pos,player)))gust=&owl;
  }
  if(gust&&knockTime>0)stopAtWindContact(before);
  auto windStep=[&](V stride,float seconds){
   if(!gust||seconds<=0){move(stride);return;}
   const V start=player,radial=player-gust->pos;
   const float d=length(radial);
   move(owlWindStep(stride,d>.0001f?radial*(1.f/d):V{1,0},d,seconds));
   stopAtWindContact(start);
  };
  if(wasRolling){
   float stepTime=std::min(dt,rollRemaining);walkTime-=stepTime;
   // Prediction and execution share the same short collision steps.
   windStep(rollDirection*(stepTime*RollSpeed),stepTime);
   rollRemaining=std::max(0.f,rollRemaining-stepTime);if(rollRemaining<.00001f)rollRemaining=0;
  }
  const bool canSprint=canSprintNow();
  const bool sprinting=running&&canSprint;
  float endSpeed=0;
  const float travel=walkDistance(dt,std::max(0.f,walkTime),canSprint,running,&endSpeed);
  for(const auto& gift:ShrineTypes){
   auto& remaining=this->*gift.timer;
   remaining=effectTimeLeft(remaining-dt);
  }
  const V walkDirection=normalized(input);
  windStep(walkDirection*travel,std::max(0.f,dt-(wasRolling?std::min(dt,RollDuration-rollElapsed):0.f)));
  combat.travelTo=travelRemainder;
  // At the end of a stride the ranged attacker can observe the pace,
  // but must not extrapolate a knockback, dodge or a stationary hero.
  // An axis may be blocked while the other slides along the bank.
  // Project the covered distance, including the carried rounding error,
  // at the final pace. Keys held into the wall do not move the aim.
  V seenStride{};
  if(!wasRolling&&!wasKnockedBack&&walkTime>0&&travel>.00001f&&(player.x!=before.x||player.y!=before.y)){
   const V stride=(player-before)+(combat.travelTo-combat.travelFrom);
   seenStride=stride*(endSpeed/travel);
  }
  combat.targets={dt,player,nullptr,player-before};
  if(openedCorpse>=0&&!corpseReachable(openedCorpse))closeCorpse();
  if(openedChest>=0&&!chestReachable(openedChest))openedChest=-1;
  const float previousGaitPhase=animation.phase;
  if(wasKnockedBack){float stow=animation.swordStow;animation.stopSprint();animation.advance(0,0,dt);animation.swordStow=stow;}
  else if(wasRolling){animation.stopSprint();animation.face(rollDirection.x,rollDirection.y);animation.advance(0,0,dt);animation.swordStow=1;}
  else {
   // Resolve combat aim before smoothing; locomotion still advances the gait.
   const bool aiming=combatFacingActive();
   const bool drawingWeapon=holdingMelee()&&!equipment[0].empty();
   const float previousStow=animation.swordStow;
   if(bowDrawing||bowReleaseTime>0)animation.face(bowAim.x,bowAim.y);
   V gait=player-before;
   // Sprint acceleration follows the distance actually covered along a
   // support, including the sub-pixel portion of a very short step.
   if(sprinting&&(combat.travelTo.x!=0||combat.travelTo.y!=0))gait=gait+(combat.travelTo-combat.travelFrom);
   animation.advance(gait.x,gait.y,dt,sprinting,!aiming,swing<=0&&!holdingMelee());
   if(swing>0)alignThrust(animation,swing,dt);
   if(drawingWeapon)animation.swordStow=sword_stow::advance(previousStow,false,dt*2);
  }
  if(!wasRolling&&!wasKnockedBack){
   stepDistance+=surfaceDistance(player,before);
   // Two contacts per gait cycle, shared with the visible foot animation.
   // Distance-only timing previously played extra steps between contacts.
   if(animation.moving&&(animation.phase<previousGaitPhase||int(animation.phase*2)>int(previousGaitPhase*2))){stepDistance=0;sound(Cue::Step,player);}
  }
  if(mana<maxMana()){
   manaRegenTime+=dt;
   if(manaRegenTime+.000001>=ManaRegenInterval){
    mana=std::min(float(maxMana()),mana+1);
    manaRegenTime=mana>=maxMana()?0.:std::max(0.,manaRegenTime-ManaRegenInterval);
   }
  }else manaRegenTime=0;
  // Locomotion and the shield use the state at the start of this slice.
  // The strike checks below need the clock at the end of the same slice.
  if(heroImmobilized()||rolling()||knockedBack()||guarding()||bowDrawing||holdingMelee()||dead()||inTower())spellGesture=0;
  else tickActionTimer(spellGesture,dt);
  tickActionTimer(swing,dt*powerAttackRate(activePowerMelee()));
  const float blade=melee.previous>0&&!wasRolling&&!wasKnockedBack?pendingStrikeReach(melee):0.f;
  const bool flying=!cinders.empty()||!venomGlobs.empty()||!shardBolts.empty();
  const bool followStride=flying||sweepAfterStride(dt,blade);
  if(!followStride)advanceAdvancedMagic(dt,&combat);
  if(inTower())return; // The forest remains intact but does not simulate in the tower.
  // The swing clock already advanced. Resolve contacts crossed in this
  // frame even when rain just earned a level, then pause before new input.
  auto strike=[&](){if(blade>0){updateTimedWeaponAttack(melee);updatePowerMelee(melee);}};
  if(!followStride)strike();
  if(attackPressed&&!allocationRequired&&!wasRolling&&!wasKnockedBack)attack();
  if(allocationRequired){
   if(followStride)advanceAdvancedMagic(dt,&combat);
   return;
  }
  auto playerShots=[&](){
   updateProjectiles(dt,&combat,[&](){
    if(followStride){advanceAdvancedMagic(dt,&combat);if(!dead())strike();}
   });
   // A queued tap leaves the bow at the end of this interval.
   if(!allocationRequired&&bowReleaseQueued&&bowDrawTime>=BowMinDrawTime)shootBow(false);
  };
  auto incoming=[&](){
   updateBoulders(dt,before,wasRolling,rollElapsed,&combat);
   updateVolcanoAttacks(dt,before,wasRolling,rollElapsed,&combat);
   updateVenomGlobs(dt,before,wasRolling,rollElapsed,&combat);
  };
  if(!followStride){
   playerShots();
   if(allocationRequired)return;
   incoming();
  }
  // Start every stride with fresh values, keeping just the allocation.
  struct StrideBuffers {
   std::vector<V> velocities;
   std::vector<StrideStart> origins;
  };
  static thread_local StrideBuffers stride;
  auto& desired=stride.velocities;
  auto& starts=stride.origins;
  desired.assign(enemies.size(),V{});
  starts.clear();starts.reserve(enemies.size());
  // A windup ends at a combatWindow boundary. Let the whole group finish
  // that stride before an arrow or spell interrupts a committed attack.
  enum class Release { Melee, Cinder, Boulder, Eruption, Prison, Flight };
  struct Landing {size_t index;float elapsed,reach;Release release=Release::Melee;};
  std::vector<Landing> landings;
  auto strikeHero=[&](const Enemy& e,float impactTime,float contactReach){
   sound(enemyAttackCue(e.type),e.pos);
   const V at=before+(player-before)*(impactTime/dt);
   const V away=at-e.pos;
   // Use the same contact tolerance as other attacks when the last
   // fraction of a retreat ends exactly at the edge of the blow.
   if(dead()||length(away)>contactReach+ImpactEdge||!clearEnemySegment(e.pos,at,0)||!clearStrikeLane(e,e.pos,at))return;
   if(wasRolling&&canEvadeAt({&combat,impactTime})&&rollProtects(rollElapsed+impactTime)){
    sound(Cue::Dodge,at);effects.push_back({at,"UNIK",.65f,3});
   }else{
    enemyContact(&combat,{impactTime,float(e.damage()),at,.2f,length(away)>.001f?away:facing*-1,e.attackType(),enemyAttackSource(e.type)});
   }
  };
  for(size_t i=0;i<enemies.size();i++){
   auto& e=enemies[i];starts.push_back({e.pos});
   const bool finishingStrike=e.strike>0;
   const bool recovering=e.attack>ContactEpsilon||e.strike>ContactEpsilon;
   if(e.alive&&e.type==CopperOwl&&e.owlFlight==ridge::Flight::Watch)beginOwlFlight(e,before);
   else tick(e.flash);
   tickActionTimer(e.attack,dt);cooldown(e.strike);
   if(!e.alive){e.animation.moving=false;continue;}
   const float d=distance(player,e.pos);
   if(marshEnemy(e.type)&&!e.animation.facingInitialized){
    // Start a first patrol or chase from the bearing already visible at rest.
    const float yaw=int(e.animation.direction)*AnimationPi/4;
    e.animation.facingAngle=e.animation.targetAngle=std::atan2(std::sin(yaw)*ActorGroundSquash,std::cos(yaw));
    e.animation.facingInitialized=true;
   }
   if(e.type==CopperOwl&&!e.animation.facingInitialized){
    e.animation.facingAngle=e.animation.targetAngle=int(e.animation.direction)*AnimationPi/4;
    e.animation.facingInitialized=true;
   }
   const bool castingSand=e.sandCastPulse>0;
   cooldown(e.sandCastPulse);
   if(e.type==CopperOwl){
    // Keep the original flight clock for the arrow's vertical sweep.
    // Ground targets can finish their own strides in the same interval.
    if(followStride&&e.owlFlight!=ridge::Flight::Watch){
     const bool banking=e.owlFlight==ridge::Flight::Rise||e.owlFlight==ridge::Flight::Above;
     if(!banking||owlBankStep(e,player,dt,player-before).engaged){
      starts.back().flightPending=e.owlOverhead();
      landings.push_back({i,dt,0,Release::Flight});
      continue;
     }
    }
    if(!updateRidgeOwl(e,dt,wasRolling,rollElapsed,player-before,wasKnockedBack,&combat,walkDirection*endSpeed,followStride?&starts.back():nullptr))desired[i]=patrolVelocity(e,dt);
    continue;
   }
   // A patrol walking away must finish this stride before the hero
   // can enter sight. Comparing the new hero with the old feet alone
   // would make it turn around too early.
   const bool visible=canSeePlayer(e)&&!hiddenAlongTurn(e,before,dt)&&
     !(dt>0&&e.patrolGoalActive&&e.behavior!=EnemyBehavior::Chase&&
     distance(e.pos,before)>=sightRadius(e)&&
     distance(e.pos+terrain_height::step(location,e.pos,patrolCourse(e,dt)*dt),player)>=sightRadius(e));
   // The old enemy position and new player position can be outside
   // sight while both ends of the pursuit step are still in range.
   starts.back().sightAfterMove=d>=EnemySightRange&&dt>0&&d<=EnemySightRange+enemySpeed(e.type)*dt+.0001f&&
      !e.plantedAttack()&&!e.chargeBusy()&&(e.behavior==EnemyBehavior::Chase||canSeePlayer(e,before));
   const bool ranged=usesCinders(e);
   const bool large=largeMeleeBoss(e.type);
   const float reach=enemyInfo(e.type).attackReach;
   const float attackRange=normalAttackRange(e);
   const bool inPosition=visible&&(d<attackRange||blockedMeleeApproach(e,d,attackRange))&&
                         clearStrikeLane(e,e.pos,player);
   // Avoid starting the same impossible chase every frame at a narrow gap.
   // A moving target, an open approach or an attack in range ends the wait.
   // While the hero moves, a failed search is useful for a short distance.
   // A narrow lane can open even in the last few centimetres. A pending
   // progress check (including a saved one) gets one final attempt at rest.
   const bool stopped=before.x==player.x&&before.y==player.y;
   if(e.detour.unreachable&&(distance(player,e.detour.target)>(stopped?.003f:RouteRetry)||inPosition||
      (visible&&((stopped&&e.detour.progressTime>0)||clearEnemySegment(e.pos,player,e.radius())))))e.detour={};
   const bool tracking=visible&&!e.detour.unreachable;
   if(tracking){
    rememberPursuitTarget(e,player);
   }else if(!visible&&!e.detour.unreachable&&(!e.patrolGoalActive||e.behavior!=EnemyBehavior::Chase)&&
            (before.x!=player.x||before.y!=player.y)&&canSeePlayer(e,before)){
    // The hero stepped behind cover before this patrol got its first
    // update. Remember only the visible feet. Attacks still need sight now.
    rememberPursuitTarget(e,before);
   }else if(e.behavior==EnemyBehavior::Chase){
    tick(e.patrolWait);
    followBridgeTrail(e);
   }
   if(visible&&prisonDue(e,dt)){
    const float at=std::clamp(dt+float(e.sandPrisonCd-SandPrisonInterval),0.f,dt);
    // The Dune still owns the approach up to this instant. Apply the
    // hold after that stride, alongside other releases at its endpoint.
    landings.push_back({i,at,0,Release::Prison});
   }
   const bool regainingFooting=e.boulderRecovery>0||e.boarRecovery>0;
   if(followStride&&e.boulderWindup>0&&e.boulderWindup<=dt+.00001f){
    landings.push_back({i,e.boulderWindup,0,Release::Boulder});
    continue;
   }
   const float previousRange=visible?distance(e.pos,before):d;
   const float standOff=pursuitSpacing(e);
   // Settling at the preferred gap isn't a failed path. A residual
   // fraction of a world coordinate must not start a detour timer.
   const bool beyondGap=d>standOff+ImpactEdge;
   // Reaching a valid attack position completes the approach. After a
   // dodge, measure a fresh pursuit before deciding the group is stuck.
   if(inPosition)e.detour.progressTime=0;
   if(inPosition&&!beyondGap)e.patrolBlocked=0;
   // The last part of the cooldown still belongs to the pursuit. A
   // retreating hero can be within reach but outside the holding gap.
   const bool stepIn=inPosition&&d<attackRange&&beyondGap&&dt>0&&
                      recovering&&e.attack<=0&&!finishingStrike&&!e.plantedAttack()&&!e.chargeBusy();
   if(visible&&(!inPosition||stepIn)&&finishApproach(e,dt,recovering,previousRange)){
    starts.back().aimAfterMove=true;
   }else{
    if(updateGuardianThrow(e,dt,visible,d))continue;
    const bool waitingToRush=recovering||e.boarChargeCd>ContactEpsilon;
    const bool charging=e.chargeBusy();
    if(prepareCharge(e,dt,visible,d,seenStride)){
     starts.back().committedAtEnd=!charging&&(waitingToRush||previousRange>=EnemySightRange);
     continue;
    }
    bool eruption=false;
    if(prepareEruption(e,dt,visible,followStride?&eruption:nullptr)){
     if(eruption)landings.push_back({i,dt,0,Release::Eruption});
     continue;
    }
   }
   const bool casting=e.abilityBusy();
   if(prepareEnemyAbility(e,dt,visible,d,{before,recovering,boundTime>0,!inPosition||stepIn,followStride,seenStride},starts.back()))continue;
   // A follow-up may start at the recovery boundary. The elapsed slice
   // belongs to recovery even if the hero stepped into reach during it.
   const bool feetPlanted=finishingStrike||casting||regainingFooting;
   if(feetPlanted&&(!inPosition||e.attack>0))continue;
   // The wisp's beam has a fixed reach. A melee swing's extra margin
   // would hit a hero who stepped outside the spell during its warning.
   const float contactReach=e.type==MarshLeech?marsh_leech::BiteContact:(e.type==BellKeeper||e.type==MarshLight)?reach:
                            large?LargeBossMeleeReach:reach+.35f;
   if(e.type==BellKeeper&&e.windup>0.f){
    const V delta=player-e.pos;
    e.keeperPunchAim=normalized(delta)*std::min(length(delta),contactReach);
   }
   if(e.type==VolcanoBossType){
    if(e.windup>0){
     const V toHero=player-e.pos;
     if(!e.varkhorPunch.arm)e.varkhorPunch.arm=toHero.x-toHero.y<-.08f?4:5;
     e.varkhorPunch.target=player;
     faceEnemyTowards(e,toHero);
    }else if(e.strike<=0)e.varkhorPunch={};
   }
   if(e.windup>0){
    const float impactTime=std::min(e.windup,dt);
    const auto lunge=meleeLunge(e.type);
    if(lunge.duration>0&&visible){
     desired[i]=lungeVelocity(e,player,dt,player-before);
     starts.back().stopAtBank=inMarsh();
    }
    e.windup-=dt;
    // Sliding along a curved bank can shift the start of a melee
    // windup by a few tens of microseconds. Resolve that tie before
    // accepting the next frame's dodge. Keep shot release times exact.
    constexpr float meleeBoundary=.00005f;
    if(dt>0&&e.windup<=(ranged?ContactEpsilon:meleeBoundary)){
     e.windup=0;
     e.strike=meleeRecovery(e.type)-(dt-impactTime);
     if(ranged){
      if(visible){
       if(followStride)landings.push_back({i,impactTime,0,Release::Cinder});
       else launchCinder(e,seenStride);
      }
     }else if(followStride||lunge.duration>0)landings.push_back({i,impactTime,contactReach});
     else strikeHero(e,impactTime,contactReach);
    }
    continue;
   }
   if(e.strike>0||(castingSand&&!inPosition))continue;
   // A lake can take the pursuer far away even if the hero stays put.
   // Abandon the search when the hero leaves the area of the last sighting.
   const bool searching=!tracking&&e.behavior==EnemyBehavior::Chase&&e.patrolGoalActive&&e.patrolWait>0&&
                        distance(player,e.patrolGoal)<EnemySightRange+1.5f&&distance(e.pos,e.patrolGoal)>searchGap(e)+.03f;
   if(tracking||searching){
    const bool closing=inPosition&&!feetPlanted&&d<attackRange&&previousRange>=attackRange;
    if(inPosition&&!closing&&!stepIn&&e.attack<=0)beginWindup(e);
    else if(!e.detour.unreachable&&!castingSand&&(!inPosition||closing||beyondGap)){
     desired[i]=pursuitVelocity(e,dt,attackRange,visible,player-before,inPosition&&!closing?standOff:0.f);
     // A pursuer can step in during recovery. Stop at the same spacing
     // even if the remaining gap is shorter than one full stride.
     if(inPosition&&!closing&&length(desired[i])*dt>d-standOff){
      // The holding distance is planar. Convert the final step to
      // surface distance once, before moveEnemies applies the slope.
      const V axis=normalized(desired[i]);
      const float left=surfaceDistance(e.pos,e.pos+axis*(d-standOff));
      if(length(desired[i])*dt>left)desired[i]=axis*(left/dt);
     }
     starts.back().stopAtBank=inMarsh()&&inPosition&&!closing;
     // The last sidestep can clear the attack lane while both actors
     // remain in range. Recheck at the end of that stride, before a
     // long frame can postpone the windup.
     starts.back().checkArrival=visible&&e.attack<=0;
    }
   }
   if(e.detour.unreachable){
    if(stopped&&visible)e.detour.progressTime=0;
    if(!visible||!approachEnemyAbility(e,dt,desired[i]))desired[i]=patrolVelocity(e,dt);
   }else if(!tracking&&!searching)desired[i]=patrolVelocity(e,dt);
  }
  std::vector<ChargeContact> charges;
  if(followStride)combat.pendingCharges=&charges;
  if(gust)blowEnemies(*gust,dt,desired,starts.data());
  moveEnemies(dt,desired,&before,wasRolling,rollElapsed,&combat,starts.data(),seenStride,gust!=nullptr);
  if(followStride){
   combat.pendingCharges=nullptr;
   combat.targets.starts=starts.data();
   if(!dead())playerShots();
   else advanceAdvancedMagic(dt,&combat);
   // Only existing missiles have travelled during this slice. Resolve
   // them before any surviving attacker starts a new shot or eruption.
   incoming();
   combat.targets.starts=nullptr;
   for(const auto& charge:charges)if(auto* e=findEnemy(charge.owner))
    resolveChargeContact(*e,charge,&combat);
  }
  bool touchedDown=false;
  for(auto hit:landings){
   auto& e=enemies[hit.index];
   if(!e.alive)continue;
   if(hit.release==Release::Boulder)updateGuardianThrow(e,dt,canSeePlayer(e),distance(player,e.pos));
   else if(hit.release==Release::Cinder)launchCinder(e,seenStride);
   else if(hit.release==Release::Eruption){if(fissures.size()<=9)startEruption(e);}
   else if(hit.release==Release::Prison){combat.interrupt(hit.elapsed);imprisonInSand(e);}
   else if(hit.release==Release::Flight){
    updateRidgeOwl(e,dt,wasRolling,rollElapsed,player-before,wasKnockedBack,&combat,walkDirection*endSpeed);
    touchedDown|=starts[hit.index].flightPending&&!e.owlOverhead();
   }
   else strikeHero(e,hit.elapsed,hit.reach);
  }
  // The beam can knock a diving owl into a crowd. Resolve newly grounded
  // bodies without advancing the simulation clock or another charge.
  if(touchedDown)moveEnemies(0,desired);
  for(size_t i=0;i<enemies.size();i++){
   auto& actor=enemies[i];
   if(!actor.alive)continue;
   if(starts[i].takeoffPending)beginOwlFlight(actor,player);
   if(starts[i].sightAfterMove&&canSeePlayer(actor)&&!actor.plantedAttack()&&!actor.chargeBusy()){
    rememberPursuitTarget(actor,player);
    const float prior=distance(starts[i].pos,before);
    const float range=distance(actor.pos,player);
    const float seen=prior<EnemySightRange?dt:dt*(EnemySightRange-range)/(prior-range);
    if(prisonDue(actor,seen)){
     combat.interrupt(dt);imprisonInSand(actor);
    }else if(enemyAbilityAvailable(actor)){
     StrideStart opening{actor.pos};
     prepareEnemyAbility(actor,seen,true,range,{player,true,heroImmobilized(),false},opening);
    }else aimAfterStride(actor,seen);
   }else if(starts[i].aimAfterMove)aimAfterStride(actor,dt,seenStride);
   else if(!starts[i].committedAtEnd)
    advanceEnemyAbility(actor,dt,starts[i].pos,before,wasRolling,rollElapsed,&combat);
   if(starts[i].checkArrival&&!actor.plantedAttack()&&!actor.chargeBusy()){
    // At a bend in the bank a creature may reach the near edge of
    // the hero just before the hero rolls away. Check the same reach
    // here as at the beginning of a pursuit step.
    const float d=distance(actor.pos,player),range=normalAttackRange(actor);
    if((d<range||blockedMeleeApproach(actor,d,range))&&canSeePlayer(actor)&&clearStrikeLane(actor,actor.pos,player))
     beginWindup(actor);
   }
  }
  for(const auto& hit:combat.contacts)applyEnemyHit(&combat,hit);
  for(size_t i=0;i<enemies.size();i++){
   auto& e=enemies[i];if(!e.alive)continue;
   V movement=e.pos-starts[i].pos;
   if(dt>0&&e.patrolGoalActive&&(e.behavior==EnemyBehavior::Patrol||e.behavior==EnemyBehavior::Return)){
    e.patrolBlocked=length(movement)<length(desired[i])*dt*.15f?e.patrolBlocked+dt:0;
    if(e.patrolBlocked>.65f){e.patrolGoalActive=false;e.patrolBlocked=0;}
    else finishPatrolStep(e,starts[i].pos,dt);
   }
   const bool chasing=e.behavior==EnemyBehavior::Chase;
   const bool planted=e.plantedAttack();
   const bool stepping=length(desired[i])>.00001f||e.boarRush>0||(e.type==CopperOwl&&(chasing||e.owlReturning())&&length(movement)>.00001f);
   if(chasing&&dt>0&&stepping&&!planted&&!e.chargeBusy()&&e.type!=CopperOwl){
    // Holding a legal attack position is not a failed pursuit step.
    const bool stalled=!starts[i].reachedBank&&length(movement)<length(desired[i])*dt*.15f;
    e.patrolBlocked=stalled?e.patrolBlocked+dt:0;
   }
   const V gait=stepping&&!(e.type==MarshLeech&&planted)?movement:V{};
   const float previousPhase=e.animation.phase;
   // Body separation is not a step or a change of attack direction.
   const bool faceMovement=stepping&&!chasing&&!planted&&!e.chargeBusy();
   const bool diving=e.type==CopperOwl&&(e.owlFlight==ridge::Flight::Above||owlStriking(e));
   if(chasing&&!planted&&!e.chargeBusy()&&!diving){
    const bool banking=e.type==CopperOwl&&e.owlFlight==ridge::Flight::Rise;
    // Waypoints and the last sighting guide the feet only. Face the hero
    // from the final position after avoidance, even while sidestepping.
    V aim=player-e.pos;
    if(e.type==CopperOwl&&e.owlFlight==ridge::Flight::Rise&&e.owlClock<=.05f+ContactEpsilon)aim=player-e.owlFrom;
    else if(banking&&length(movement)>.001f)aim=movement;
    if(e.type==CopperOwl&&e.owlFlight==ridge::Flight::Storm)aim=e.owlTarget-e.pos;
    faceEnemyTowards(e,aim);
   }
   if(e.windup>0&&e.type!=VolcanoBossType&&((e.type!=3&&e.type!=7)||e.windup>.12f))faceEnemyTowards(e,player-e.pos);
   if(marshEnemy(e.type)){
    // Ground-plane pixels covered in a complete cycle of the painted limbs or tendrils.
    constexpr float cycle[]={PeatToadHopCycle,MarshLeechCrawlCycle,35.f,BellKeeperWalkCycle};
    constexpr float groundTurnRate[]={3.45f,3.8f,3.2f,BellKeeperTurnRate};
    const int species=e.type-PeatToad;
    const float oldHeading=e.animation.facingAngle;
    const bool knownHeading=e.animation.facingInitialized;
    desert_motion::advance(e.animation,gait.x,gait.y,dt,faceMovement,cycle[species],groundTurnRate[species],TurnPlane::Ground);
    if(e.type==MarshLeech)marsh_leech::advance(e.crawlGrip,previousPhase,e.animation.phase,
      knownHeading?oldHeading:e.animation.facingAngle,e.animation.facingAngle,
      {(gait.x-gait.y)*40.f,(gait.x+gait.y)*20.f},e.animation.moving,dt);
   }else if(e.type==CopperOwl){
    const bool fanning=e.owlFlight==ridge::Flight::Gust;
    const bool strike=owlStriking(e),aligned=strike||e.owlFlight==ridge::Flight::Above||fanning;
    if(fanning)aimOwlTalons(e,player-e.pos);
    if(strike)aimOwlTalons(e,e.owlTarget-e.owlFrom);
    if(aligned)e.animation.targetAngle=e.animation.facingAngle;
    e.animation.advance(gait.x,gait.y,dt,false,faceMovement&&!aligned,false,3.8f,TurnPlane::Ground);
   }
   else if(e.type>=VolcanoFirstType&&e.type<=VolcanoBossType)advanceVolcanoAnimation(e,gait,dt,faceMovement);
   else if(e.type==SporekinType)e.animation.advance(gait.x,gait.y,dt,false,faceMovement,true,4.6f,TurnPlane::Ground);
   else if(e.type==CinderhornType)cinderhorn_gait::advance(e.animation,gait.x,gait.y,dt,faceMovement,e.boarRush>0);
   else if(e.type==DuneJackalType)desert_motion::advanceJackal(e.animation,gait.x,gait.y,dt,faceMovement);
   else if(e.type==GlassReaperType)desert_motion::advance(e.animation,gait.x,gait.y,dt,faceMovement,
        desert_motion::ReaperCycle,desert_motion::ReaperTurnRate);
   else if(e.type==BoarType)forest_boar_motion::advance(e.animation,gait.x,gait.y,dt,
       forest_boar_motion::phase(e.boarVisualPhase()),faceMovement);
   else if(e.type==3)guardian_gait::advance(e.animation,gait.x,gait.y,dt,faceMovement);
   else if(e.type==7)treant_gait::advance(e.animation,gait.x,gait.y,dt,faceMovement);
   else if(e.type==5)desert_motion::advance(e.animation,gait.x,gait.y,dt,faceMovement,spider_step::Cycle,7.f,TurnPlane::Ground);
   else if(e.type==6)grounded_gait::advance(e.animation,gait.x,gait.y,dt,grounded_gait::Bandit,faceMovement);
   else if(highlandBeast(e.type)){
    const V step=e.type==FrostLynx&&e.boarRush>0?V{}:gait;
    advanceHighlandGait(e.animation,e.type,step.x,step.y,dt,faceMovement);
   }else if(ridgeResident(e.type))desert_motion::advance(e.animation,gait.x,gait.y,dt,faceMovement,
       e.type==SlateIbex?IbexStridePixels:54.f,e.type==SlateIbex?4.3f:4.9f,TurnPlane::Ground);
   else if(e.type==1||e.type==2)grounded_gait::advance(e.animation,gait.x,gait.y,dt,
       e.type==1?forest_gait::Wolf:forest_gait::Skeleton,faceMovement);
   else if(e.type==CopperScarabType)desert_motion::advance(e.animation,gait.x,gait.y,dt,faceMovement,
       2*desert_motion::ScarabStride/desert_motion::data::Support);
   else if(e.type==SandCobraType)desert_motion::advance(e.animation,gait.x,gait.y,dt,faceMovement,desert_motion::CobraWavelength);
   else e.animation.advance(gait.x,gait.y,dt,false,faceMovement);
   if(e.type==DesertBossType)duneFootfalls(e,starts[i].pos,previousPhase,dt);
   if(e.chargeBusy())faceCharge(e,e.boarWindup>0?e.boarAim-e.pos:e.boarDirection);
   if(e.abilityBusy())faceEnemyAbility(e);
   if(e.boulderWindup>0||e.boulderRecovery>0)e.animation.face(e.boulderTarget.x-e.pos.x,e.boulderTarget.y-e.pos.y);
  }
 }
};
}


