#pragma once

Game emptyArena() {
    Game g;g.props.clear();g.enemies.clear();g.ground.clear();g.player={15,15};g.learnedSpells=spellBit(Spell::Fireball);g.selectedSpell=Spell::Fireball;
    return g;
}
void rollTests() {
    // At the far map edge the hero can almost match the speed of a
    // missile. Carry rounding between steps but never a blocked stride.
    for(int hz:{20,36,60,144,165,240,360})for(bool fire:{false,true})for(float offset:{-.00015f,.00016f}){
        auto g=emptyArena();g.shrines={};
        g.location=g.fieldLocation=fire?WorldLocation::Volcano:WorldLocation::Desert;
        g.player=fire?V{136.646988f,80.6759949f}:V{135.716995f,81.9219971f};
        const V start=g.player;
        const float at=RollProtection+offset;
        const V launch=start+V{fire?-.42f-.5f*at:.42f+at,0};
        if(fire)g.cinders.push_back({launch,{7.5f,0},7,23,10});
        else g.venomGlobs.push_back({launch,{6,0},7,23,10});
        check(g.startRoll({1,0}),"roll alongside an incoming shot");
        for(int frame=0;frame<hz&&g.rolling();++frame)g.update(1.f/hz,{},false);
        check((g.hp<100)==(offset>0)&&g.venomGlobs.empty()&&g.cinders.empty(),
              "a slow relative pass meets the correct side of the dodge window");
        check(std::abs(g.player.x-start.x-RollSpeed*RollDuration)<.00004f,
              "an uninterrupted roll on level ground preserves the nominal travel distance");
    }
    // Sample both sides of the action boundary independently of the visual
    // end of the roots or the end of the guardian's knockback impulse.
    for(int hz:{30,60,90,120,144,165,240,360})for(int kind=0;kind<3;kind++){
        Game g=emptyArena();
        if(kind==0)g.bindMarshRoots();
        if(kind==1)g.sandPrisonRemaining=SandPrisonDuration;
        if(kind==2)g.heroKnockdownRemaining=HeroKnockdownDuration;
        const double hold=kind==0?MarshRootsHold:kind==1?SandPrisonDuration:HeroKnockdownDuration;
        const int steps=int((hold-.001)*hz);
        for(int i=0;i<steps;i++)g.update(1.f/hz,{},false);
        g.update(float(hold-.001-double(steps)/hz),{},false);
        check(!g.attack(),"cannot strike a millisecond before a hold ends");
        g.update(.001f,{},false);
        check(g.attack()&&(kind||g.marshRootsRemaining>0),"the first press at release is accepted even while roots recede");
    }
    // At 20 Hz the hero covers up to .19 walking units during one step.
    // Only the position at the actual contact determines whether the hit lands.
    for(int type:{0,1,7,BellKeeper})for(float dir:{1.f,-1.f}){
        Game g=emptyArena();
        const float reach=enemyInfo(type).attackReach+(type==BellKeeper?0.f:.35f);
        g.enemies={g.makeEnemy(11,type,g.player-V{reach-dir*.07f,0})};
        auto& e=g.enemies.front();e.windup=.005f;e.attack=.5f;
        g.update(.05f,{dir,0},false);
        check((g.hp<100)==(dir>0),"leaving or entering melee range after contact cannot change the hit");
        check(std::abs(e.strike-(meleeRecovery(type)-.045f))<.00001f,"unused windup time advances recovery");
    }
    // Pin the roll against a rock so the attacker stays within reach.
    for(int hz:{25,30,50,60,75,90,120,144,165,240})for(int offset:{-1,0,1}){
        Game g=emptyArena();
        g.props={{{15+propRadius(1)+HeroBodyRadius+.001f,15},1,1}};
        g.enemies={g.makeEnemy(10,1,{13.80f,15.f})};
        auto& e=g.enemies.front();e.windup=RollProtection+.001f*offset;e.attack=1;
        const int steps=int(std::ceil(e.windup*hz-.00002f));
        check(g.startRoll({1,0}),"roll before a timed attack");
        for(int i=0;i<steps;i++)g.update(1.f/hz,{},false);
        check(!e.windup&&(g.hp<100)==(offset>=0),"roll protection ends at the same instant at every frame rate");
    }
    for(bool boots:{false,true}){
        Game g=emptyArena();if(boots)g.equipment[4]=item(Kind::Boots);
        float travelled=0;for(int i=0;i<20;i++){V before=g.player;g.update(.05f,{1,0},false);travelled+=g.surfaceDistance(before,g.player);}
        check(std::abs(travelled-(boots?4.3f:3.8f))<.001f,"walking speed along terrain includes the equipment bonus");
    }
    for(bool boots:{false,true})for(int fps:{30,60,120})for(V direction:{V{1,0},V{1,-1}}){
        Game runner=emptyArena();if(boots)runner.equipment[4]=item(Kind::Boots);
        for(int i=0;i<fps/2;i++)runner.update(1.f/fps,direction,false,true);
        const V start=runner.player;
        float travelled=0;for(int i=0;i<fps;i++){V before=runner.player;runner.update(1.f/fps,direction,false,true);travelled+=runner.surfaceDistance(before,runner.player);}
        const float expected=(boots?BootsSpeed:WalkSpeed)*RunMultiplier;
        check(std::abs(travelled-expected)<.002f&&distance(normalized(runner.player-start),normalized(direction))<.002f,"steady run adds 50% ground speed, normalizes diagonals and is FPS independent with boots");
        check(!runner.rolling()&&runner.swing==0&&runner.mana==100,"running does not roll, attack or spend mana");
        float walk=boots?BootsSpeed:WalkSpeed,previousSpeed=expected;
        for(int i=0;i<fps/2;i++){
            V before=runner.player;runner.update(1.f/fps,direction,false,false);
            const float speed=runner.surfaceDistance(before,runner.player)*fps;
            check(speed<=previousSpeed+.003f&&speed>=walk-.003f,"releasing Shift decelerates monotonically along the slope");
            previousSpeed=speed;
        }
        check(std::abs(previousSpeed-walk)<.003f,"completed deceleration restores walking speed with or without boots");
    }
    Game idleRun=emptyArena();idleRun.update(.05f,{},false,true);
    check(distance(idleRun.player,V{15,15})==0&&!idleRun.animation.moving,"holding run while idle does not move the hero");
    Game runRoll=emptyArena();runRoll.startRoll({1,-1});
    float rollTravel=0;for(int i=0;i<8;i++){V before=runRoll.player;runRoll.update(.05f,{},false,true);rollTravel+=runRoll.surfaceDistance(before,runRoll.player);}
    check(std::abs(rollTravel-2.8f)<.002f,"run does not multiply the roll distance along terrain");
    Game runWall=emptyArena();runWall.props.push_back({{16.2f,15},0,1});
    for(int i=0;i<20;i++)runWall.update(.05f,{1,0},false,true);
    check(runWall.walkable(runWall.player)&&runWall.player.x>15&&runWall.player.x<=16.2f-propRadius(0)-HeroBodyRadius,"running respects terrain collisions");
    const float speeds[]={1.85f,2.6f,1.85f,1.35f,2.25f,2.8f,1.85f,1.45f,2.35f,2.1f,2.7f,1.45f,1.9f,2.9f,2.35f,1.75f,1.65f,2.65f,1.3f,2.2f,1.65f,1.95f,2.65f,1.78f,2.15f,2.05f,2.05f,1.38f,2.45f,2.12f,5.4f,2.92f,1.84f};
    static_assert(sizeof(speeds)/sizeof(speeds[0])==EnemyTypeCount);
    for(int type=0;type<EnemyTypeCount;type++){
        Game g=emptyArena();g.player=type==CopperOwl?V{28,15}:V{21,15};
        g.enemies.push_back({0,type,{15,15},{15,15},100,100});
        g.enemies.back().boulderCd=BoulderCooldown; // Isolate chase speed from the boss's stationary throw windup.
        g.enemies.back().boarChargeCd=BoarChargeCooldown; // Measure ordinary chase, not the new rush.
        g.enemies.back().abilityCd=10.f;
        float travelled=0;for(int i=0;i<20;i++){
            V before=g.enemies[0].pos;g.update(.05f,{},false);
            travelled+=type==CopperOwl?distance(before,g.enemies[0].pos):g.surfaceDistance(before,g.enemies[0].pos);
        }
        check(std::abs(travelled-speeds[type])<.001f,"each enemy chases at its authored ground or flight speed");
    }
    const V directions[]={{1,-1},{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1},{0,-1}};
    for(int d=0;d<8;d++){
        Game g=emptyArena();V start=g.player;
        check(g.startRoll(directions[d]),"roll starts in every movement direction");
        check(!g.startRoll(directions[(d+4)%8]),"cannot restart or redirect an active roll");
        float travelled=0;for(int i=0;i<8;i++){V before=g.player;g.update(.05f,{},false);travelled+=g.surfaceDistance(before,g.player);}
        check(std::abs(travelled-2.8f)<.002f&&distance(normalized(g.player-start),normalized(directions[d]))<.002f&&!g.rolling(),"roll covers equal ground distance in all eight directions and ends");
        check(int(g.animation.direction)==d,"roll keeps its visual facing");
        Game idle=emptyArena();idle.animation.direction=static_cast<Direction>(d);
        check(idle.startRoll({})&&distance(idle.rollDirection,normalized(directions[d]))<.001f,"stationary roll follows last visual facing");
    }
    Game control=emptyArena();control.startRoll({1,0});
    control.update(.2f,{-1,0},true); // Long frame is deliberately clamped to 50 ms.
    check(control.player.x>15&&control.player.y==15&&control.swing==0,"roll locks direction and suppresses held attack");
    check(!control.attack()&&!control.spell()&&control.mana==100,"no attacks or magic during roll, no mana cost");
    V frozen=control.player;float remaining=control.rollRemaining;
    control.update(0,{},false);
    check(distance(frozen,control.player)==0&&remaining==control.rollRemaining,"zero elapsed time freezes roll");
    for(int i=0;i<7;i++)control.update(.05f,{},false);
    check(!control.rolling()&&!control.startRoll({1,0}),"cooldown persists after the roll ends");
    check(control.attack()&&control.spell(),"combat resumes after rolling");
    for(int i=0;i<17;i++)control.update(.05f,{},false);
    check(control.startRoll({-1,0}),"roll is reusable when cooldown expires");
    control.hp=0;control.update(.05f,{},false);
    check(!control.rolling()&&!control.startRoll({1,0}),"death stops roll and prevents another");

    for(int type=0;type<PropTypeCount;type++){
        Game wall=emptyArena();wall.player={15-std::max(1.f,propRadius(type)+.3f),15};wall.props.push_back({{15,15},type,1});
        // Some sprites have a solid support on the near side of the main body.
        for(int i=0;i<24&&!wall.walkable(wall.player);++i)wall.player.x-=.1f;
        check(wall.walkable(wall.player)&&wall.player.x+RollSpeed*RollDuration>15,"roll starts clear and would pass the centre without collision");
        wall.startRoll({1,0});bool valid=true;
        for(int i=0;i<8;i++){wall.update(.05f,{},false);valid=valid&&wall.walkable(wall.player);}
        check(valid&&wall.player.x<15,"roll cannot tunnel through any scenery type");
    }
    Game edge=emptyArena();edge.player={MapWalkMax-.1f,MapWalkMax-.1f};edge.startRoll({1,1});
    for(int i=0;i<8;i++)edge.update(.05f,{},false);
    check(edge.walkable(edge.player)&&edge.player.x<=MapWalkMax&&edge.player.y<=MapWalkMax,"roll respects map borders");

    for(int fps:{30,60,120}){
        Game g=emptyArena();g.startRoll({1,-1});
        float travelled=0;for(int i=0;i<fps;i++){V before=g.player;g.update(1.f/fps,{},false);travelled+=g.surfaceDistance(before,g.player);}
        check(std::abs(travelled-2.8f)<.002f&&!g.rolling(),"roll ground distance and duration are independent of FPS");
    }
    // Hold the hero against a tree so range cannot mask an immunity failure.
    Game protection=emptyArena();protection.props.push_back({{15.6f,15},0,1});
    protection.enemies.push_back({0,3,{14.5f,15},{14.5f,15},100,100});
    protection.startRoll({1,0});protection.enemies[0].windup=.01f;
    protection.update(.05f,{},false);
    check(protection.hp==100&&!protection.effects.empty()&&protection.effects.back().text=="UNIK","early roll prevents a real enemy strike in range");
    for(int i=0;i<4;i++)protection.update(.05f,{},false);
    protection.enemies[0].windup=.02f;protection.update(.05f,{},false);
    check(protection.hp==100,"impact before protection boundary is dodged even if frame ends afterward");
    protection.enemies[0].windup=.01f;protection.update(.05f,{},false);
    check(protection.hp<100&&protection.rolling(),"late recovery can be hit before roll animation ends");
    protection.update(.05f,{},false);float hp=protection.hp;
    protection.enemies[0].windup=.01f;protection.update(.05f,{},false);
    check(protection.hp<hp&&!protection.rolling(),"protection cannot persist after rolling");
}



