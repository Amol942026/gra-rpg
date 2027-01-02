#pragma once
#include "game.hpp"
#include "intro_story.hpp"
#include "story_context.hpp"
#include <cstdint>
#include <cstring>
#include <cerrno>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string_view>
#include <iomanip>
#include <locale>
#include <ctime>
#include <type_traits>
#include <set>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#define NOGDI
#define NOUSER
#include <windows.h>
#endif

namespace ember::saves {
namespace fs=std::filesystem;
constexpr size_t MaxBytes=4*1024*1024,MaxEntries=8192;
constexpr int CurrentVersion=72;
constexpr int AllChestsVersion=46;
struct Error:std::runtime_error {using std::runtime_error::runtime_error;};
inline void require(bool ok){if(!ok)throw Error("Nieprawidłowy lub niezgodny zapis gry.");}
struct Snapshot {Game game{};IntroSequence intro{};TowerSequence tower{};std::string date{};};

// Explicit little-endian fields, never compiler structs, pointers or padding.
// The version and checksum protect against partial/incompatible files. Reads
// finish in a private candidate; the live session is only replaced on success.
struct Archive {
 bool reading;std::string bytes;size_t at=0;int version;
 explicit Archive(bool read,std::string data={},int format=CurrentVersion):reading(read),bytes(std::move(data)),version(format){}
 void raw(void* data,size_t n){if(reading){require(n<=bytes.size()-at);std::memcpy(data,bytes.data()+at,n);at+=n;}else{require(bytes.size()+n<=MaxBytes);bytes.append(static_cast<char*>(data),n);}}
 // The save layout is little-endian. Copy one scalar at a time without
 // converting to individual bytes on the native Windows target.
 template<class T>void littleEndian(T& v){
  const uint16_t endian=1;
  if(*reinterpret_cast<const unsigned char*>(&endian)==1){raw(&v,sizeof(v));return;}
  auto* bytesOfValue=reinterpret_cast<unsigned char*>(&v);
  unsigned char data[sizeof(v)]{};
  if(!reading)std::reverse_copy(bytesOfValue,bytesOfValue+sizeof(v),data);
  raw(data,sizeof(v));
  if(reading)std::reverse_copy(data,data+sizeof(v),bytesOfValue);
 }
 template<class T>void one(T& v){
  if constexpr(std::is_same_v<T,bool>){unsigned char n=!reading&&v?1:0;raw(&n,1);require(n<=1);v=n!=0;}
  else if constexpr(std::is_enum_v<T>){int n=reading?0:int(v);one(n);v=T(n);}
  else if constexpr(std::is_integral_v<T>){
   uint64_t n=reading?0:uint64_t(v);
   littleEndian(n);
   if(reading){v=T(n);require(uint64_t(v)==n);}
  }else if constexpr(std::is_floating_point_v<T>){
   littleEndian(v);
   require(std::isfinite(v)&&std::abs(v)<1.e10);
  }else visit(*this,v);
 }
 void one(std::string& s){size_t n=s.size();one(n);require(n<=16384);if(reading)s.resize(n);raw(s.data(),n);}
 template<class T,size_t N>void one(std::array<T,N>& v){for(auto& x:v)one(x);}
 template<class T>void one(std::vector<T>& v){size_t n=v.size();one(n);require(n<=MaxEntries);if(reading)v.resize(n);for(auto& x:v)one(x);}
 void one(std::mt19937& rng){std::string state;if(!reading){std::ostringstream o;o.imbue(std::locale::classic());o<<rng;state=o.str();}one(state);if(reading){std::istringstream i(state);i.imbue(std::locale::classic());require(bool(i>>rng));i>>std::ws;require(i.eof());}}
 template<class... T>void operator()(T&... v){(one(v),...);}
};
#define EF_SAVE(Type,...) inline void visit(Archive& a,Type& v){a(__VA_ARGS__);}
EF_SAVE(V,v.x,v.y)
EF_SAVE(ActorFacing,v.x,v.y)
EF_SAVE(marsh_leech::Grip,v.history,v.newest,v.pending,v.yaw,v.rest,v.front,v.rear,v.rearPin,v.offset,v.active,v.registered)
inline void visit(Archive& a,Item& v){
 a(v.kind,v.tier,v.count);
 if(a.version>=53)a(v.shieldWear);
 else if(a.reading)v.shieldWear=0;
}
EF_SAVE(AnimationState,v.direction,v.phase,v.idleTime,v.moving,v.sprinting,v.runBlend,v.swordStow,v.moveBlend,v.facingAngle,v.targetAngle,v.motionInitialized,v.facingInitialized)
EF_SAVE(Ground,v.id,v.value,v.pos,v.location,v.floor)
EF_SAVE(Prop,v.pos,v.type,v.size)
inline void visit(Archive& a,TreasureChest& v){
 a(v.id,v.pos,v.location,v.opened);
 const int slots=a.version>=52?ChestLootSize:a.version>=49?AmmoChestSlot:LegacyChestSlots;
 for(int i=0;i<slots;++i)a(v.loot[i]);
}
inline void enemyCooldown(Archive& a,double& seconds){
 if(a.version>=65)a(seconds);
 else{
  float prior=float(seconds);a(prior);
  if(a.reading)seconds=prior;
 }
}
inline void visit(Archive& a,Enemy& v){
 a(v.id,v.type,v.pos,v.home,v.hp,v.maxHp);
 enemyCooldown(a,v.attack);
 a(v.flash,v.windup,v.alive,v.animation,v.strike,v.recoil,v.loot,v.behavior,v.patrolGoal,v.patrolWait,v.patrolBlocked,v.patrolSequence,v.patrolGoalActive,v.sandPrisonCd,v.sandCastPulse,v.sandPrisonCasts);
 if(a.version>=2){enemyCooldown(a,v.boulderCd);a(v.boulderWindup,v.boulderRecovery,v.boulderTarget,v.boulderThrows);}
 if(a.version>=9){enemyCooldown(a,v.eruptionCd);a(v.eruptionWindup,v.eruptions);}
 if(a.version>=8){enemyCooldown(a,v.boarChargeCd);a(v.boarWindup,v.boarRush,v.boarRecovery,v.boarAim,v.boarDirection,v.boarHit,v.boarCharges);}
 else if(a.reading){v.boarChargeCd=BoarChargeFirstDelay;v.boarWindup=v.boarRush=v.boarRecovery=0;v.boarAim=v.boarDirection={};v.boarHit=false;v.boarCharges=0;}
 if(a.version>=11){enemyCooldown(a,v.abilityCd);a(v.abilityAge,v.abilityDirection,v.abilityMask,v.abilityCasts);}
 else if(a.reading){v.abilityCd=3;v.abilityAge=-1;v.abilityDirection={};v.abilityMask=v.abilityCasts=0;}
 if(a.version>=28)a(v.deathDirection);
 else if(a.reading)v.deathDirection={};
 if(a.version>=32&&v.type==VolcanoBossType)a(v.varkhorPunch.target,v.varkhorPunch.arm);
 else if(a.reading)v.varkhorPunch={};
 if(a.version>=47&&v.type==FrostLynx)a(v.lynxLandingFrom);
 if(a.version>=46&&v.type==CopperOwl){
  a(v.owlFlight,v.owlClock);enemyCooldown(a,v.owlCooldown);a(v.owlFrom,v.owlTarget,v.owlWhistled);
  // Older saves stored elapsed seconds on the original, slower dive.
  if(a.reading&&a.version<62&&v.owlFlight==ridge::Flight::Dive)v.owlClock*=ridge::Dive/.54f;
  if(a.reading&&a.version<69){
   // Keep the moment of impact and rescale only the remaining recovery.
   if(v.owlFlight==ridge::Flight::Exposed&&v.owlClock>ridge::StaggerLanding)
    v.owlClock=ridge::StaggerLanding+(v.owlClock-ridge::StaggerLanding)*
        (ridge::Land-ridge::StaggerLanding)/(2.65f-ridge::StaggerLanding);
   if(v.owlFlight==ridge::Flight::Watch&&v.owlWhistled&&v.owlCooldown>ridge::OwlCooldown-.47f&&v.owlCooldown<=ridge::OwlCooldown)
    v.owlCooldown=ridge::OwlCooldown-(ridge::OwlCooldown-v.owlCooldown)*ridge::OwlRecovery/.47f;
  }
  if(a.version>=70)enemyCooldown(a,v.owlGustCd);
  if(a.version>=50){enemyCooldown(a,v.owlStormCd);a(v.owlStormHit,v.owlStormVelocity);}
  else require(int(v.owlFlight)<=int(ridge::Flight::Exposed));
 }
 if(a.version>=39&&v.type==BellKeeper)a(v.keeperPunchSide,v.keeperPunchArc,v.keeperPunchAim);
 else if(a.reading){v.keeperPunchSide=KeeperRightHand;v.keeperPunchArc=0;v.keeperPunchAim={};}
 if(v.type==BellKeeper){
  if(a.version>=40)a(v.keeperStepPhase,v.keeperStepWeight);
  else if(a.reading){
   v.keeperStepPhase=v.animation.phase;v.keeperStepWeight=v.animation.moveBlend;
   if(a.version==39&&v.windup>0.f&&length(v.keeperPunchAim)>.001f)
    v.keeperPunchArc=keeperTargetLiftArc(v.keeperPunchAim,v.keeperPunchSide);
  }
  if(a.version>=41){enemyCooldown(a,v.keeperRootsCd);a(v.keeperRootsCasting,v.keeperRootsTarget);}
  else if(a.reading){v.keeperRootsCd=MarshRootsFirstDelay;v.keeperRootsCasting=false;v.keeperRootsTarget={};}
 }
 if(a.version>=58){
  auto& route=v.detour;
  a(route.turns,route.target,route.progressFrom,route.progressTime,route.queueDelay,route.unreachable);
 }else if(a.reading)v.detour={};
 // Ground turns integrate angular velocity. Loading the angle alone made an
 // enemy restart the turn from rest, sometimes even taking the opposite arc.
 auto& motion=v.animation;
 if(a.version>=59){
  a(motion.turnLean,motion.travelAxis);
  if(v.flash>0)a(v.hitDirection);
  if(v.type==SlagCrawlerType||v.type==FireImpType)a(motion.pivotPhase);
  if(v.type==DuneJackalType)a(motion.celFacing);
  if(v.type==MarshLeech)a(v.crawlGrip);
  if(v.type==CopperOwl)a(v.owlClockCarry);
 }else if(a.reading){
  motion.turnLean=motion.pivotPhase=0;motion.travelAxis={};motion.celFacing=-1;
  v.hitDirection={};v.crawlGrip={};v.owlClockCarry=0;
 }
 if(a.version>=63){
  a(v.strideRemainder);
  require(std::abs(v.strideRemainder.x)<=.00002f&&std::abs(v.strideRemainder.y)<=.00002f);
 }else if(a.reading)v.strideRemainder={};
 if(a.version>=64&&v.abilityAge>=0){
  a(v.abilityAgeCarry);
  require(std::abs(v.abilityAgeCarry)<=.00000012f);
 }else if(a.reading)v.abilityAgeCarry=0;
 if(a.reading&&a.version>=2&&a.version<6){v.boulderCd*=BoulderCooldown/4.5f;v.boulderWindup*=BoulderWindup/2.2f;v.boulderRecovery*=BoulderRecovery/.6f;}
}
EF_SAVE(FieldState,v.enemies,v.props,v.forage)
EF_SAVE(Effect,v.pos,v.text,v.life,v.color,v.damageNumber,v.critical,v.height)
inline void flightRemainder(Archive& a,FlightRemainder& v,float limit=.000002f){
 if(a.version>=60){
  a(v.offset,v.range);
  require(std::abs(v.offset.x)<=.00002f&&std::abs(v.offset.y)<=.00002f&&std::abs(v.range)<=limit);
 }else if(a.reading)v={};
}
inline void visit(Archive& a,Fireball& v){
 a(v.pos,v.velocity,v.remaining,v.damage,v.critical);if(a.version>=15)a(v.spell,v.age);
 flightRemainder(a,v.flight);
 if(a.version>=66)a(v.clearing);else if(a.reading)v.clearing.clear();
}
EF_SAVE(WeaponBinding,v.kind,v.tier)
inline void visit(Archive& a,Arrow& v){
 a(v.pos,v.velocity,v.remaining,v.damage,v.piercing,v.maxTargets,v.hitIds,v.critical);if(a.version>=19)a(v.power);
 auto& launch=v.launch;
 if(a.version>=30)a(launch.charge,launch.phase,launch.moving,launch.idleTime,launch.facing,launch.bow);
 else if(a.reading)launch={};
 if(a.version>=48)a(v.risePerTile,v.travelled);
 if(a.version>=52)a(v.ammunition);
 else if(a.reading)v.ammunition=Kind::Arrow;
 flightRemainder(a,v.flight);
 if(a.version>=66)a(v.clearing);else if(a.reading)v.clearing.clear();
}
EF_SAVE(PierceFlash,v.pos,v.life)
inline void visit(Archive& a,Explosion& v){a(v.pos,v.life);if(a.version>=15)a(v.spell);if(a.version>=31)a(v.cinderHandWeight,v.cinderFacing);if(a.version>=71)a(v.wraith);if(a.version>=72)a(v.fanBurst);}
EF_SAVE(Boulder,v.origin,v.target,v.pos,v.age,v.duration,v.height,v.startHeight,v.damage,v.owner)
EF_SAVE(BoulderImpact,v.pos,v.life)
template<class Shot>
inline void hostileFlight(Archive& a,Shot& v){
 // Old projectiles counted down from seven. Keep their muzzle phase
 // without shortening the new flight after loading an earlier game.
 float left=v.remaining;
 if(!a.reading&&a.version<72&&left>7)left=std::max(.0001f,7.f-(HostileFlight-left));
 a(v.pos,v.velocity,left,v.damage,v.owner);
 if(a.reading){
  require(left>0&&left<=(a.version<72?7.f:HostileFlight));
  v.remaining=a.version<72?HostileFlight-(7.f-left):left;
 }
}
inline void visit(Archive& a,CinderBolt& v){
 hostileFlight(a,v);
 if(a.version>=31)a(v.aimRange,v.castFacing);
 flightRemainder(a,v.flight,.000016f);
}
inline void visit(Archive& a,FanBolt& v){
 hostileFlight(a,v);
 flightRemainder(a,v.flight,.000016f);
 if(a.version>=72)a(v.volley,v.spent);
}
EF_SAVE(LavaFissure,v.pos,v.age,v.delay,v.damage,v.owner,v.struck)
EF_SAVE(SoundEvent,v.cue,v.x,v.y)
EF_SAVE(IntroSequence,v.phase,v.line,v.age,v.time,v.revealed,v.arrivalPending)
inline void visit(Archive& a,TowerSequence& v){a(v.phase,v.line,v.age,v.time,v.returning,v.revealed,v.arrivalPending,v.completionPending,v.offerDesert,v.desertArrivalPending,v.fragments);if(a.version>=9)a(v.offerVolcano,v.travelVolcano);if(a.version>=11)a(v.missingDesertShard,v.missingVolcanoShard);if(a.version>=46)a(v.offerRidge,v.travelRidge);
 if(a.version>=34)a(v.offerMarsh,v.travelMarsh,v.missingMarshShard);}
inline void visit(Archive& a,Game& v){
 // The chest array is a fixed prefix in the old formats. Missing entries retain their seeded defaults.
 const int chestCount=a.version>=AllChestsVersion?TreasureCount:a.version>=37?RidgeVaultChest:a.version>=34?MarshFerryChestId:a.version>=9?6:4;
 for(int i=0;i<chestCount;i++)a(v.chests[i]);
 a(v.openedChest,v.rng,v.combatRng,v.player,v.facing,v.animation);
 if(a.reading&&a.version<49){
  // Migrate only sealed caches. Do not advance the combat or loot RNG.
  auto local=v.rng;
  for(int n=0;n<chestCount;++n){
   auto& chest=v.chests[n];
   chest.loot[RegionalChestSlot]=chest.opened?Item{}:regionalTreasure(chest.location,local);
  }
 }
 if(a.version>=22)a(v.developerSession,v.bag);
 else for(int i=0;i<BagSize;++i)a(v.bag[i]); // Fixed 25-entry prefix through v21.
 if(a.reading&&v.bag.size()==BagSize)v.bag.resize(InitialBagSlots);
 a(v.equipment,v.ground,v.forage,v.enemies,v.props,v.effects,v.weaponWheel,v.arrows,v.bowDrawing,v.bowDrawTime,v.bowReleaseTime,v.lastBowCharge,v.bowAim,v.fireballs,v.explosions,v.attributes,v.attributePoints,v.allocationRequired);
 if(a.version>=48)a(v.bowRisePerTile);
 for(int i=0;i<SkillSlotCount;i++)a(v.skillRanks[i]);
 // Preserve the original four-byte field while accumulating time in double precision.
 a(v.skillPoints,v.healingCd,v.healingPulse,v.strongCutCd,v.piercingArrowCd,v.meleeDuration,v.swingStrong,v.piercingArrowArmed,v.lastBowPiercing,v.pierceFlashes,v.selectedSpell);
 // The simulation accumulates fractional seconds in double precision. A
 // reload must not change which frame grants the point needed for a cast.
 if(a.version>=61)a(v.manaRegenTime);
 else{
  float seconds=float(v.manaRegenTime);a(seconds);
  if(a.reading)v.manaRegenTime=seconds;
 }
 a(v.sounds,v.stepDistance,v.hp,v.mana,v.attackCd,v.spellCd,v.potionCd,v.swing,v.hurt,v.time,v.rollRemaining,v.rollCd,v.rollDirection,v.sandPrisonRemaining,v.level,v.xp,v.kills,v.nextGround,v.bossDead,v.location,v.dawnQuest,v.towerFloor,v.towerRuneMask,v.gold,v.towerReturnPending,v.desertBossDead,v.desertCreated,v.collectedFragments,v.fieldLocation,v.forestState,v.desertState,v.openedCorpse,v.message,v.messageTime);
 if(a.version>=2)a(v.boulders,v.boulderImpacts);
 if(a.version>=3)a(v.heroKnockback,v.heroKnockbackRemaining);
 if(a.version>=4)a(v.heroKnockdownRemaining,v.heroKnockdownFacing);
 if(a.version>=6)a(v.fountainUsed,v.fountainDrain);
 if(a.version>=7)a(v.merchantArrows);
 if(a.version>=9)a(v.volcanoCreated,v.volcanoBossDead,v.volcanoState,v.volcanoFountainUsed,v.volcanoFountainDrain,v.cinders,v.fissures);
 if(a.reading&&a.version<31)for(auto& b:v.cinders)if(const auto* e=v.findEnemy(b.owner))v.setCinderLaunch(b,*e,v.player);
 if(a.version>=70)a(v.ridgeMelt);
 if(a.version>=71)a(v.heroName);else if(a.reading)v.heroName=DefaultHeroName;
 if(a.version>=46)a(v.ridgeCreated,v.owlFreed,v.ridgeState,v.ridgeLight.steps,v.ridgeLight.gate,v.ridgeLight.vault,v.ridgeLight.fork,v.ridgeLight.arena);
 if(a.version>=34)a(v.marshCreated,v.marshBossDead,v.marshState);
 if(a.version>=38)a(v.marshFountainUsed,v.marshFountainDrain);
 if(a.version>=10)a(v.volcanoSceneryVersion);
 if(a.version>=11)a(v.venomGlobs);
 if(a.version>=72)a(v.shardBolts);
 if(a.version>=12)a(v.worldExpansionVersion);else if(a.reading)v.worldExpansionVersion=0;
 if(a.version>=15)a(v.learnedSpells,v.spellCooldownTotal);
 else if(a.reading){v.learnedSpells=0;v.spellCooldownTotal=std::max(FireballCooldown,v.spellCd);}
 if(a.version>=16)a(v.skillAssigned);
 if(a.version>=17)a(v.potionAssigned);
 if(a.version>=19)a(v.lastBowPower);
 if(a.version>=23){
  for(int i=SkillSlotCount;i<SkillCount;i++)a(v.skillRanks[i]);
  a(v.weaponSkillCds);
 }else if(a.reading&&v.developerSession){
  for(int i=SkillSlotCount;i<SkillCount;i++)v.skillRanks[i]=1;
 }
 if(a.version>=29)a(v.heroHitDirection,v.heroHitReactionRemaining);
 else if(a.reading)v.clearHeroHitReaction();
 if(a.version>=30)a(v.bowReleaseQueued);
 else if(a.reading)v.bowReleaseQueued=false;
 if(a.version>=41)a(v.marshRootsRemaining,v.marshRootsAnchor);
 else if(a.reading)v.clearMarshRoots();
 if(a.version>=51)a(v.difficulty);
 else if(a.reading)v.difficulty=Difficulty::Normal;
 if(a.version>=52)a(v.selectedAmmo);
 else if(a.reading){
  v.selectedAmmo=Kind::Arrow;
  // Sealed legacy chests get the same chance without advancing the saved loot RNG.
  auto local=v.rng;
  for(int n=0;n<chestCount;++n){
   auto& chest=v.chests[n];
   const auto bonus=rollBonusAmmo(local,v.difficulty);
   chest.loot[AmmoChestSlot]=chest.opened?Item{}:bonus;
  }
 }
 if(a.version>=54)a(v.shrineSeed);
 else if(a.reading){
  auto local=v.rng;
  v.shrineSeed=local();
 }
 // Keep the on-disk order and byte layout of every existing gift.
 constexpr int introduced[Game::ShrineCount]={54,55,56};
 for(int k=0;k<Game::ShrineCount;k++){
  auto& seconds=v.*Game::ShrineTypes[k].timer;
  if(a.version>=introduced[k]){
   a(seconds);
   for(auto& shrine:v.shrines[k])a(shrine.pos,shrine.spent);
  }else if(a.reading){
   // Discard the temporary forest created by Snapshot before loading.
   seconds=0;v.shrines[k]={};
  }
 }
 if(a.version>=57)a(v.advancedCooldowns,v.rain.center,v.rain.waveDamage,v.rain.critical);
 else if(a.reading){
  require((v.learnedSpells&~7u)==0&&int(v.selectedSpell)<int(Spell::FireRain));
  v.advancedCooldowns={};v.rain={};
 }
 if(a.version>=60){
  // The same two values used by rolls since version 60 now also
  // preserve a walking stride. The binary layout has not changed.
  a(v.travelRemainder);
  require(std::abs(v.travelRemainder.x)<=.00002f&&std::abs(v.travelRemainder.y)<=.00002f);
  if(a.reading&&a.version<63&&!v.rolling())v.travelRemainder={};
 }else if(a.reading)v.travelRemainder={};
 // Earlier saves have only the time left. Preserve their HUD scale and the actual lock.
 if(a.version>=68)a(v.cobraQuest);else if(a.reading)v.cobraQuest=CobraQuest::Available;
 if(a.version>=67)a(v.attackCooldownTotal);
 else if(a.reading)v.attackCooldownTotal=std::max(SwingCooldown,v.attackCd);
 if(a.reading&&a.version<7){
  require(v.level>=1&&v.level<=100000&&v.xp>=0&&v.xp<std::int64_t(v.level)*80);
  v.xp=v.xp*experienceForLevel(v.level)/(std::int64_t(v.level)*80); // Keep legacy level and fractional progress.
 }
 if(a.reading&&a.version<6){
  if(a.version==5)v.heroKnockdownRemaining*=HeroKnockdownDuration/2.8f;
  v.clearFountainSites();
 }
 if(a.reading&&a.version<5){
  if(a.version>=3)v.heroKnockbackRemaining*=BoulderKnockbackDuration/.24f;
  if(a.version>=4)v.heroKnockdownRemaining*=HeroKnockdownDuration/1.2f;
 }
}
inline void visit(Archive& a,Snapshot& v){
 a(v.game,v.intro,v.tower,v.date);
 if(a.reading){
  v.intro.greeting=addressedTo(IntroDialogue[0].text,v.game.heroName);
  v.tower.addressHero(v.game.heroName);
 }
}
#undef EF_SAVE

template<class E>inline bool range(E value,int count){return int(value)>=0&&int(value)<count;}
inline void validateItem(const Item& i){
 require(range(i.kind,int(Kind::Count))&&i.tier>=0&&i.tier<=100&&i.count>=0&&i.count<=1000000);
 require(i.shieldWear==0||(i.shieldWear>0&&!i.empty()&&i.shieldWear<shieldCapacity(i.kind)));
}
inline void validateAnimation(const AnimationState& a){require(range(a.direction,8)&&a.phase>=0&&a.phase<=1&&a.runBlend>=0&&a.runBlend<=1&&a.swordStow>=0&&a.swordStow<=1&&a.moveBlend>=0&&a.moveBlend<=1);}
inline void validatePos(V p){require(p.x>=-10&&p.x<=MapSize+10&&p.y>=-10&&p.y<=MapSize+10);}
inline void validateGround(const std::vector<Ground>& list,bool unique=true){std::set<int> ids;for(auto& g:list){validateItem(g.value);validatePos(g.pos);require(range(g.location,6)&&g.floor>=0&&g.floor<5&&g.id>=0);if(unique)require(ids.insert(g.id).second);}}
inline void validateField(const std::vector<Enemy>& enemies,const std::vector<Prop>& props,const std::vector<Ground>& forage){
 std::set<int> ids;
 for(const auto& e:enemies){require(e.id>=0&&ids.insert(e.id).second&&range(e.behavior,4)&&e.type>=0&&e.type<EnemyTypeCount&&e.hp>=0&&e.maxHp>0&&e.hp<=e.maxHp&&e.sandPrisonCasts>=0);validatePos(e.pos);validatePos(e.home);validateAnimation(e.animation);for(auto& i:e.loot)validateItem(i);}
 for(const auto& e:enemies){
  const auto& m=e.animation;
  require(std::abs(m.turnLean)<=1.001f&&std::hypot(m.travelAxis.x,m.travelAxis.y)<=1.001f);
  require(m.pivotPhase>=0&&m.pivotPhase<1&&m.celFacing>=-1&&m.celFacing<desert_motion::JackalFacings);
  if(e.flash>0)require(length(e.hitDirection)<=1.001f);
  if(e.type==MarshLeech){
   const auto& grip=e.crawlGrip;
   require(grip.newest>=0&&grip.newest<grip.Samples&&grip.pending>=0&&grip.pending<grip.Step);
   require(grip.rest>=0&&(!grip.active||grip.registered));
   require(std::hypot(grip.front.x,grip.front.y)<256&&std::hypot(grip.rear.x,grip.rear.y)<256);
   require(std::hypot(grip.offset.x,grip.offset.y/ActorGroundSquash)<=grip.MaxOffset+.001f&&
           std::hypot(grip.rearPin.x,grip.rearPin.y/ActorGroundSquash)<=grip.MaxRearReach+.001f);
  }
  const auto& route=e.detour;
  validatePos(route.target);validatePos(route.progressFrom);
  for(V turn:route.turns)validatePos(turn);
  // Both pursuit clocks can cross a threshold by one simulation step.
  require(route.progressTime>=-.051f&&route.progressTime<=.551f&&route.queueDelay>=0&&route.queueDelay<=20.051f);
  const float impulse=length(e.deathDirection);
  require(impulse==0||(!e.alive&&std::abs(impulse-1)<.001f));
 }
 for(const auto& e:enemies){require(e.boulderCd>=0&&e.boulderCd<=BoulderCooldown+.001f&&e.boulderWindup>=0&&e.boulderWindup<=BoulderWindup+.001f&&e.boulderRecovery>=0&&e.boulderRecovery<=BoulderRecovery+.001f&&e.boulderThrows>=0);validatePos(e.boulderTarget);}
 for(const auto& e:enemies){
  const auto& charge=chargeProfile(e.type);
  if(e.type==FrostLynx)require(e.lynxLandingFrom>=.2499f&&e.lynxLandingFrom<=.8201f);
  require(e.boarChargeCd>=0&&e.boarChargeCd<=charge.cooldown+.001f&&e.boarWindup>=0&&e.boarWindup<=charge.windup+.001f&&e.boarRush>=0&&e.boarRush<=charge.duration+.001f&&e.boarRecovery>=0&&e.boarRecovery<=charge.recovery+.001f&&e.boarCharges>=0);
  int phases=(e.boarWindup>0)+(e.boarRush>0)+(e.boarRecovery>0);require(phases<=1&&(!phases||(chargingSpecies(e.type)&&e.alive)));
  validatePos(e.boarAim);require(length(e.boarDirection)<=1.001f&&(!e.boarRush||std::abs(length(e.boarDirection)-1)<.001f));
  require(!e.boarHit||(chargingSpecies(e.type)&&e.alive&&(e.boarRush>0||e.boarRecovery>0)));
 }
 for(const auto& e:enemies)require(e.eruptionCd>=0&&e.eruptionCd<=6.001f&&e.eruptionWindup>=0&&e.eruptionWindup<=.951f&&e.eruptions>=0&&(!e.eruptionWindup||(e.type==VolcanoBossType&&e.alive)));
 for(const auto& e:enemies)if(e.type==VolcanoBossType){
  require(e.varkhorPunch.arm==0||e.varkhorPunch.arm==4||e.varkhorPunch.arm==5);
  if(e.varkhorPunch.arm)validatePos(e.varkhorPunch.target);
 }
 for(const auto& e:enemies)if(e.type==CopperOwl){
  require(std::abs(e.owlClockCarry)<=.000001f);
  require(range(e.owlFlight,int(ridge::Flight::Gust)+1)&&e.owlClock>=0&&e.owlClock<=ridge::duration(e.owlFlight)+.1f&&e.owlCooldown>=0&&e.owlCooldown<=2);
  require(e.owlGustCd>=0&&e.owlGustCd<=ridge::GustCooldown);
  require(e.owlStormCd>=0&&e.owlStormCd<=ridge::StormCooldown&&e.owlStormHit>=0&&e.owlStormHit<=ridge::StormHitInterval);
  require(length(e.owlStormVelocity)<=ridge::StormSpeed+.001f);
  validatePos(e.owlFrom);validatePos(e.owlTarget);
 }
 for(const auto& e:enemies)if(e.type==BellKeeper){
  require((e.keeperPunchSide==KeeperRightHand||e.keeperPunchSide==KeeperLeftHand)&&
          e.keeperPunchArc>=-1&&e.keeperPunchArc<=1&&length(e.keeperPunchAim)<=enemyInfo(BellKeeper).attackReach+.001f&&
          e.keeperStepPhase>=0.f&&e.keeperStepPhase<=1.f&&e.keeperStepWeight>=0.f&&e.keeperStepWeight<=1.f);
  require(e.keeperRootsCd>=0&&e.keeperRootsCd<=MarshRoots.cooldown+.001f);
  if(e.keeperRootsCasting){require(e.abilityBusy());validatePos(e.keeperRootsTarget);}
  else require(length(e.keeperRootsTarget)==0);
 }
 for(const auto& e:enemies){
  const auto& spec=e.abilityProfile();
  require(e.abilityCd>=0&&e.abilityCd<=enemyAbilityProfile(e.type).cooldown+.001f&&e.abilityAge>=-1&&e.abilityCasts>=0&&e.abilityMask>=0&&e.abilityMask<=7&&length(e.abilityDirection)<=1.001f);
  if(e.activeAbility()==EnemyAbility::EmberBreath)require(e.abilityMask==0||e.abilityMask==1||e.abilityMask==3||e.abilityMask==7);
  else if(e.keeperRootsCasting)require(e.abilityMask==0||e.abilityMask==1||e.abilityMask==3);
  else require(e.abilityMask<=1);
  if(e.abilityAge>=0)require(e.alive&&enemyAbility(e.type)!=EnemyAbility::None&&e.abilityCasts>0&&e.abilityAge<spec.duration()&&std::abs(length(e.abilityDirection)-1)<.001f);
  else require(e.abilityMask==0&&length(e.abilityDirection)==0);
 }
 for(const auto& p:props){validatePos(p.pos);require(p.type>=0&&p.type<PropTypeCount&&p.size>0&&p.size<=10);}
 validateGround(forage);
}
inline void validate(const Snapshot& s){
 const auto& g=s.game;require(range(g.difficulty,3)&&isAmmo(g.selectedAmmo));
 require(range(g.cobraQuest,3));
 require(range(g.location,6)&&range(g.fieldLocation,6)&&g.fieldLocation!=WorldLocation::MageTower&&range(g.dawnQuest,3)&&range(g.selectedSpell,int(Spell::Count)));
 require(g.bowDrawTime>=-BowNockDuration&&g.bowDrawTime<=BowDrawDuration);
 require(!g.bowReleaseQueued||(g.bowDrawing&&g.bowDrawTime<=BowMinDrawTime));
 for(int k=0;k<Game::ShrineCount;k++){
  const double seconds=g.shrineSeconds(k);
  require(seconds>=0&&seconds<=Game::ShrineDuration);
  bool used=false;
  for(const auto& shrine:g.shrines[k]){
   if(!shrine.placed()){require(!shrine.spent);continue;}
   require(shrine.pos.x>=MapWalkMin&&shrine.pos.x<=MapWalkMax&&shrine.pos.y>=MapWalkMin&&shrine.pos.y<=MapWalkMax);
   used|=shrine.spent;
  }
  require(!seconds||used);
 }
 require(g.marshRootsRemaining>=0&&g.marshRootsRemaining<=MarshRootsHold+MarshRootsFade+.001f);
 if(g.marshRootsRemaining>0){
  require(g.inMarsh()||(g.developerSession&&!g.inTower()));
  validatePos(g.marshRootsAnchor);
 }else require(length(g.marshRootsAnchor)==0);
 require(g.attackCooldownTotal>0&&g.attackCooldownTotal<=60&&g.attackCd>=0&&g.attackCd<=g.attackCooldownTotal);
 require((g.learnedSpells&~AllSpells)==0&&(g.selectedSpell==Spell::None||g.knowsSpell(g.selectedSpell))&&g.spellCooldownTotal>=FireballCooldown&&g.spellCooldownTotal<=60);
 for(int i=int(Spell::FireRain);i<int(Spell::Count);i++){
  const auto spell=Spell(i);
  const double left=g.spellRemaining(spell);
  require(left>=0&&left<=spellDefinition(spell).cooldown&&(!left||g.knowsSpell(spell)));
 }
 validatePos(g.rain.center);
 if(g.rain.waveDamage){
  require(!g.inTower()&&g.rainAge()<RainEnd&&g.rain.waveDamage>0&&g.rain.waveDamage<=1000000000);
 }else require(!g.rain.critical&&length(g.rain.center)==0);
 require(g.fireballs.size()<=MaxEntries&&g.explosions.size()<=MaxEntries);
 for(const auto& projectile:g.fireballs){validatePos(projectile.pos);require(projectileSpell(projectile.spell)&&projectile.age>=0&&projectile.age<=30&&projectile.remaining>=0&&projectile.remaining<=spellDefinition(projectile.spell).range+.001f&&length(projectile.velocity)<=20&&projectile.damage>=0&&projectile.damage<=1000000000);}
 for(const auto& impact:g.explosions){validatePos(impact.pos);require(impact.fanBurst>=0&&impact.fanBurst<=2);require(!impact.wraith||impact.cinderHandWeight>=0);require((impact.cinderHandWeight==-1||(impact.spell==Spell::Fireball&&impact.cinderHandWeight>=0&&impact.cinderHandWeight<=1))&&projectileSpell(impact.spell)&&impact.life>=0&&impact.life<=spellDefinition(impact.spell).impactLife+.001f);}
 require(g.towerFloor>=0&&g.towerFloor<5&&g.towerRuneMask>=0&&g.towerRuneMask<16&&g.collectedFragments>=0&&g.collectedFragments<=5);
 require(validHeroName(g.heroName));
 require(g.level>=1&&g.level<=100000&&g.xp>=0&&g.xp<experienceForLevel(g.level)&&g.gold>=0&&g.gold<=1000000000000LL&&g.kills>=0&&g.nextGround>=1);
 require(g.merchantArrows>=0&&g.merchantArrows<=MerchantArrowCapacity);
 for(int n:g.attributes)require(n>=0&&n<=1000000);for(int n:g.skillRanks)require(n>=0&&n<=1000000);
 for(float cd:g.weaponSkillCds)require(cd>=0&&cd<=2.f);
 require(g.attributePoints>=0&&g.attributePoints<=1000000&&g.skillPoints>=0&&g.skillPoints<=1000000&&g.hp>=0&&g.hp<=g.maxHp()&&g.mana>=0&&g.mana<=g.maxMana());
 require(g.manaRegenTime>=0&&g.manaRegenTime<=ManaRegenInterval);
 // The serialized vector already records every purchased row. Older DEV
 // inventories can have more than 400 entries and must remain recoverable.
 const auto size=g.bag.size();
 require((size>=InitialBagSlots&&size<=MaxBagSlots&&(size-InitialBagSlots)%BagUpgradeSlots==0)||
         (g.developerSession&&size>=DeveloperBagLimit&&size<=MaxDeveloperBagSlots&&size%BagUpgradeSlots==0)||
         (g.developerSession&&size>=2*BagSize&&size<=MaxEntries&&size%BagSize==0));
 validatePos(g.player);validateAnimation(g.animation);for(auto& i:g.bag)validateItem(i);
 for(int n=0;n<EquipSize;n++){validateItem(g.equipment[n]);require(g.equipment[n].empty()||gearSlot(g.equipment[n].kind)==n);}
 for(int i=0;i<int(g.potionAssigned.size());i++)require(g.potionAssigned[i]==Kind::None||potionSlotFor(g.potionAssigned[i])==i);
 for(auto& b:g.weaponWheel)require(range(b.kind,int(Kind::Count))&&b.tier>=0&&b.tier<=100);
 for(int n=0;n<TreasureCount;n++){const auto& c=g.chests[n];require(c.id==n&&c.location==TreasureLayout[n].location&&c.pos.x==TreasureLayout[n].pos.x&&c.pos.y==TreasureLayout[n].pos.y);for(auto& i:c.loot)validateItem(i);}
 validateGround(g.ground);for(auto& item:g.ground)require(item.id<g.nextGround);
 validateField(g.enemies,g.props,g.forage);validateField(g.forestState.enemies,g.forestState.props,g.forestState.forage);validateField(g.desertState.enemies,g.desertState.props,g.desertState.forage);
 validateField(g.volcanoState.enemies,g.volcanoState.props,g.volcanoState.forage);
 validateField(g.ridgeState.enemies,g.ridgeState.props,g.ridgeState.forage);
 for(float left:g.ridgeMelt)require(left>=0&&left<=ridge::MeltDuration);
 require((!g.inRidge()||g.ridgeCreated)&&g.ridgeLight.fork>=0&&g.ridgeLight.fork<3&&g.ridgeLight.arena>=0&&g.ridgeLight.arena<4);
 validateField(g.marshState.enemies,g.marshState.props,g.marshState.forage);require(!g.inMarsh()||g.marshCreated);
 require(!g.inVolcano()||g.volcanoCreated);require(g.cinders.size()<=MaxHostileShots&&g.fissures.size()<=12);
 auto validateFan=[&](const std::vector<FanBolt>& shots,bool ice){
  require(shots.size()<=MaxHostileShots);
  for(const auto& p:shots){
   validatePos(p.pos);
   require(((ice?g.inRidge():g.inDesert())||g.testSummon(p.owner))&&std::abs(length(p.velocity)-(ice?ShardSpeed:VenomSpeed))<.01f&&
           p.remaining>0&&p.remaining<=HostileFlight&&p.volley>=0&&p.damage>=0&&p.damage<=1000&&
           std::any_of(g.enemies.begin(),g.enemies.end(),[&](const Enemy& e){return e.id==p.owner&&e.type==(ice?ShardHedgehog:SandCobraType);}));
  }
 };
 validateFan(g.venomGlobs,false);validateFan(g.shardBolts,true);
 require(g.volcanoSceneryVersion>=0&&g.volcanoSceneryVersion<=VolcanoSceneryRevision);
 require(g.worldExpansionVersion>=0&&g.worldExpansionVersion<=WorldExpansionRevision);
 for(const auto& b:g.cinders){validatePos(b.pos);require((g.inVolcano()||g.testSummon(b.owner))&&std::abs(length(b.velocity)-7.5f)<.01f&&b.aimRange>=0&&b.aimRange<=7&&b.remaining>0&&b.remaining<=HostileFlight&&b.damage>=0&&b.damage<=1000&&std::any_of(g.enemies.begin(),g.enemies.end(),[&](const Enemy& e){return e.id==b.owner&&Game::volcanoRanged(e.type);}));}
 for(const auto& f:g.fissures){validatePos(f.pos);require((g.inVolcano()||g.testSummon(f.owner))&&f.age>=0&&f.delay>=.9f&&f.delay<=1.5f&&f.age<=f.delay+.651f&&f.damage>=0&&f.damage<=1000&&f.struck==(f.age>=f.delay)&&std::any_of(g.enemies.begin(),g.enemies.end(),[&](const Enemy& e){return e.id==f.owner&&e.alive&&e.type==VolcanoBossType;}));}
 for(int i=0;i<FountainCount;i++){
  const auto validateDrain=[](float drain,bool used){require(drain>=0&&drain<=FountainDrainDuration&&(!drain||used));};
  validateDrain(g.fountainDrain[i],g.fountainUsed[i]);
  validateDrain(g.volcanoFountainDrain[i],g.volcanoFountainUsed[i]);
  validateDrain(g.marshFountainDrain[i],g.marshFountainUsed[i]);
 }
 for(auto& e:g.sounds)require(range(e.cue,int(Cue::Count)));
 require(g.bowRisePerTile>=0&&g.bowRisePerTile<=512);
 for(const auto& arrow:g.arrows){
  const auto& launch=arrow.launch;
  require(isAmmo(arrow.ammunition));
  require(arrow.maxTargets>=1&&arrow.maxTargets<=1000);
  require(arrow.risePerTile>=0&&arrow.risePerTile<=512&&arrow.travelled>=0&&arrow.travelled<=64);
  require(launch.charge==-1||(launch.charge>=0&&launch.charge<=1));
  require(launch.phase>=0&&launch.phase<=1&&launch.moving>=0&&launch.moving<=1&&launch.idleTime>=0);
  require(range(launch.bow,int(Kind::Count))&&archetype(launch.bow)==Kind::Bow);
 }
 require(g.boulders.size()<=MaxBoulders&&g.boulderImpacts.size()<=MaxBoulderImpacts);
 for(const auto& b:g.boulders){
  require((g.location==WorldLocation::Forest||g.testSummon(b.owner))&&b.age>=0&&b.duration>=BoulderMinFlight&&b.duration<=30&&b.age<=b.duration&&b.height>=0&&b.height<=250&&b.startHeight>=0&&b.startHeight<=200&&b.damage>=0&&b.damage<=1000000);
  validatePos(b.origin);validatePos(b.target);validatePos(b.pos);
  require(std::any_of(g.enemies.begin(),g.enemies.end(),[&](const Enemy& e){return e.id==b.owner&&e.type==3&&e.alive;}));
  require(distance(b.pos,b.origin+(b.target-b.origin)*(b.age/b.duration))<.001f);
 }
 for(const auto& b:g.boulderImpacts){validatePos(b.pos);require(b.life>=0&&b.life<=.401f);}
 require(g.heroKnockbackRemaining>=0&&g.heroKnockbackRemaining<=BoulderKnockbackDuration+.00001f&&length(g.heroKnockback)<=BoulderKnockbackDistance+.001f);
 require(!g.knockedBack()||g.location==WorldLocation::Forest||(g.developerSession&&!g.inTower()));
 require(g.heroKnockdownRemaining>=0&&g.heroKnockdownRemaining<=HeroKnockdownDuration+.00001f&&std::abs(g.heroKnockdownFacing)<=7);
 require(g.heroHitReactionRemaining>=0&&g.heroHitReactionRemaining<=HeroHitReactionDuration);
 const float hitDirectionLength=length(g.heroHitDirection);
 if(g.heroHitReactionRemaining>0)
  require(std::abs(hitDirectionLength-1.f)<.001f&&!g.inTower()&&!g.knockedBack()&&!g.dead());
 else require(hitDirectionLength==0);
 require(range(s.intro.phase,6)&&s.intro.line<IntroDialogue.size()&&s.intro.age>=0&&s.intro.time>=0);
 require(range(s.tower.phase,9)&&s.tower.fragments>=0&&s.tower.fragments<=5&&s.tower.line<s.tower.lineCount()&&s.tower.age>=0&&s.tower.time>=0);
 require(!(s.intro.active()&&s.tower.active())&&s.date.size()<=32);
}
inline uint64_t checksum(std::string_view data){uint64_t h=14695981039346656037ULL;for(unsigned char c:data){h^=c;h*=1099511628211ULL;}return h;}
inline std::string encode(Snapshot snapshot){
 // Death animation clocks are transient. Store the landing point in the
 // snapshot only, leaving the live animation and its sound cues intact.
 snapshot.game.settleEnemyDeaths();
 validate(snapshot);
 int version=CurrentVersion;
 Archive payload(false,{},version);payload(snapshot);
 Archive out(false);std::string magic="EMBERFALL-SAVE";size_t size=payload.bytes.size();uint64_t hash=checksum(payload.bytes);out(magic,version,size,hash);out.bytes+=payload.bytes;return out.bytes;
}
inline Snapshot decode(std::string bytes){
 require(bytes.size()<=MaxBytes);
 Archive data(true,std::move(bytes));
 std::string magic;int version=0;size_t size=0;uint64_t hash=0;
 data(magic,version,size,hash);
 require(magic=="EMBERFALL-SAVE"&&version>=1&&version<=CurrentVersion&&size==data.bytes.size()-data.at);
 require(checksum(std::string_view(data.bytes).substr(data.at))==hash);
 data.version=version;
 // Only legacy saves need seeded defaults for the missing chests. Building a
 // whole new forest for every occupied menu slot otherwise just discards it.
 Snapshot result{version<AllChestsVersion?Game{}:Game{Game::RestoreFromSave{}}};
 data(result);require(data.at==data.bytes.size());
 if(version<15){require(range(result.game.selectedSpell,2));result.game.selectedSpell=Spell::None;}
 // Podczas TravelIn świat jest już po drugiej stronie bramy, a numer kwestii należy jeszcze do rozmowy przed podróżą.
 if(result.tower.active()&&result.tower.phase!=TowerPhase::TravelIn){
  if(!result.tower.returning)result.tower.visit=towerVisit(result.game);
  else if(result.tower.fragments==2)result.tower.missingVolcanoShard=result.game.dawnShardUnclaimed(WorldLocation::Volcano);
 }
 if(version<11){
  // Earlier formats did not store the read-only missing-shard dialogue facts.
  size_t oldCount=result.tower.lineCount();if(!result.tower.returning&&result.tower.fragments>=3)oldCount=std::max(oldCount,VolcanoReturnDialogue.size());
  if(result.tower.active()){result.tower.missingDesertShard=result.game.dawnShardUnclaimed(WorldLocation::Desert);result.tower.missingVolcanoShard=result.game.dawnShardUnclaimed(WorldLocation::Volcano);}
  if(result.tower.line<oldCount&&result.tower.line>=result.tower.lineCount())result.tower.line=result.tower.lineCount()-1;
 }
 bool movedCircleChest=false;
 auto& bankChest=result.game.chests[RedPassChestId];
 const bool movedBankChest=bankChest.id==RedPassChestId&&bankChest.location==WorldLocation::Volcano&&
                           bankChest.pos.x==55&&bankChest.pos.y==52;
 if(movedBankChest)bankChest.pos=TreasureLayout[RedPassChestId].pos;
 if(version<46&&result.tower.active()&&!result.tower.returning)result.tower.offerRidge=result.game.canTravelRidge();
 if(version<34&&result.tower.active()&&!result.tower.returning){result.tower.offerMarsh=result.game.canTravelMarsh();}
 if(version<25){
  auto& chest=result.game.chests[ForestCircleChestId];
  if(chest.id==ForestCircleChestId&&chest.location==WorldLocation::Forest&&chest.pos.x==57&&chest.pos.y==57){
   chest.pos=ForestRitualCircle;
   movedCircleChest=true;
  }
 }
 validate(result);
 result.game.consolidateMaterials();
 // Older eruptions could put a delayed flank directly on the central
 // warning. Keep the original warning, including its already struck state.
 auto& fissures=result.game.fissures;
 for(size_t i=fissures.size();i>0;--i){
  const auto& f=fissures[i-1];
  if(f.delay>VarkhorFirstFissure&&std::any_of(fissures.begin(),fissures.end(),[&](const LavaFissure& center){
   return center.owner==f.owner&&center.age==f.age&&center.delay==VarkhorFirstFissure&&
          center.pos.x==f.pos.x&&center.pos.y==f.pos.y;
  }))fissures.erase(fissures.begin()+i-1);
 }
 if(version<43){
  Game& g=result.game;
  for(auto* field:{&g.enemies,&g.forestState.enemies,&g.desertState.enemies,&g.volcanoState.enemies,&g.marshState.enemies})
   for(auto& e:*field){
    const float maxHp=enemyInfo(e.type).health;
    if(e.alive&&e.maxHp!=maxHp){e.hp=(e.hp/e.maxHp)*maxHp;e.maxHp=maxHp;}
   }
 }
 if(version==46&&result.game.ridgeCreated){
  auto& g=result.game;
  const bool active=g.fieldLocation==WorldLocation::Ridge;
  g.addHighlandBeasts(active?g.enemies:g.ridgeState.enemies,active?g.props:g.ridgeState.props);
 }
 if(result.game.ridgeCreated){
  auto& g=result.game;
  const bool active=g.fieldLocation==WorldLocation::Ridge;
  auto& props=active?g.props:g.ridgeState.props;
  auto& residents=active?g.enemies:g.ridgeState.enemies;
  for(auto& p:props)if(p.type==RidgeGate&&distance(p.pos,ridge::Gate+V{-1.6f,-1.6f})<.03f)p.pos=ridge::SolarArch;
  // A save taken mid-fall used to strand the final shard in midair.
  // Only the campaign owl has this fixed landing point.
  for(auto& e:residents)if(!e.alive&&e.type==CopperOwl&&!summonedEnemyId(e.id)&&
      e.owlTarget.x==ridge::Roost.x&&e.owlTarget.y==ridge::Roost.y)e.pos=ridge::Roost;
  // The moving-body solver adds clearance after a collision. Loading
  // a legal pose in that clearance must preserve the exact position.
  auto repair=[](V& p,float radius){
   if(ridge::refugeFoundation(p,radius))ridge::separateRefuge(p,radius);
   if(ridge::bridgePostBlocked(p,radius))ridge::separateBridgePosts(p,radius);
  };
  for(auto& e:residents)if(e.alive){
   repair(e.home,e.radius());
   if(!e.owlOverhead())repair(e.pos,e.radius());
  }
  Game::clearRidgeCrossings(props,residents);
 }
 result.game.expandWorld();result.game.refreshVolcanoScenery();
 if(version<18){
  for(auto realm:{WorldLocation::Forest,WorldLocation::Desert,WorldLocation::Volcano})
   result.game.restoreRegionalEnemies(realm);
 }else if(version<20)result.game.restoreRegionalEnemies(WorldLocation::Volcano,true);
 if(version<24)for(auto realm:{WorldLocation::Forest,WorldLocation::Desert,WorldLocation::Volcano})
  result.game.addRealmDecorations(realm);
 if(version<26)result.game.refreshForestScenery();
 if(version<27)result.game.refreshDesertGroves();
 if(version<33)result.game.restoreDesertReinforcements();
 result.game.restoreFieldPassages(WorldLocation::Desert);
 if(result.game.marshCreated){
  auto& g=result.game;
  const bool current=g.fieldLocation==WorldLocation::Swamp;
  auto& scenery=current?g.props:g.marshState.props;
  const auto& occupants=current?g.enemies:g.marshState.enemies;
  const V visitor=g.inMarsh()?g.player:marsh::Arrival;
  if(version<36){
   g.refreshMarshHuts(scenery,occupants,visitor);
   if(version<35)g.addMarshWorksites(scenery,occupants,visitor);
  }
  if(version<42)g.addMarshLandmarks(scenery,occupants,visitor);
  if(version<45)
   scenery.erase(std::remove_if(scenery.begin(),scenery.end(),[](const Prop& p){return p.type==MarshFerryBoat;}),scenery.end());
  g.addMarshLakeBoats(scenery,occupants,visitor,version>=45);
 }
 result.game.restoreFieldPassages(WorldLocation::Swamp);
 const auto keepHeroClear=[&](V center,float radius){
  if(distance(result.game.player,center)>=radius)return;
  for(V offset:{V{1.5f,0},V{0,1.5f},V{-1.5f,0},V{0,-1.5f}}){
   const V approach=center+offset;
   if(result.game.walkable(approach)){result.game.player=approach;return;}
  }
 };
 for(const auto& chest:result.game.chests){
  const bool movedCircle=movedCircleChest&&chest.id==ForestCircleChestId;
  const bool addedMarshChest=version<37&&chest.location==WorldLocation::Swamp&&chest.id>=MarshFerryChestId;
  if((movedCircle||addedMarshChest||(movedBankChest&&chest.id==RedPassChestId))&&chest.location==result.game.location)keepHeroClear(chest.pos,ChestRadius);
 }
 if(version<38&&result.game.inMarsh())for(V center:marsh::Fountains)keepHeroClear(center,FountainRadius);
 // Old saves only checked the hero's centre against scenery. Keep a legal
 // position bit-exact and repair a newly blocked footprint locally.
 auto& game=result.game;
 if(version<56)game.placeShrines(true);
 if(!game.inTower())repairFooting(game.player,[&](V p){return game.walkable(p);});
 else if(game.towerFloor>=0&&game.towerFloor<TowerFloorCount){
  // Rails on both flights, the hearth and Samir can cover an older save point.
  auto clear=[&](V p){return towerWalkable(p,game.towerFloor,game.charmerVisiting());};
  if(!clear(game.player))repairFooting(game.player,clear);
 }
 // Stairs and Miron moved between versions. The tower geometry
 // is available for every floor, even when this save starts in the wilds.
 for(auto& drop:game.ground)if(drop.location==WorldLocation::MageTower&&!drop.value.empty())
  repairFooting(drop.pos,[&](V at){return towerWalkable(at,drop.floor,game.charmerVisiting());});
 validate(result);
 // Older saves can contain one empty record per previously picked-up item.
 if(version<72)for(auto& e:game.enemies)
  if(e.alive&&e.activeAbility()==EnemyAbility::ShardVolley&&!e.abilityMask&&
     e.abilityAge>=ShardVolley.windup&&e.abilityAge<ShardVolley.windup+ShardVolley.active){
   e.abilityMask=1;game.launchFan(e,e.pos,true,(e.abilityAge-ShardVolley.windup)*ShardSpeed);
  }
 game.discardEmptyGround();
 return result;
}
inline std::string now(){std::time_t t=std::time(nullptr);std::tm local{};
#ifdef _WIN32
 localtime_s(&local,&t);
#else
 localtime_r(&t,&local);
#endif
 std::ostringstream out;out<<std::put_time(&local,"%Y-%m-%d %H:%M");return out.str();}
inline fs::path defaultRoot(){
#ifdef _WIN32
 // Wide API preserves non-ASCII Windows account names.
 wchar_t path[32768]{};DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",path,32768);if(n>0&&n<32768)return fs::path(path)/L"Emberfall"/L"saves";
#endif
 throw Error("Nie można odnaleźć katalogu zapisów użytkownika.");
}
// Serialize the backup and the new game as one operation, even with two
// windows open. The OS releases ownership if a previous instance exited.
struct SaveGuard {
#ifdef _WIN32
 HANDLE mutex=CreateMutexW(nullptr,FALSE,L"Local\\Emberfall.SaveSlots");
 SaveGuard(){
  const auto status=mutex?WaitForSingleObject(mutex,500):WAIT_FAILED;
  if(status==WAIT_OBJECT_0||status==WAIT_ABANDONED)return;
  if(mutex)CloseHandle(mutex);
  throw Error("Trwa inny zapis. Spróbuj ponownie.");
 }
 ~SaveGuard(){ReleaseMutex(mutex);CloseHandle(mutex);}
 SaveGuard(const SaveGuard&)=delete;
 SaveGuard& operator=(const SaveGuard&)=delete;
#endif
 void write(const fs::path& path,const std::string& bytes)const;
};
inline std::string readBytes(const fs::path& path){
 // Hold the same short lock while opening and reading. A Windows file
 // stream would otherwise keep a simultaneous rename from completing.
 const SaveGuard guard{};
 require(fs::is_regular_file(path));
 const auto size=fs::file_size(path);require(size<=MaxBytes);
 std::ifstream in(path,std::ios::binary);if(!in)throw Error("Nie można odczytać zapisu.");
 // A slot can be replaced while the menu opens. Reject both shorter and
 // longer files if the size changed between measuring and opening it.
 std::string bytes(size,'\0');
 if(!in.read(bytes.data(),std::streamsize(size))||in.peek()!=std::char_traits<char>::eof()||in.bad())
  throw Error("Błąd odczytu zapisu.");
 return bytes;
}
inline Snapshot read(const fs::path& path){return decode(readBytes(path));}
inline void SaveGuard::write(const fs::path& path,const std::string& bytes)const{
 // Reserve the staging name atomically. A second instance must never
 // truncate, commit or clean up another writer's pending bytes.
 require(bytes.size()<=MaxBytes);
 fs::path temp;
#ifdef _WIN32
 HANDLE pending;
#else
 std::FILE* pending;
#endif
 for(unsigned i=0;;++i){
  temp=path;temp+=L".tmp-"+std::to_wstring(i);
#ifdef _WIN32
  pending=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
  if(pending!=INVALID_HANDLE_VALUE)break;
  const bool occupied=GetLastError()==ERROR_FILE_EXISTS;
#else
  pending=std::fopen(temp.c_str(),"wbx");
  if(pending)break;
  const bool occupied=errno==EEXIST;
#endif
  if(!occupied||i>=127)throw Error("Nie można przygotować pliku zapisu.");
 }
 try{
#ifdef _WIN32
  DWORD written=0;
  bool ok=WriteFile(pending,bytes.data(),DWORD(bytes.size()),&written,nullptr);
  ok=CloseHandle(pending)&&ok&&written==bytes.size();
#else
  const auto written=std::fwrite(bytes.data(),1,bytes.size(),pending);
  const bool ok=std::fclose(pending)==0&&written==bytes.size();
#endif
  if(!ok)throw Error("Brak miejsca lub błąd zapisu.");
  require(readBytes(temp)==bytes);
#ifdef _WIN32
  if(!MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))throw Error("Nie można zatwierdzić zapisu. Poprzedni plik pozostał na dysku.");
#else
  fs::rename(temp,path);
#endif
 }catch(...){std::error_code ignored;fs::remove(temp,ignored);throw;}
}
inline void atomicWrite(const fs::path& path,const std::string& bytes){SaveGuard{}.write(path,bytes);}
struct Entry {bool exists=false,valid=false,backup=false;std::string date,location,error;int level=0;Difficulty difficulty=Difficulty::Normal;std::string heroName;};
struct Store {
 fs::path root;
 bool developer;
 explicit Store(fs::path folder=defaultRoot(),bool dev=false):root(std::move(folder)),developer(dev){
  if(developer)root/="developer";
 }
 static constexpr int ManualSlots=3,LegacySaveSlot=ManualSlots;
 fs::path path(int slot)const{
  require(slot>=0&&slot<=LegacySaveSlot);
  return slot==LegacySaveSlot?root/"checkpoint.efs":root/("slot-"+std::to_string(slot+1)+".efs");
 }
 // Older releases could record the defeat screen. Keep the raw snapshot
 // readable, but don't offer it as a continuation or rotate it into .bak.
 struct Defeat:Error {Defeat():Error("Bohater poległ. Wybierz inny zapis."){}};
 void validateSlot(const Snapshot& result)const{
  require(result.game.developerSession==developer);
  if(result.game.dead())throw Defeat();
 }
 Snapshot readSlot(const fs::path& file)const{
  auto result=read(file);
  validateSlot(result);
  return result;
 }
 Snapshot load(int slot,bool* backup=nullptr)const{
  if(backup)*backup=false;
  auto file=path(slot);
  try{return readSlot(file);}
  catch(...){
   file+=L".bak";
   if(!fs::exists(file))throw;
   try{
    auto recovered=readSlot(file);
    if(backup)*backup=true;
    return recovered;
   }catch(const Defeat&){throw;}
   catch(const Error&){} // Retain the primary file's diagnosis if the backup is damaged.
   throw;
  }
 }
 Entry inspect(int slot)const{
  Entry entry;
  try{
   const auto file=path(slot);auto backup=file;backup+=L".bak";
   entry.exists=fs::exists(file)||fs::exists(backup);
   if(!entry.exists)return entry;
   auto s=load(slot,&entry.backup);
   entry.valid=true;entry.heroName=s.game.heroName;entry.date=s.date;entry.level=s.game.level;entry.difficulty=s.game.difficulty;
   entry.location=s.intro.active()?"Prolog":s.game.inTower()?"Wieża Eldrina · piętro "+std::to_string(s.game.towerFloor+1):s.game.currentRegion();
  }catch(const Defeat& e){
   entry.exists=true;entry.location="Wyprawa zakończona";entry.error=e.what();
  }catch(...){
   entry.exists=true;entry.location="Zapis niedostępny";entry.error="Zapis jest uszkodzony lub pochodzi z niezgodnej wersji gry.";
  }
  return entry;
 }
 void save(int slot,Snapshot snapshot)const{
  require(slot>=0&&slot<ManualSlots&&snapshot.game.developerSession==developer);
  if(snapshot.game.dead())throw Defeat();
  snapshot.date=now();std::string bytes=encode(std::move(snapshot));fs::create_directories(root);auto target=path(slot);
  const SaveGuard guard{};
  // Only a validated previous save may replace the recovery copy.
  if(fs::exists(target)){
   std::string previous;
   try{previous=readBytes(target);validateSlot(decode(previous));}
   catch(const Error&){previous.clear();}
   // Rotate the exact bytes that passed validation, without reopening the file.
   if(!previous.empty()){auto backup=target;backup+=L".bak";guard.write(backup,previous);}
  }
  guard.write(target,bytes);
 }
};
}
