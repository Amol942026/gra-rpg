#pragma once
#include <tuple>
#include "../src/music_blend.hpp"

int cueCount(const Game& g,Cue cue){return int(std::count_if(g.sounds.begin(),g.sounds.end(),[cue](auto e){return e.cue==cue;}));}
void spellSoundTests(){
    using S=Spell;
    for(auto [spell,cast]:{std::pair{S::Fireball,Cue::FireballCast},{S::IceShard,Cue::IceCast},
                           {S::LightningOrb,Cue::LightningCast},{S::FireRain,Cue::FireRainCast},
                           {S::StoneSkin,Cue::StoneSkinCast},{S::Fury,Cue::FuryCast}}){
        Game g=emptyArena();g.learnedSpells=AllSpells;g.chooseSpell(spell);g.mana=0;
        check(!g.spell({3,0})&&g.sounds.size()==1&&cueCount(g,Cue::Reject)==1,"no cast cue without enough mana");
        g.sounds.clear();g.mana=100;
        check(g.spell({3,0})&&g.sounds.size()==1&&cueCount(g,cast)==1,"each spell has its own sound at cast time");
        check(!g.spell({3,0})&&g.sounds.size()==1,"cooldown cannot replay a cast");
    }
    for(auto [spell,burst,contact]:{std::tuple{S::Fireball,Cue::FireballImpact,Cue::FireballHit},
                                   {S::IceShard,Cue::IceImpact,Cue::IceHit},
                                   {S::LightningOrb,Cue::LightningImpact,Cue::LightningHit}}){
        Game g=emptyArena();g.learnedSpells=AllSpells;g.chooseSpell(spell);
        g.enemies.push_back({1,0,{18,15},{18,15},1000,1000});
        check(g.spell({4,0})&&g.chooseSpell(S::Fury),"switch selection while projectile is airborne");
        g.updateFireballs(2);
        check(g.enemies.front().hp<1000&&cueCount(g,burst)==1&&cueCount(g,contact)==1,
              "projectile keeps its element through impact");
        g.sounds.clear();
        g.explode({27,15},25,false,spell);
        check(g.sounds.size()==1&&cueCount(g,burst)==1,"empty terrain plays only the detonation");
        g.sounds.clear();
        g.enemies.push_back({2,0,{18.4f,15},{18.4f,15},1,1});
        g.explode({18.4f,15},25,false,spell);
        check(!g.enemies[1].alive&&cueCount(g,contact)==1&&g.sounds.back().cue==contact&&g.sounds.back().x==18.4f,
              "one contact accent for the group at the closest victim, including lethal damage");
    }
    Game g=emptyArena();g.learnedSpells=AllSpells;g.chooseSpell(S::FireRain);g.mana=100;
    g.enemies.push_back({3,CopperOwl,{18,15},{18,15},1000,1000});
    g.enemies[0].owlFlight=ridge::Flight::Storm;g.enemies[0].owlTarget=g.player;
    check(g.enemies[0].highOwl()&&g.spell({3,0}),"rain above an immune owl");
    g.advanceAdvancedMagic(.49f);
    check(g.sounds.size()==1&&cueCount(g,Cue::FireRainCast)==1,"rain has no early impact");
    g.advanceAdvancedMagic(.02f);
    check(cueCount(g,Cue::FireRainWave)==1&&!cueCount(g,Cue::FireRainHit),"immune targets do not confirm a hit");
    g.enemies.push_back({4,0,{18,15},{18,15},1000,1000});
    g.enemies.push_back({5,0,{19,15},{19,15},1000,1000});
    g.advanceAdvancedMagic(1.2f);
    g.enemies.clear();g.advanceAdvancedMagic(1.f);
    check(cueCount(g,Cue::FireRainWave)==4&&cueCount(g,Cue::FireRainHit)==2&&!cueCount(g,Cue::FireballImpact),
          "rain plays four waves, with one contact for each wave that damaged enemies");
}
void audioEventTests() {
    spellSoundTests();
    Game g=emptyArena();check(g.sounds.empty(),"new expedition does not play phantom loot sounds");
    g.attack();check(cueCount(g,Cue::Swing)==1,"swing emits even when attack misses");
    g.attack();check(cueCount(g,Cue::Swing)==1,"cooldown does not repeat swing audio");
    g.sounds.clear();g.startRoll({1,0});
    for(int i=0;i<8;i++)g.update(.05f,{},false);
    check(cueCount(g,Cue::Roll)==1&&cueCount(g,Cue::Step)==0,"roll emits once without walking footsteps");
    g.sounds.clear();for(int i=0;i<20;i++)g.update(.05f,{1,0},false);
    check(cueCount(g,Cue::Step)>=2&&cueCount(g,Cue::Step)<=3,"footsteps follow the two visible foot contacts per gait cycle");
    g.sounds.clear();for(int i=0;i<20;i++)g.update(.05f,{},false);
    check(g.sounds.empty(),"idle does not create footsteps");
    g.player={MapWalkMax,15};g.sounds.clear();for(int i=0;i<20;i++)g.update(.05f,{1,0},false);
    check(g.sounds.empty(),"blocked movement is silent");
    for(int fps:{30,60,120})for(bool run:{false,true}){
        Game steps=emptyArena();steps.player={30,30};
        for(int frame=0;frame<fps*2;frame++){
            float before=steps.animation.phase;steps.sounds.clear();steps.update(1.f/fps,{1,0},false,run);
            bool contact=steps.animation.phase<before||int(steps.animation.phase*2)>int(before*2);
            check(cueCount(steps,Cue::Step)==int(contact),"walk and run emit one footstep exactly at each animated contact at 30/60/120 Hz");
        }
    }
    Game p=emptyArena();p.hp=25;p.use({Place::Bag,0});
    check(cueCount(p,Cue::Potion)==1,"successful potion emits bubbling sound");
    p.use({Place::Bag,0});check(cueCount(p,Cue::Potion)==1,"failed potion use is silent");
    p.sounds.clear();p.transfer({Place::Bag,2},{Place::Equip,2});
    check(cueCount(p,Cue::Equip)==1,"equipping emits gear sound");
    const int picked=p.stowTarget().index;
    p.sounds.clear();p.addGround(item(Kind::Gold),p.player);p.transfer({Place::Ground,p.ground.back().id},{Place::Bag,10});
    check(cueCount(p,Cue::Pickup)==1,"ground to backpack emits pickup");
    p.sounds.clear();p.drop({Place::Bag,picked},p.player);
    check(cueCount(p,Cue::Drop)==1,"dropping emits impact");
    p.sounds.clear();p.transfer({Place::Bag,0},{Place::Equip,0});
    check(p.sounds.empty(),"rejected inventory transfer emits no success sound");
    for(int type=0;type<4;type++){
        Game e=emptyArena();Enemy enemy{0,type,{15,15},{15,15},1,1};
        e.hit(enemy,10);
        check(cueCount(e,enemyHitCue(type))==1,"a lethal hit still plays the enemy's impact sound");
        check(cueCount(e,Cue::Victory)==int(type==3)&&cueCount(e,enemyFallCue(type))==0,
              "the boss reward still cues on defeat while impacts wait for the terrain");
        auto count=e.sounds.size();e.hit(enemy,10);check(e.sounds.size()==count,"dead enemies cannot emit repeated deaths");
    }
    Game level=emptyArena();level.xp=experienceForLevel(1)-1;Enemy enemy{0,0,{15,15},{15,15},1,1};level.hit(enemy,5);
    check(cueCount(level,Cue::LevelUp)==1,"level advancement emits fanfare");
    Game spell=emptyArena();spell.spell();check(cueCount(spell,Cue::FireballCast)==1&&cueCount(spell,Cue::Spell)==0,"fireball launch uses its own flame gesture");
    spell.sounds.clear();spell.spell();check(spell.sounds.empty(),"magic cooldown does not repeat sound");
    spell.explode({18,15},20);check(cueCount(spell,Cue::FireballImpact)==1,"fireball impact emits an explosion even when it hits terrain or expires");
    Game bow=emptyArena();bow.equipment[0]=item(Kind::Bow);
    check(bow.beginBow({1,0})&&!bow.beginBow({1,0})&&cueCount(bow,Cue::BowDraw)==0&&cueCount(bow,Cue::BowShot)==0,"taking the arrow from the quiver makes no string or release sound");
    const int nockFrames=int(std::lround(BowNockDuration*60));
    for(int i=1;i<nockFrames;i++)bow.update(1.f/60,{},false);
    check(cueCount(bow,Cue::BowDraw)==0,"the string stays silent until the nock arrives");
    bow.update(1.f/60,{},false);
    check(cueCount(bow,Cue::BowDraw)==1&&cueCount(bow,Cue::BowShot)==0,"tension starts once on the transition from nocking to pulling");
    for(int i=0;i<40;i++)bow.update(.05f,{},false);
    check(cueCount(bow,Cue::BowDraw)==1,"fully drawn bow does not restart a looping tension sound");
    bow.sounds.clear();bow.releaseBow();check(cueCount(bow,Cue::BowShot)==1&&cueCount(bow,Cue::BowDraw)==0,"release emits only the separate arrow shot");
    bow.attackCd=0;bow.beginBow({1,0});bow.sounds.clear();bow.cancelBow();check(bow.sounds.empty()&&!bow.bowDrawing,"cancelling a bow never invents a release sound");
    for(auto& value:bow.bag)if(value.kind==Kind::Arrow)value={};bow.sounds.clear();
    check(!bow.beginBow({1,0})&&cueCount(bow,Cue::BowDraw)==0,"empty quiver cannot play string tension");
    Game portal=emptyArena();portal.enterMageTower();portal.dawnQuest=DawnQuest::AtTower;portal.player=MagePosition;portal.collectedFragments=1;
    check(portal.travelToDesert()&&cueCount(portal,Cue::TeleportArrival)==1,"desert arrival emits a portal burst at the destination");
    portal.sounds.clear();check(!portal.travelToDesert()&&portal.sounds.empty(),"rejected or repeated travel cannot replay the portal burst");
    portal.player=DesertPortal;check(portal.useDesertPortal()&&cueCount(portal,Cue::TeleportArrival)==1,"return to the tower has its own arrival burst");
    portal.sounds.clear();portal.player=MagePosition;portal.desertBossDead=true;
    check(portal.travelToVolcano()&&cueCount(portal,Cue::TeleportArrival)==1,"volcanic arrival uses the dedicated portal sound");
    portal.sounds.clear();portal.player=VolcanoPortal;
    check(portal.useVolcanoPortal()&&cueCount(portal,Cue::TeleportArrival)==1,"return from the volcano plays arrival exactly once");
    Game hurt=emptyArena();hurt.enemies.push_back({0,0,{15.2f,15},{15.2f,15},100,100});
    hurt.enemies[0].windup=.01f;hurt.update(.02f,{},false);
    check(cueCount(hurt,Cue::Hurt)==1&&hurt.hitReactionProgress()==0&&hurt.heroHitDirection.x<-.99f,
          "enemy impact emits player hurt and starts a lean away from the attacker");
    hurt.sounds.clear();hurt.hp=1;hurt.enemies[0].windup=.01f;hurt.update(.02f,{},false);
    check(cueCount(hurt,Cue::Death)==1&&cueCount(hurt,Cue::Hurt)==0&&hurt.hitReactionProgress()<0,
          "lethal impact clears the hit reaction and emits death instead of duplicate hurt");
    hurt.update(.02f,{},false);check(cueCount(hurt,Cue::Death)==1,"death audio does not loop");
    Game dodge=emptyArena();dodge.enemies.push_back({0,0,{15.2f,15},{15.2f,15},100,100});
    dodge.startRoll({1,0});dodge.enemies[0].windup=.01f;dodge.update(.02f,{},false);
    check(cueCount(dodge,Cue::Dodge)==1&&cueCount(dodge,Cue::Hurt)==0&&dodge.hitReactionProgress()<0,
          "protected roll emits dodge without hurt or recoil");

    const V hitPosition{15,15};
    auto meleeHit=[hitPosition](V away){
        Game arena=emptyArena();
        arena.player=hitPosition;
        const V foe=arena.player-away;
        arena.enemies.push_back({0,0,foe,foe,100,100});
        arena.enemies.front().windup=.01f;
        arena.enemies.front().attack=2;
        arena.update(.02f,{},false);
        return arena;
    };
    const V away=normalized(V{1,1});
    for(float rate:{30.f,60.f,120.f}){
        Game reacting=meleeHit(away);
        const V facingBefore=reacting.facing;
        check(reacting.hitReactionProgress()==0&&distance(reacting.heroHitDirection,away)<.0001f&&!reacting.knockedBack(),
              "ordinary melee starts a directed reaction without the boulder control lock");
        Game walking=reacting,walkControl=reacting;
        walkControl.clearHeroHitReaction();
        walking.update(1/rate,{1,0},false);walkControl.update(1/rate,{1,0},false);
        check(walking.hitReactionProgress()>0&&walking.player.x>hitPosition.x&&distance(walking.player,walkControl.player)==0,
              "the lean leaves the first walking step unchanged");
        bool planted=distance(reacting.player,hitPosition)==0;
        for(int frame=0;frame<int(rate*HeroHitReactionDuration)+1;frame++){
            reacting.update(1/rate,{},false);
            planted&=distance(reacting.player,hitPosition)==0;
        }
        check(planted&&distance(reacting.facing,facingBefore)==0&&
              reacting.hitReactionProgress()<0&&cueCount(reacting,Cue::Step)==0,
              "idle hit keeps the hero planted throughout the lean at 30, 60 and 120 Hz");
    }
    Game travel=meleeHit({1,0});travel.activateField(WorldLocation::Desert);
    check(travel.hitReactionProgress()<0&&length(travel.heroHitDirection)==0,
          "travelling to another realm clears the temporary hit reaction");
    Game bounded=emptyArena();for(int i=0;i<1000;i++)bounded.sound(Cue::Step,bounded.player);
    check(bounded.sounds.size()==64,"unconsumed sound queue is bounded");
    Game chest;chest.player=chest.chests[0].pos+V{1,0};
    check(chest.openChest(chest.chests[0].id)&&cueCount(chest,Cue::ChestOpen)==1&&cueCount(chest,Cue::Ui)==0,"opening a real treasure chest emits latch and hinge instead of a button click");
    check(chest.openNearestChest()&&cueCount(chest,Cue::ChestOpen)==1,"repeated input on the visible loot panel cannot double the hinge");
    chest.closeCorpse();
    check(chest.openNearestChest()&&cueCount(chest,Cue::ChestOpen)==1,"reopening a loot panel cannot unlatch the same lid twice");
    chest.sounds.clear();chest.player={1,1};check(!chest.openChest(chest.chests[0].id)&&chest.sounds.empty(),"out-of-range chest interaction cannot emit a success sound");
    Game visit;
    for(auto realm:{WorldLocation::Desert,WorldLocation::Volcano,WorldLocation::Swamp}){
        visit.activateField(realm);
        for(int id=0;id<FountainCount;id++){
            visit.sounds.clear();visit.player=visit.fountains()[id]+V{1,0};
            visit.mana=visit.maxMana();visit.hp=visit.maxHp();
            check(!visit.useFountain(id)&&visit.sounds.empty(),"full resource does not play a fountain");
            visit.mana=visit.hp=1;
            check(visit.useNearestFountain()&&visit.sounds.size()==1&&
                  cueCount(visit,id==0?Cue::FountainMana:Cue::FountainHealth)==1,"active spring plays the matching resource cue once");
            visit.mana=visit.hp=1;
            check(!visit.useFountain(id)&&visit.sounds.size()==1,"a spent fountain stays quiet");
        }
    }
    visit.enterMageTower();visit.dawnQuest=DawnQuest::AtTower;
    visit.player=towerFurnishings(0)[7].pos+V{1,0};
    check(visit.restAtTower(7)&&cueCount(visit,Cue::TowerRenewal)==1,"the combined tower spring has a separate renewal sound");
    visit.sounds.clear();
    check(!visit.climbTower(-1)&&visit.sounds.empty(),"absent stairs stay quiet");
    for(int dir:{1,-1}){
        visit.player=towerStairApproach(dir);
        check(visit.climbTower(dir)&&visit.sounds.size()==1&&cueCount(visit,dir==1?Cue::StairsUp:Cue::StairsDown)==1&&
              distance(visit.player,{visit.sounds[0].x,visit.sounds[0].y})==0,"stone steps follow the floor change and play at the new listener position");
        visit.sounds.clear();
    }
    visit.towerFloor=MerchantFloor;visit.player=MerchantPosition+V{-1,0};visit.gold=1000;
    check(visit.buyMerchantItem(0,3)==TradeResult::Success&&cueCount(visit,Cue::MerchantBuy)==1,"one purchase sound for a stack");
    check(visit.sellMerchantItem({Place::Bag,0},2)==TradeResult::Success&&cueCount(visit,Cue::MerchantSell)==1&&visit.sounds.size()==2,"sale pays out once without an inventory pickup");
    visit.sounds.clear();visit.gold=0;
    check(visit.buyMerchantItem(0)==TradeResult::NotEnoughGold&&visit.sellMerchantItem({})!=TradeResult::Success&&
          cueCount(visit,Cue::Reject)==2&&visit.sounds.size()==2,"failed trades never emit a payment");
    Game weapon=emptyArena();weapon.bag[12]=item(Kind::Bow);weapon.transfer({Place::Bag,12},{Place::Equip,0});
    check(cueCount(weapon,Cue::WeaponEquip)==1&&cueCount(weapon,Cue::Equip)==0,"changing a weapon emits a distinct draw and fastening sound");
    std::array<bool,int(Cue::Count)> enemyCues{};
    for(int type=0;type<EnemyTypeCount;type++){
        for(Cue cue:{enemyAttackCue(type),enemyHitCue(type),enemyFallCue(type),enemyDyingCue(type)}){
            check(!enemyCues[int(cue)],"no two species or events share an enemy sound");
            enemyCues[int(cue)]=true;
        }
        check(enemyAttackSound(enemyAttackCue(type))&&enemyLandingCue(enemyFallCue(type))&&
              enemyDyingCue(enemyDyingCue(type))&&!enemyLandingCue(enemyHitCue(type)),"attacks, cries and ground impacts retain separate mixer categories");
        Game hit=emptyArena();Enemy target{0,type,{15,15},{15,15},10000,10000};hit.hit(target,10);
        check(cueCount(hit,enemyHitCue(type))==1,"all enemy species emit their assigned material impact");
        Game attack=emptyArena();attack.enemies.push_back({0,type,{15.2f,15},{15.2f,15},100,100});if(type==CopperOwl){
            attack.enemies[0].owlCooldown=0;
            attack.update(.01f,{},false);
            check(attack.enemies[0].owlFlight==ridge::Flight::Rise&&cueCount(attack,Cue::OwlFlyby)==0,"the owl rises silently before the warning");
            for(int frame=0;frame<84;frame++)attack.update(.02f,{},false);
            check(cueCount(attack,Cue::OwlFlyby)==1,"one wing whistle precedes the dive");
            continue;
        }
        attack.update(.01f,{},false);
        check(cueCount(attack,enemyAttackCue(type))==0&&attack.enemies[0].windup>0,"ordinary attack sound waits for the actual strike instead of playing during preparation");
        for(int frame=0;frame<2+int(meleeWindup(type)/.02f);frame++)attack.update(.02f,{},false);
        check(cueCount(attack,enemyAttackCue(type))==1,"all enemy species emit one physical attack sound at their strike");
    }
    // Exercise the same windup / release transitions used by the game. A
    // cancelled windup should never sound like a successful ability.
    auto abilityCue=[&](Cue cue){
        check(!enemyCues[int(cue)],"each ability has a distinct sound separate from ordinary attacks");
        enemyCues[int(cue)]=true;
    };
    struct Cast {int type; Cue cue;};
    const Cast casts[]={{CopperScarabType,Cue::CopperWave},{SandCobraType,Cue::VenomCast},
                        {ObsidianSentinelType,Cue::ObsidianCleave},{EmberDrakeType,Cue::FireBreath},
                        {BellKeeper,Cue::KeeperToll},{BellKeeper,Cue::KeeperRoots},
                        {EclipseMoth,Cue::LunarPollen},{ShardHedgehog,Cue::ShardVolley}};
    for(auto [type,cue]:casts){
        abilityCue(cue);
        Game arena=emptyArena();arena.location=enemyInfo(type).realm;
        // Keep both actors on dry, open ground in their own realm.
        if(type==BellKeeper)arena.player=marsh::Arrival;
        if(arena.inRidge())arena.player=ridge::Arena;
        const V at=arena.player+V{2,0};
        Enemy e{1,type,at,at,2500,2500};
        e.abilityCd=0;e.keeperRootsCd=cue==Cue::KeeperRoots?0:30;
        check(arena.prepareEnemyAbility(e,.01f,true,2),"ready enemy starts casting in its own realm");
        check(e.keeperRootsCasting==(cue==Cue::KeeperRoots),"roots require a dry target and a ready separate cooldown");
        const auto spec=e.abilityProfile();
        auto advance=[&](float dt){arena.advanceEnemyAbility(e,dt,e.pos,arena.player,false,0);};
        advance(spec.windup-.02f);
        check(arena.sounds.empty(),"ability preparation is silent until the release");
        advance(.04f);
        check(cueCount(arena,cue)==1,"each special cast emits its own sound at release");
        advance(spec.duration());
        check(cueCount(arena,cue)==1&&cueCount(arena,enemyAttackCue(type))==0,"pulses do not repeat or layer an ordinary attack");
    }
    const Cast charges[]={{BoarType,Cue::BoarRush},{CinderhornType,Cue::CinderhornCharge},
                          {SlateIbex,Cue::IbexRush},{FrostLynx,Cue::LynxPounce}};
    for(auto [type,cue]:charges){
        abilityCue(cue);
        Game arena=emptyArena();arena.location=enemyInfo(type).realm;
        // The forest fixture at (15,15) is over the cliff on the ridge.
        if(arena.inRidge())arena.player=ridge::Arena;
        const V start=arena.player+V{3.8f,0};
        Enemy e{1,type,start,start,2500,2500};e.boarChargeCd=0;
        check(arena.enemyPositionClear(start,e.radius())&&arena.canSeePlayer(e),"charge audio uses a legal approach");
        check(arena.prepareCharge(e,.01f,true,3.8f)&&arena.sounds.empty(),"a bracing creature waits for launch");
        arena.advanceCharge(e,chargeProfile(type).windup,arena.player,arena.player,false,0);
        arena.advanceCharge(e,.01f,arena.player,arena.player,false,0);
        check(e.boarCharges==1&&cueCount(arena,cue)==1,"each charge emits one species-specific launch");
    }
    for(Cue cue:{Cue::GuardianThrow,Cue::GuardianCrash,Cue::DunePrison,Cue::VarkhorEruption,
                 Cue::VarkhorFissure,Cue::OwlStorm,Cue::OwlVortex,Cue::OwlStagger,Cue::ImpBurst,Cue::WraithBurst})abilityCue(cue);
    {
        Game arena=emptyArena();
        Enemy e{1,StoneGuardianType,{19,15},{19,15},2500,2500};e.boulderCd=0;
        arena.updateGuardianThrow(e,.01f,true,4);
        check(cueCount(arena,Cue::GuardianThrow)==0,"a raised stone has not yet been thrown");
        arena.updateGuardianThrow(e,BoulderWindup,true,4);
        check(cueCount(arena,Cue::GuardianThrow)==1&&cueCount(arena,Cue::GuardianCrash)==0,"the sound follows the stone leaving the hand");
        arena.updateBoulders(1.f,arena.player);
        check(cueCount(arena,Cue::GuardianCrash)==1,"the boulder lands with its own impact");
    }
    {
        Game arena=emptyArena();arena.location=WorldLocation::Desert;
        Enemy e{1,DesertBossType,{19,15},{19,15},2500,2500};
        arena.imprisonInSand(e);
        check(cueCount(arena,Cue::DunePrison)==1,"the sand prison sounds when the hero is bound");
    }
    {
        Game arena=emptyArena();arena.location=WorldLocation::Volcano;
        Enemy e{1,VolcanoBossType,{19,15},{19,15},2500,2500};e.eruptionCd=0;
        arena.prepareEruption(e,.01f,true);
        check(cueCount(arena,Cue::VarkhorEruption)==1&&cueCount(arena,Cue::VarkhorFissure)==0,"Varkhor warns before the fissures open");
        arena.updateVolcanoAttacks(VarkhorFirstFissure+.01f,arena.player,false,0);
        check(cueCount(arena,Cue::VarkhorFissure)==1,"the first fissure sounds on impact");
        arena.updateVolcanoAttacks(.3f,arena.player,false,0);
        check(cueCount(arena,Cue::VarkhorFissure)==3,"the two side fissures follow the first");
    }
    for(int type:{FireImpType,AshWraithType}){
        Game arena=emptyArena();arena.location=WorldLocation::Volcano;
        arena.enemies.push_back({1,type,{17,15},{17,15},2500,2500});
        arena.launchCinder(arena.enemies.front());
        arena.updateVolcanoAttacks(.5f,arena.player,false,0);
        check(cueCount(arena,enemyAttackCue(type))==1&&cueCount(arena,type==FireImpType?Cue::ImpBurst:Cue::WraithBurst)==1&&
              !cueCount(arena,Cue::FireballImpact),"enemy projectiles use their own launch and impact sounds");
    }
    for(int fps:{30,60,120}){
        MusicBlend blend;
        for(int target:{1,2,3,4,5,0}){
            bool headroom=true;for(int frame=0;frame<fps*3;frame++){blend.update(1.f/fps,target);float sum=0;for(float weight:blend.weights)sum+=weight;headroom&=std::abs(sum-1)<.0001f;}
            check(headroom,"crossfade preserves music headroom through every realm transition");
            check(blend.selected==target&&blend.weights[target]>.999f,"each location smoothly becomes the dominant score at 30/60/120 Hz");
        }
        auto weights=blend.weights;blend.update(0,2);check(blend.weights==weights,"a zero-time update cannot jump music volumes");
    }
    MusicBlend rapid;bool boundedGains=true;for(int i=0;i<500;i++){rapid.update(.01f,i%MusicBlend::Count);for(float weight:rapid.weights)boundedGains&=weight>=0&&weight<=1;}check(boundedGains,"rapid travel keeps every music gain bounded");
}

