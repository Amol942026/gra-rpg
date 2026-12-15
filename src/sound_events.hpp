#pragma once
#include <array>
#include "entity_info.hpp"

namespace ember {
enum class Cue {
    Step, Swing, SlimeHit, WolfHit, BoneHit, StoneHit, EnemyFall, Hurt, Death,
    Roll, Dodge, Spell, Potion, Pickup, Equip, Drop, LevelUp, Victory,
    EnemyAttack, Ui, Reject, BowShot,
    ChestOpen, WeaponEquip, ChitinHit, FireHit, BeastAttack, StoneAttack,
    MagicAttack, VenomCast, CopperWave, ObsidianCleave, FireBreath,
    BoneAttack, ChitinAttack, SerpentAttack, ReptileAttack, WoodAttack, ArmoredAttack, BladeAttack, HeavySwing,
    FireballCast, FireballImpact, TeleportArrival, BowDraw,
    IceCast, IceImpact, LightningCast, LightningImpact, SpellLearn,
    SporekinAttack, SporekinHit, SporekinFall,
    DuneEyeAttack, DuneEyeHit, DuneEyeFall,
    CinderhornAttack, CinderhornHit, CinderhornFall, SpearThrust, SpearImpact,
    BriarSpearThrust, BriarSpearImpact, OasisSpearThrust, OasisSpearImpact,
    BasaltSpearThrust, BasaltSpearImpact, DawnSpearThrust, DawnSpearImpact,
    PowerSword, PowerAxe, PowerDagger, PowerSpear, PowerBow, CinderhornCharge,
    LandSlime, LandBeast, LandBone, LandStone, LandWood, LandShell, LandSand, LandEmber,
    SlimeVoiceAttack, SlimeVoiceHit, SlimeVoiceFall,
    WolfVoiceAttack, WolfVoiceHit, WolfVoiceFall,
    SkeletonVoiceAttack, SkeletonVoiceHit, SkeletonVoiceFall,
    StoneGuardianVoiceAttack, StoneGuardianVoiceHit, StoneGuardianVoiceFall,
    BoarVoiceAttack, BoarVoiceHit, BoarVoiceFall,
    ForestSpiderVoiceAttack, ForestSpiderVoiceHit, ForestSpiderVoiceFall,
    ForestBanditVoiceAttack, ForestBanditVoiceHit, ForestBanditVoiceFall,
    TreantVoiceAttack, TreantVoiceHit, TreantVoiceFall,
    AmberScorpionVoiceAttack, AmberScorpionVoiceHit, AmberScorpionVoiceFall,
    CopperScarabVoiceAttack, CopperScarabVoiceHit, CopperScarabVoiceFall,
    SandCobraVoiceAttack, SandCobraVoiceHit, SandCobraVoiceFall,
    LivingDuneVoiceAttack, LivingDuneVoiceHit, LivingDuneVoiceFall,
    SlagCrawlerVoiceAttack, SlagCrawlerVoiceHit, SlagCrawlerVoiceFall,
    LavaSalamanderVoiceAttack, LavaSalamanderVoiceHit, LavaSalamanderVoiceFall,
    FireImpVoiceAttack, FireImpVoiceHit, FireImpVoiceFall,
    AshWraithVoiceAttack, AshWraithVoiceHit, AshWraithVoiceFall,
    ObsidianSentinelVoiceAttack, ObsidianSentinelVoiceHit, ObsidianSentinelVoiceFall,
    EmberDrakeVoiceAttack, EmberDrakeVoiceHit, EmberDrakeVoiceFall,
    VarkhorVoiceAttack, VarkhorVoiceHit, VarkhorVoiceFall,
    SlimeDying,WolfDying,SkeletonDying,StoneGuardianDying,
    BoarDying,ForestSpiderDying,ForestBanditDying,TreantDying,
    AmberScorpionDying,CopperScarabDying,SandCobraDying,LivingDuneDying,
    SlagCrawlerDying,LavaSalamanderDying,FireImpDying,AshWraithDying,
    ObsidianSentinelDying,EmberDrakeDying,VarkhorDying,SporekinDying,
    DuneEyeDying,CinderhornDying,
    OwlFlyby,OwlRelease,
    JackalAttack,JackalHit,JackalFall,JackalDying,
    GlassReaperAttack,GlassReaperHit,GlassReaperFall,GlassReaperDying,
    PeatToadAttack,PeatToadHit,PeatToadFall,PeatToadDying,
    MarshLeechAttack,MarshLeechHit,MarshLeechFall,MarshLeechDying,
    ReedWispAttack,ReedWispHit,ReedWispFall,ReedWispDying,
    BellKeeperAttack,BellKeeperHit,BellKeeperFall,BellKeeperDying,
    SlateIbexAttack,SlateIbexHit,SlateIbexFall,SlateIbexDying,
    EclipseMothAttack,EclipseMothHit,EclipseMothFall,EclipseMothDying,
    OwlHit,OwlFall,
    FrostLynxAttack,FrostLynxHit,FrostLynxFall,FrostLynxDying,
    ShardHedgehogAttack,ShardHedgehogHit,ShardHedgehogFall,ShardHedgehogDying,
    BoarRush,GuardianThrow,GuardianCrash,DunePrison,
    VarkhorEruption,VarkhorFissure,KeeperToll,KeeperRoots,
    IbexRush,LynxPounce,LunarPollen,ShardVolley,
    OwlStorm,OwlVortex,OwlStagger,ImpBurst,
    WraithBurst,
    FountainHealth, FountainMana, TowerRenewal, StairsUp, StairsDown,
    MerchantBuy, MerchantSell, TeleportCast, PauseHover,
    FireRainCast, FireRainWave, StoneSkinCast, FuryCast,
    FireballHit, IceHit, LightningHit, FireRainHit,
    Count
};
// Keep the cue IDs read from previous saves. The first 22 species used two
// different ranges of gestures, followed by a contiguous set of death cries.
static_assert(int(Cue::SlimeDying)-int(Cue::SlimeVoiceAttack)==3*SporekinType);
static_assert(int(Cue::OwlFlyby)-int(Cue::SlimeDying)==CinderhornType+1);
static_assert(int(Cue::CinderhornFall)-int(Cue::SporekinAttack)+1==3*RegionalEnemyTypeCount);
static_assert(int(Cue::OwlRelease)==163);
struct EnemyVoice { Cue attack,hit,fall,dying; };
inline constexpr EnemyVoice regionalVoices[]={
    {Cue::JackalAttack,Cue::JackalHit,Cue::JackalFall,Cue::JackalDying},
    {Cue::GlassReaperAttack,Cue::GlassReaperHit,Cue::GlassReaperFall,Cue::GlassReaperDying},
    {Cue::PeatToadAttack,Cue::PeatToadHit,Cue::PeatToadFall,Cue::PeatToadDying},
    {Cue::MarshLeechAttack,Cue::MarshLeechHit,Cue::MarshLeechFall,Cue::MarshLeechDying},
    {Cue::ReedWispAttack,Cue::ReedWispHit,Cue::ReedWispFall,Cue::ReedWispDying},
    {Cue::BellKeeperAttack,Cue::BellKeeperHit,Cue::BellKeeperFall,Cue::BellKeeperDying},
    {Cue::SlateIbexAttack,Cue::SlateIbexHit,Cue::SlateIbexFall,Cue::SlateIbexDying},
    {Cue::EclipseMothAttack,Cue::EclipseMothHit,Cue::EclipseMothFall,Cue::EclipseMothDying},
    {Cue::OwlFlyby,Cue::OwlHit,Cue::OwlFall,Cue::OwlRelease},
    {Cue::FrostLynxAttack,Cue::FrostLynxHit,Cue::FrostLynxFall,Cue::FrostLynxDying},
    {Cue::ShardHedgehogAttack,Cue::ShardHedgehogHit,Cue::ShardHedgehogFall,Cue::ShardHedgehogDying}
};
static_assert(sizeof(regionalVoices)/sizeof(*regionalVoices)==EnemyTypeCount-DuneJackalType);
inline constexpr EnemyVoice enemyVoice(int type){
    if(type<0||type>=EnemyTypeCount)return {Cue::EnemyAttack,Cue::StoneHit,Cue::EnemyFall,Cue::EnemyFall};
    if(type>=DuneJackalType)return regionalVoices[type-DuneJackalType];
    const int first=type>=SporekinType?int(Cue::SporekinAttack)+(type-SporekinType)*3:
                                         int(Cue::SlimeVoiceAttack)+type*3;
    return {Cue(first),Cue(first+1),Cue(first+2),Cue(int(Cue::SlimeDying)+type)};
}
inline constexpr Cue enemyAttackCue(int type){return enemyVoice(type).attack;}
inline constexpr Cue enemyHitCue(int type){return enemyVoice(type).hit;}
inline constexpr Cue enemyFallCue(int type){return enemyVoice(type).fall;}
inline constexpr Cue enemyDyingCue(int type){return enemyVoice(type).dying;}

// Derive mix categories from the same data used by the game. A new voice
// must never suppress a different species' hit or interrupt its last cry.
inline constexpr auto enemySoundRoles=[]{
    std::array<unsigned char,int(Cue::Count)> roles{};
    for(int t=0;t<EnemyTypeCount;t++){
        const auto v=enemyVoice(t);
        roles[int(v.attack)]=1;roles[int(v.fall)]=2;roles[int(v.dying)]=3;
    }
    return roles;
}();
inline constexpr unsigned enemySoundRole(Cue cue){
    return unsigned(cue)<enemySoundRoles.size()?enemySoundRoles[int(cue)]:0;
}
inline constexpr bool enemyDyingCue(Cue cue){return enemySoundRole(cue)==3;}
inline constexpr bool spellHitCue(Cue cue){return cue>=Cue::FireballHit&&cue<=Cue::FireRainHit;}
inline constexpr bool enemyAttackSound(Cue cue){return enemySoundRole(cue)==1;}
inline constexpr bool enemyLandingCue(Cue cue){
    return cue==Cue::EnemyFall||(cue>=Cue::LandSlime&&cue<=Cue::LandEmber)||enemySoundRole(cue)==2;
}
struct SoundEvent { Cue cue; float x,y; };
}
