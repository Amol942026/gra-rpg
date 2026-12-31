#pragma once

void patrolTests(){
    for(int type=0;type<EnemyTypeCount;type++){
        Game g=emptyArena();g.player={2,2};g.enemies.push_back({71,type,{15,15},{15,15},100,100});
        int moving=0,resting=0;bool bounded=true,clear=true;
        for(int frame=0;frame<3600;frame++){
            g.update(1.f/60,{},false);const Enemy& e=g.enemies[0];
            moving+=e.animation.moving;resting+=!e.animation.moving;
            bounded&=distance(e.pos,e.home)<=PatrolRadius+.02f;
            clear&=enemiesClearOfScenery(g)&&e.behavior!=EnemyBehavior::Chase;
        }
        check(moving>600&&resting>120,"every unseen monster species alternates walking and resting for a full minute");
        check(bounded&&clear,"unseen monsters stay around their own spawn and within walkable terrain");
    }
    for(int type=0;type<EnemyTypeCount;type++)for(int fps:{30,60,120}){
        Game g=emptyArena();g.player={2,2};g.enemies.push_back({7,type,{15,15},{15,15},100,100});
        auto& e=g.enemies[0];e.behavior=EnemyBehavior::Patrol;e.patrolGoal={17.4f,15};e.patrolGoalActive=true;
        float travelled=0;for(int i=0;i<fps;i++){V before=e.pos;g.update(1.f/fps,{},false);travelled+=g.surfaceDistance(before,e.pos);}
        check(std::abs(travelled-enemySpeed(type)*PatrolSpeedFactor)<.002f,"patrol travels at 60% of chase speed along actual terrain independently of FPS for every species");
    }
    for(int type=0;type<PropTypeCount;type++){
        Game g=emptyArena();g.player={18,15};g.enemies.push_back({4,0,{15,15},{15,15},100,100});
        check(g.canSeePlayer(g.enemies[0]),"unobstructed nearby hero is visible");
        g.props.push_back({{16.5f,15},type,1});
        check(!g.canSeePlayer(g.enemies[0]),"trees, rocks, bushes and columns block monster sight");
        g.update(.05f,{},false);
        check(g.enemies[0].behavior!=EnemyBehavior::Chase&&g.enemies[0].windup==0,"hidden hero does not start pursuit or an attack");
        g.props.clear();g.update(.05f,{},false);
        check(g.enemies[0].behavior==EnemyBehavior::Chase&&g.enemies[0].animation.moving,"clearing the view interrupts patrol and immediately starts pursuit");
    }
    // The last few metres can need more precision than the long-range
    // search. On the desert approach only a sliver of the strike circle fits.
    for(int hz:{20,30,60,144})for(bool desert:{false,true}){
        Game g(415302);
        g.activateField(desert?WorldLocation::Desert:WorldLocation::Forest);
        g.player=desert?V{30.8738556f,104.844826f}:V{80.3738556f,135.04483f};
        const V at=desert?V{28.6819649f,95.4994583f}:V{77.5284271f,125.717422f};
        g.enemies={g.makeEnemy(desert?1051:168,desert?8:7,at)};
        auto& e=g.enemies.front();
        check(g.walkable(g.player)&&g.enemyPositionClear(at,e.radius())&&g.clearEnemySegment(at,g.player,0),
              "a distant shooter stands in an open gap on the field");
        g.hit(e,1,DamageType::Physical,false,at-g.player,HitSource::BowArrow);
        const float hp=g.hp;
        bool clear=true;
        for(int tick=0;tick<15*hz&&g.hp==hp;++tick){
            g.update(1.f/hz,{},false);
            clear&=e.behavior==EnemyBehavior::Chase&&g.enemyPositionClear(e.pos,e.radius(),0);
        }
        check(clear&&g.hp<hp,"the wounded creature finds a legal attack position in the narrow opening");
    }
    // At the south edge stone and the map limit leave no room for a
    // drake's melee stance. A clear path to breath range still exists.
    for(int hz:{20,60,144}){
        Game g(37375);g.activateField(WorldLocation::Volcano);
        g.player={86.9239044f,141.376099f};
        const V at{92.25634f,134.021301f};
        g.enemies={g.makeEnemy(2120,EmberDrakeType,at)};
        auto& e=g.enemies.front();
        e.abilityCd=enemyAbilityProfile(e.type).cooldown;
        check(g.walkable(g.player)&&g.clearEnemySegment(at,g.player,0)&&
              !g.clearEnemySegment(at,g.player,e.radius()),"the corner blocks the body but not the attack");
        g.hit(e,1,DamageType::Physical,false,at-g.player,HitSource::BowArrow);
        const float hp=g.hp;
        bool legal=true;
        for(int tick=0;tick<14*hz&&g.hp==hp;++tick){
            g.update(1.f/hz,{},false);
            legal&=g.enemyPositionClear(e.pos,e.radius(),0)&&
                   (!e.abilityCasts||(distance(e.pos,g.player)<=EmberBreathReach&&g.canSeePlayer(e)));
        }
        check(legal&&e.abilityCasts==1&&g.hp<hp,"the drake waits in range and uses breath without entering the rock");
    }
    // A long shot reveals one open firing position, not every distant hero.
    for(int hz:{20,60,144})for(int kind=0;kind<4;kind++){
        Game g=emptyArena();const V from=g.player;
        const bool rain=kind>=2,hidden=kind==3,miss=kind==1;
        V offset{rain?9.f:12.5f,0};
        g.enemies={g.makeEnemy(56,1,from+offset)};
        auto& e=g.enemies.front();e.hp=e.maxHp=1000;e.patrolWait=6;
        if(hidden)g.props={{{from.x+4,from.y},1,1}};
        check(!g.canSeePlayer(e),"passive sight stays short at bow range");
        if(rain){
            g.learnedSpells=AllSpells;g.chooseSpell(Spell::FireRain);
            check(g.spell(offset),"rain reaches a distant patch of ground");
        }else{
            g.equipment[0]=item(Kind::Bow);
            check(g.beginBow(miss?V{0,1}:offset),"prepare shot beyond sight");
            g.bowDrawTime=BowDrawDuration;check(g.releaseBow(true),"fire at distant patrol");
        }
        bool chased=false,early=false;
        for(int i=0;i<2*hz;++i){
            g.update(1.f/hz,{},false);
            if(e.behavior==EnemyBehavior::Chase){chased=true;early|=e.hp==e.maxHp;break;}
        }
        check(!early&&chased==(!hidden&&!miss)&&(e.hp<e.maxHp)==!miss,
              "only actual damage from a visible shooter interrupts distant patrol");
        if(!chased)continue;
        check(distance(e.patrolGoal,from)<.001f&&e.windup==0&&g.hp==100,
              "the alert is an investigation, not an attack through the gap");
        const float gap=distance(e.pos,from);
        for(int i=0;i<hz;++i)g.update(1.f/hz,{},false);
        check(distance(e.pos,from)<gap-.5f,"a wounded patrol closes on the firing position");
    }
    // An arrow can graze an exposed shoulder while a tree conceals the
    // middle of the body. The hit reveals only an unobstructed shooter.
    for(int hz:{20,60,120,165})for(bool hide:{false,true}){
        Game g=emptyArena();
        const V at=g.player+V{10,.72f};
        g.props={{g.player+V{5,.55f},1,1}};
        g.enemies={g.makeEnemy(56,1,at)};
        auto& e=g.enemies.front();e.hp=e.maxHp=1000;e.patrolWait=6;
        check(g.solidContact(at,g.player-at,0)<=1&&g.arrowObstruction(g.player,{10,0})>1,
              "only the visible side of the wolf is in the firing lane");
        g.equipment[0]=item(Kind::Bow);
        check(g.beginBow({1,0}),"draw a shot beside the tree");
        g.bowDrawTime=BowDrawDuration;
        check(g.releaseBow(true),"loose the glancing shot");
        if(hide)g.player.y+=1;
        for(int i=0;i<hz&&!g.arrows.empty();++i)g.update(1.f/hz,{},false);
        check(e.hp<e.maxHp&&e.alive&&(e.behavior==EnemyBehavior::Chase)==!hide,
              "a glancing hit starts pursuit unless the archer has moved behind cover");
    }
    // A projectile striking an exposed flank has a clear path to its
    // caster. A secondary victim behind cover only feels the blast.
    for(Spell magic:{Spell::Fireball,Spell::IceShard,Spell::LightningOrb})
    for(int hz:{20,60,120,165})for(bool hide:{false,true}){
        Game g=emptyArena();g.player={15,15};g.learnedSpells=AllSpells;
        g.props={{g.player+V{3.5f,.60f},1,1}};
        g.enemies={g.makeEnemy(56,1,g.player+V{7,.56f})};
        const bool splash=!hide&&magic==Spell::LightningOrb;
        if(splash)g.enemies.push_back(g.makeEnemy(57,2,g.player+V{5.90f,1.42f}));
        for(auto& e:g.enemies){e.hp=e.maxHp=1000;e.patrolWait=6;}
        auto& first=g.enemies.front();
        check(g.solidContact(first.pos,g.player-first.pos,0)<=1&&
              g.projectileObstruction(g.player,{7,0},Game::SpellContactRadius)>1,
              "only the exposed edge of the creature is in the spell's flight path");
        check(g.chooseSpell(magic)&&g.spell({1,0}),"cast a projectile along the trunk");
        if(hide)g.player.y+=1;
        for(int i=0;i<2*hz&&!g.fireballs.empty();++i)g.update(1.f/hz,{},false);
        check(g.fireballs.empty()&&first.hp<first.maxHp&&first.alive&&
              (first.behavior==EnemyBehavior::Chase)==!hide,
              "a direct spell hit reveals only a caster still visible from the impact");
        if(splash){
            const auto& other=g.enemies.back();
            check(other.alive&&other.hp<other.maxHp&&other.behavior!=EnemyBehavior::Chase,
                  "splash alone cannot disclose a hidden caster to a second creature");
        }
    }
    Game range=emptyArena();range.player={22,15};range.enemies.push_back({3,0,{15,15},{15,15},100,100});
    check(!range.canSeePlayer(range.enemies[0]),"hero outside the 6.5 field sight radius is not detected");
    Game hiddenStrike=emptyArena();hiddenStrike.player={16.1f,15};
    hiddenStrike.enemies.push_back({5,0,{14.6f,15},{14.6f,15},100,100});hiddenStrike.props.push_back({{15.5f,15},1,1});
    hiddenStrike.enemies[0].windup=.01f;hiddenStrike.update(.02f,{},false);
    check(hiddenStrike.hp==100,"a prepared melee attack cannot hit through a sight-blocking rock");
    for(int type=0;type<EnemyTypeCount;type++){
        Game g=emptyArena();g.player={2,2};g.enemies.push_back({11,type,{20,15},{15,15},100,100});
        g.enemies[0].behavior=EnemyBehavior::Chase;g.props.push_back({{17.5f,15},1,1});
        bool visitedHome=false,clear=true;
        for(int i=0;i<1200;i++){
            g.update(1.f/60,{},false);visitedHome|=distance(g.enemies[0].pos,g.enemies[0].home)<.3f;
            clear&=enemiesClearOfScenery(g);
        }
        check(visitedHome&&clear,"losing the hero returns every species home around an obstacle before resuming patrol");
    }
    Game pause=emptyArena();pause.player={2,2};pause.enemies.push_back({3,0,{15,15},{15,15},100,100});pause.update(.05f,{},false);
    Enemy before=pause.enemies[0];pause.allocationRequired=true;pause.update(.05f,{1,0},true);
    const Enemy& after=pause.enemies[0];
    check(distance(before.pos,after.pos)==0&&before.patrolSequence==after.patrolSequence&&before.patrolWait==after.patrolWait,"level pause freezes patrol position, wait timer and waypoint sequence");
    pause.allocationRequired=false;pause.update(0,{},false);
    check(before.patrolSequence==pause.enemies[0].patrolSequence&&distance(before.pos,pause.enemies[0].pos)==0,"zero elapsed time cannot advance patrol");
    Game moving=emptyArena(),still=emptyArena();moving.player=still.player={2,2};
    moving.enemies.push_back({91,0,{15,15},{15,15},100,100});still.enemies=moving.enemies;
    for(int i=0;i<1800;i++)moving.update(1.f/60,{},false);
    moving.hit(moving.enemies[0],200);still.hit(still.enemies[0],200);
    for(int i=0;i<2;i++){
        const Item& a=moving.enemies[0].loot[i];const Item& b=still.enemies[0].loot[i];
        check(a.kind==b.kind&&a.tier==b.tier&&a.count==b.count,"patrol randomness never changes the random loot stream");
    }
    Enemy body=moving.enemies[0];for(int i=0;i<600;i++)moving.update(1.f/60,{},false);
    check(distance(body.pos,moving.enemies[0].pos)==0&&!moving.enemies[0].patrolGoalActive&&body.patrolSequence==moving.enemies[0].patrolSequence,"corpses never patrol or select new goals");
    Game real;real.player={2,2};bool roaming=false,valid=true;
    for(int frame=0;frame<1800;frame++){
        real.hp=100;real.update(1.f/60,{},false);roaming|=std::any_of(real.enemies.begin(),real.enemies.end(),[](const Enemy& e){return e.behavior==EnemyBehavior::Patrol&&e.animation.moving;});
        valid&=separatedEnemies(real)&&enemiesClearOfScenery(real)&&real.ground.empty();
    }
    check(roaming&&valid,"actual populated map patrols without starting ground loot, overlap or scenery penetration");
}

