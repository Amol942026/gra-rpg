#pragma once
#include "../src/tower_story.hpp"

void towerTests(){
    {
        Game base;base.enterMageTower();base.dawnQuest=DawnQuest::AtTower;
        // The middle stones are occupied while Samir visits. Exercise both
        // layouts, keeping the original trajectory after the caravan leaves.
        Game guest=base;guest.collectedFragments=1;
        base.collectedFragments=2;
        check(!guest.walkable(CharmerPosition)&&base.walkable(CharmerPosition),"the guest leaves the hearth after the second shard");
        for(int mode=0;mode<3;mode++)for(int hz:{20,30,60,72,144,240,360}){
            Game g=guest;g.player=CharmerPosition+V{1.48f,-.4f};
            V toward=normalized(CharmerPosition-g.player);
            if(mode==2)check(g.startRoll(toward),"roll toward the guest");
            for(int i=0;i<hz/2;++i){
                g.update(1.f/hz,toward,false,mode==1);
                check(g.walkable(g.player)&&distance(g.player,CharmerPosition)>=.8399f,"walking, running or rolling cannot pass through Samir");
            }
        }
        // Move right along the oblique hearth, from the left-hand stones
        // onto the raised centre. Short frames used to stick at their join.
        const V landing[]={{11.929f,7.397f},{12.355f,7.335f},{12.915f,6.899f}};
        for(int mode=0;mode<3;mode++)for(int hz:{20,30,60,72,144,240,360}){
            Game g=base;g.player={11.225173f,7.29685688f};
            const V right{1,-1};
            if(mode==2)check(g.startRoll(right),"roll beside the hearth");
            bool clear=true;
            for(int i=0;i<hz/2;i++){
                g.update(1.f/hz,right,false,mode==1);
                clear=clear&&g.walkable(g.player);
            }
            check(clear&&distance(g.player,landing[mode])<.01f,
                  "walk, sprint and roll follow the same hearth stones at every update rate");
        }
    }
    {
        Game walk(12593);walk.enterMageTower();walk.finishTowerReturn();
        auto skirt=[&](int floor,V centre,float radius){
            walk.towerFloor=floor;
            const V start=centre+V{-.6f*radius-.081f,-.8f*radius};
            const V end=walk.travelEnd(start,{.45f,0});
            check(walk.walkable(end)&&end.x>start.x+.25f&&end.y<start.y-.06f,
                  "oblique movement follows the tower object's edge instead of catching on it");
            for(int count:{3,17,60}){
                V split=start;
                for(int i=0;i<count;i++)split=walk.travelEnd(split,{.45f/count,0});
                check(walk.walkable(split)&&distance(end,split)<.001f,"tower contact is independent of step length");
            }
            const V grazing=walk.travelEnd(centre+V{-.04f,radius-.0002f},{.08f,0});
            check(grazing.y>=centre.y+radius&&grazing.x>centre.x+.039f,
                  "a short step with two safe endpoints cannot clip a tower footprint");
            const V front=walk.travelEnd(centre-V{radius+.09f,0},{.4f,0});
            check(walk.walkable(front)&&distance(front,centre-V{radius,0})<.001f,
                  "a direct approach stops at the original clearance");
        };
        skirt(0,MagePosition,.7f);
        skirt(MerchantFloor,MerchantPosition,.9f);
        skirt(1,towerFurnishings(1).front().pos,towerFurnishings(1).front().radius);
        walk.towerFloor=TowerBalconyFloor;
        const V step{0,-.0625f},start{17.825f,9.225f};
        const auto floorClear=[](V p){return towerGroundClear(p,TowerBalconyFloor);};
        check(floorClear(start)&&floorClear(start+step)&&!floorClear(start+step*.5f),
              "the corner at the balcony interrupts a short step");
        // The new lamp base covers both ends of this former shortcut.
        check(!walk.walkable(start)&&!walk.walkable(start+step),
              "the entrance post blocks both sides of the balcony corner");
        for(int side:{-1,1}){
            const auto post=towerBalconyPost(0,side);
            const auto from=towerBalconyPoint(6.1f,towerBalconyLocal(post).y-side*(TowerPostRadius+.03f));
            const V delta=(post-from)*(.0625f/distance(post,from));
            const V full=walk.travelEnd(from,delta);
            V split=from;
            for(int i=0;i<8;i++)split=walk.travelEnd(split,delta*.125f);
            check(walk.walkable(from)&&!walk.walkable(from+delta)&&walk.walkable(full)&&
                  distance(full,split)<.001f&&std::abs(distance(full,post)-TowerPostRadius)<.001f,
                  "long and short steps both stop at the entrance post");
        }
    }
    for(unsigned seed=1;seed<=40;seed++){
        Game g(seed);Enemy& boss=g.enemies.back();g.hit(boss,1000);
        int fragments=0;for(const auto& value:boss.loot)if(value.kind==Kind::DawnShard)fragments+=value.count;
        check(fragments==1&&lootChance(3,boss.loot[4])==100,"every boss death generates exactly one guaranteed Dawn shard");
        check(g.dawnFragments()==0&&!g.towerReturnPending&&!g.inTower(),"boss death alone does not collect the fragment or leave the forest");
        int count=total(g);g.hit(boss,1000);check(total(g)==count,"repeated hits on the guardian cannot regenerate a fragment");
    }
    for(int type=0;type<EnemyTypeCount;type++)if(!enemyBoss(type)){std::mt19937 rng(8);bool clean=true;for(int n=0;n<100;n++)for(const auto& value:rollEnemyLoot(type,rng))clean&=value.kind!=Kind::DawnShard;check(clean,"ordinary monsters never drop the story artifact");}
    Game g;Enemy& boss=g.enemies.back();g.player=boss.pos;g.hit(boss,1000);
    Attributes points{};points[0]=g.attributePoints;g.distribute(points);SkillRanks learned{};learned[0]=g.skillPoints;g.trainSkills(learned);
    check(!g.transfer({Place::Corpse,4,boss.id},{Place::Bag,8})&&!g.towerReturnPending,"unopened guardian loot cannot trigger a return");
    g.openCorpse(boss.id);
    check(!g.transfer({Place::Corpse,4,boss.id},{Place::Equip,0})&&!g.towerReturnPending,"attempting to equip the fragment does not collect it");
    g.bag[8]=item(Kind::Sword);check(!g.transfer({Place::Corpse,4,boss.id},{Place::Bag,8})&&!boss.loot[4].empty()&&!g.towerReturnPending,"full destination preserves the artifact in the corpse without starting a cutscene");
    g.bag[8]={};V home=g.player;g.player={8,19};
    check(!g.transfer({Place::Corpse,4,boss.id},{Place::Bag,8})&&!g.towerReturnPending,"distant looting cannot trigger the quest");g.player=home;
    check(g.transfer({Place::Corpse,0,boss.id},{Place::Bag,9})&&!g.towerReturnPending,"collecting ordinary boss loot does not start the return scene");
    int before=total(g);check(g.transfer({Place::Corpse,4,boss.id},{Place::Bag,8})&&g.bag[8].kind==Kind::DawnShard&&total(g)==before&&g.dawnFragments()==1,"successful artifact transfer preserves the item and records one of five pieces");
    check(g.storyBlocked()&&g.takeTowerReturn()&&!g.takeTowerReturn(),"artifact pickup emits one return event and immediately freezes gameplay");
    float time=g.time;V position=g.player;g.update(.05f,{1,0},true);
    check(g.time==time&&distance(position,g.player)==0&&!g.startRoll({1,0})&&!g.attack()&&!g.spell(),"movement and combat stop during the entire story return");
    int level=g.level,xp=g.xp;Attributes stats=g.attributes;float hp=g.hp,mana=g.mana;
    auto equipment=g.equipment;auto bag=g.bag;V enemy=g.enemies[0].pos;
    g.addGround(item(Kind::Health),TowerArrival);int forestDrop=g.ground.back().id;
    g.fireballs.push_back({g.player,{1,0}});g.arrows.push_back({g.player,{1,0},5,10});g.enterMageTower();
    check(g.inTower()&&distance(g.player,TowerArrival)==0&&g.walkable(g.player)&&g.storyBlocked(),"return arrives inside the playable tower while cinematic input remains locked");
    check(g.level==level&&g.xp==xp&&g.attributes==stats&&g.hp==hp&&g.mana==mana,"location transition retains progression, health and mana");
    bool preserved=true;for(int i=0;i<BagSize;i++)preserved&=g.bag[i].kind==bag[i].kind&&g.bag[i].count==bag[i].count&&g.bag[i].tier==bag[i].tier;
    for(int i=0;i<EquipSize;i++)preserved&=g.equipment[i].kind==equipment[i].kind&&g.equipment[i].tier==equipment[i].tier;
    check(preserved&&g.arrows.empty()&&g.fireballs.empty()&&g.openedCorpse==-1,"teleport keeps inventory and equipment while clearing projectiles and the corpse menu");
    check(!g.get({Place::Ground,forestDrop})&&!g.reachable({Place::Ground,forestDrop})&&!g.get({Place::Corpse,0,boss.id})&&!g.get({Place::Forage,1}),"forest loot and mushrooms never leak into tower coordinates");
    g.finishTowerReturn();check(!g.storyBlocked()&&g.dawnQuest==DawnQuest::AtTower,"finishing the cinematic unlocks the tower instead of teleporting to the forest");
    check(!g.drop({Place::Bag,8},g.player)&&!g.use({Place::Bag,8})&&!g.transfer({Place::Bag,8},{Place::Equip,5}),"quest artifact cannot be discarded, consumed or equipped");
    g.addGround(item(Kind::Health),g.player);int towerDrop=g.ground.back().id;
    check(!g.transfer({Place::Bag,8},{Place::Ground,towerDrop})&&g.transfer({Place::Ground,towerDrop},{Place::Bag,8})&&g.bag[8].kind==Kind::DawnShard&&!g.get({Place::Ground,towerDrop}),"ground pickup leaves the artifact in place");
    check(g.transfer({Place::Bag,8},{Place::Bag,10})&&!g.towerReturnPending&&g.dawnFragments()==1,"reordering the artifact does not replay the cinematic or add progress");
    check(!g.transfer({Place::Ground,towerDrop},{Place::Bag,8}),"tower ground loot cannot be collected twice");
    check(!g.mageReachable(),"Eldrin conversation requires actually approaching the NPC");
    for(int i=0;i<95;i++)g.update(1.f/60,{0,-1},false);
    check(g.mageReachable()&&distance(g.player,TowerArrival)>1,"tower supports walking from the arrival point into conversation range");
    check(distance(g.enemies[0].pos,enemy)==0&&g.hp==hp&&!g.attack()&&!g.spell(),"forest enemies remain frozen and combat cannot target them from the tower");
    check(!g.walkable(MagePosition)&&!g.walkable(TowerCenter+V{TowerRadius+.1f,0}),"mage body and tower boundary block movement");
    for(const auto& object:TowerFurnishings)check(!g.walkable(object.pos),"tower furnishings have real collisions");
    g.player=TowerCenter+V{TowerRadius-.03f,0};g.startRoll({1,0});for(int i=0;i<30;i++)g.update(1.f/60,{},false);
    check(distance(g.player,TowerCenter)<=TowerRadius+.0001f,"roll cannot escape the tower floor");
    for(float fps:{30.f,60.f,144.f}){
        TowerSequence scene;scene.beginReturn();std::array<bool,TowerReturnDialogue.size()> seen{};int arrivals=0,completions=0;
        for(int frame=0;frame<int(fps*100)&&scene.active();frame++){
            if(scene.phase==TowerPhase::Dialogue)seen[scene.line]=true;
            scene.update(1/fps);arrivals+=scene.takeArrival();completions+=scene.takeCompletion();
        }
        check(!scene.active()&&arrivals==1&&completions==1,"automatic return scene emits a single arrival and completion at varied FPS");
        check(std::all_of(seen.begin(),seen.end(),[](bool value){return value;}),"automatic return dialogue shows every hero and mage line");
    }
    TowerSequence scene;scene.beginTalk();scene.update(.1f);scene.update(.1f);scene.advance();
    check(scene.line==0&&scene.textComplete(),"NPC dialogue first click reveals rather than skips the current line");scene.advance();
    check(scene.line==1&&!scene.revealed,"NPC dialogue advances to the next speaker on the second click");
    scene.skip();check(!scene.active()&&!scene.takeArrival()&&!scene.takeCompletion(),"closing NPC dialogue cannot teleport the hero or replay quest completion");
    for(int repeat=0;repeat<3;repeat++){scene.beginTalk();for(int frame=0;frame<3600&&scene.active();frame++)scene.update(1.f/60);check(!scene.active()&&!scene.takeArrival(),"Eldrin supports repeat conversations that return to tower gameplay");}
    scene.beginReturn();int arrivals=0,completions=0;
    for(int i=0;i<300;i++){scene.skip();scene.advance();scene.update(1.f/60);arrivals+=scene.takeArrival();completions+=scene.takeCompletion();}
    check(!scene.active()&&arrivals==1&&completions==1,"repeated skip or advance cannot lose or duplicate a tower transition");
}
