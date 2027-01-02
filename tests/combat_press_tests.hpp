#pragma once

// Crossing an enemy's centre does not immediately clear its collision
// circle. Test the actual hit, including piercing attacks and a fast pursuer.
void closeWeaponTests(){
    auto base=emptyArena();base.shrines={};base.player={44,45};base.level=15;
    base.learnedSpells=AllSpells;base.skillRanks.fill(1);
    for(int id=1;id<int(Spell::Count);++id){
        auto g=base;g.selectedSpell=Spell(id);g.mana=0;
        check(!g.spell({1,0})&&g.spellGestureProgress()<0,"failed spell has no hand animation");
        g.mana=g.maxMana();
        check(g.spell({1,0})&&g.spellGestureProgress()==0,"all spells start the two-hand cast");
        for(int i=0;i<15;i++)g.update(1.f/60,{},false);
        check(g.spellGestureProgress()>.35f&&g.spellGestureProgress()<.5f,"cast advances with simulation time");
        for(int i=0;i<25;i++)g.update(1.f/60,{},false);
        check(g.spellGestureProgress()<0,"the casting hands return to the equipped grip");
    }
    base.bag[10]=item(Kind::Arrow,0,20);
    const V axis{1,0};
    for(float dt:{.05f,1.f/60,1.f/240}){
        for(bool close:{false,true})for(Kind kind:{Kind::Dagger,Kind::Spear,Kind::Bow,Kind::None})for(int mode=0;mode<3;mode++){
            auto g=base;
            const bool magic=kind==Kind::None;
            g.equipment[0]=item(magic?Kind::Sword:kind);
            auto add=[&](int id,float x){
                auto e=g.makeEnemy(id,2,g.player+axis*x);
                e.hp=e.maxHp=500;e.windup=2;e.attack=3;g.enemies.push_back(e);
            };
            // At point blank, a target ahead must still take the hit.
            if(!close)add(501,-.24f);
            add(502,close?.12f:magic?4.1f:kind==Kind::Bow?2.45f:1.55f);
            if(magic){
                check(g.chooseSpell(Spell(mode+1))&&g.spell(axis),"launch an aimed spell past a rear target");
            }else if(kind==Kind::Bow){
                if(mode==2)check(g.preparePiercingArrow(),"arm a piercing shot in close combat");
                check(g.beginBow(axis),"draw the bow in close combat");
                g.bowDrawTime=mode==1?BowDrawDuration:BowMinDrawTime;
                check(g.releaseBow(true),"release a forward shot in close combat");
            }else if(mode==2)check(g.useMeleeSkill(g.skillForSlot(0),axis),"launch a close-range weapon skill");
            else{
                check(g.beginMeleeHold(axis),"begin a close-range thrust");
                if(mode==1)g.heldAttackTime=PowerHoldTime;
                check(g.releaseMeleeHold(axis),"release a close-range thrust");
            }
            for(float t=0;t<.85f;t+=dt)g.update(dt,{},false);
            check(g.enemies.back().hp<500&&(close||g.enemies.front().hp==500),
                  "a body behind the hero cannot steal a strike or stop a forward missile");
        }
        auto g=base;
        auto& boar=g.enemies.emplace_back(g.makeEnemy(503,BoarType,g.player-axis*.55f));
        boar.boarRush=.09f;boar.boarHit=true;boar.boarDirection=axis;
        const float initial=boar.hp;
        check(g.spell(axis),"cast during an ongoing boar charge");
        for(float t=0;t<.3f;t+=dt)g.update(dt,{},false);
        check(boar.pos.x>g.player.x&&boar.hp==initial&&g.fireballs.size()==1,
              "a boar following just behind a projectile cannot detonate it from the rear");
    }
}

// Rounding an inclusive contact at large coordinates must not turn it
// into a miss. Check the end of the swing and both sides of its arc.
void bladeEdgeTests(){
    auto base=emptyArena();base.shrines={};base.player={131.81f,130.727f};
    base.level=15;base.skillRanks.fill(1);
    const V axis=normalized(V{3,2}),side{-axis.y,axis.x};
    for(Kind kind:{Kind::Sword,Kind::Axe,Kind::Dagger})for(int mode=0;mode<3;mode++){
        const bool dagger=kind==Kind::Dagger,axe=kind==Kind::Axe;
        auto target=base.makeEnemy(803,2,base.player);
        target.windup=2;target.attack=3;target.hp=target.maxHp=500;
        const float radius=target.radius();
        float reach=MeleeRange,arc=0;
        if(mode==1){
            if(axe)reach=1.42f+1.18f+.35f*radius;
            else if(dagger)reach=powerAttack(PowerStyle::Dagger).reach;
            else{reach=powerAttack(PowerStyle::Sword).reach+radius*.25f;arc=.26f;}
        }else if(mode==2){
            if(axe){reach=SkillAxeReach;arc=.32f;}
            if(dagger)reach=SkillDaggerReach;
        }
        for(int sign:{-1,0,1})for(float gap:{-.00012f,0.f,.00012f}){
            auto g=base;g.equipment[0]=item(kind);
            const float tip=dagger?radius+SpearTipRadius:0;
            if(!sign)target.pos=g.player+axis*(reach+tip+gap);
            else if(dagger)target.pos=g.player+axis*(reach*.81f)+side*((tip+gap)*sign);
            else if(axe&&mode==1)target.pos=g.player+axis*1.42f+side*((reach-1.42f+gap)*sign);
            else target.pos=g.player+axis*(1.77f*arc-gap)+side*(1.77f*std::sqrt(1-arc*arc)*sign);
            g.enemies={target};
            if(mode==2)check(g.useMeleeSkill(g.skillForSlot(0),axis),"edge of a weapon skill");
            else{
                check(g.beginMeleeHold(axis),"begin a swing at the edge");
                if(mode==1)g.heldAttackTime=PowerHoldTime;
                check(g.releaseMeleeHold(axis),"release a swing at the edge");
            }
            for(int i=0;i<30;i++)g.update(1.f/60,{},false);
            check((g.enemies[0].hp<target.hp)==(gap<=0),"blade reaches the edge but not beyond it");
        }
    }
}

void combatPressTests() {
    closeWeaponTests();
    bladeEdgeTests();
    // The target crosses the reach boundary after contact, within a single
    // 50 ms update. Stepping forward must not extend an earlier strike.
    for(Kind weapon:{Kind::Sword,Kind::Axe,Kind::Dagger,Kind::Spear})for(float sign:{-1.f,1.f}){
        Game g=emptyArena();g.equipment[0]=item(weapon);g.skillRanks.fill(1);
        const V axis{1,0},motion{sign,0};
        const float radius=enemyInfo(2).radius;
        float at=0,reach=0;
        if(weapon==Kind::Sword){
            check(g.beginMeleeHold(axis),"begin moving sword test");
            g.heldAttackTime=PowerHoldTime;
            check(g.releaseMeleeHold(axis),"release charged sword test");
            const auto& heavy=powerAttack(PowerStyle::Sword);
            at=heavy.contact;reach=heavy.reach+radius*.25f;
        }else if(weapon==Kind::Dagger){
            check(g.useMeleeSkill(Skill::DoubleThrust,axis),"start double thrust test");
            at=SkillDaggerSecond;reach=SkillDaggerReach+radius+SpearTipRadius;
        }else{
            check(g.attack(axis),"begin moving axe or spear test");
            at=weapon==Kind::Axe?AxeImpactFrame/60.f:SpearImpactTime;reach=MeleeRange;
        }
        g.swing=g.meleeDuration-at+.01f*powerAttackRate(g.activePowerMelee());
        Game contact=g;contact.update(.01f,motion,false);
        V tip=axis*reach;
        if(weapon==Kind::Spear){
            const V ray=contact.spearContact(false).ray;
            tip=ray+normalized(ray)*radius;
        }
        const V target=contact.player+tip+motion*.04f;
        g.enemies.push_back({81,2,target,target,200,200});g.enemies[0].windup=3;
        Game split=g;split.update(.01f,motion,false);
        g.update(.05f,motion,false);
        check(g.enemies[0].hp==split.enemies[0].hp&&(g.enemies[0].hp<200)==(sign<0),
              "both directions use the actual hero position at contact, including the second dagger thrust");
    }
    {
        Game g;
        const float damage=g.incomingDamage(9,DamageType::Physical);
        g.takeMonsterDamage(damage,g.player);
        check(std::abs(g.hp-92.35f)<.001f&&g.displayedHp()==92&&g.effects.back().text=="-8",
              "fractional armor retains exact HP and shows the HUD loss");
        g.takeMonsterDamage(damage,g.player);
        g.takeMonsterDamage(damage,g.player);
        check(g.displayedHp()==77&&g.effects.back().text=="-7","consecutive hits account for the previous fractional remainder");
        g.hp=.05f;
        check(!g.dead()&&g.displayedHp()==1,"positive fractional HP still shows a living hero");
        check(g.potion(Kind::Health)&&g.displayedHp()==50&&g.effects.back().text=="+49 HP","healing from the last visible point matches the HUD");
        g.takeMonsterDamage(200,g.player);
        check(g.dead()&&g.displayedHp()==0&&g.effects.back().text=="-50","lethal damage only reports HP actually lost");
    }
    const V directions[]={{1,-1},{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1},{0,-1}};
    for(V direction:directions){
        Game reach=emptyArena();V position=reach.player+normalized(direction)*2.06f;
        reach.enemies.push_back({0,1,position,position,100,100});
        const V rear=reach.player-normalized(direction)*1.1f;
        reach.enemies.push_back({1,1,rear,rear,100,100});
        reach.aimMelee(direction*-1);
        check(reach.beginMeleeHold(direction*-1)&&reach.releaseMeleeHold(direction)&&reach.enemies[0].hp<100,
              "a sword tap reaches 2.06 map units forward in each direction, using the release aim");
        check(reach.enemies[1].hp==100&&reach.combatImpacts.size()==1,"a sword tap leaves the nearer rear enemy unharmed");
        Game fists=emptyArena();fists.equipment[0]={};
        for(float distance:{.96f,1.14f,-.87f,1.55f}){
            const V at=fists.player+normalized(direction)*distance;
            fists.enemies.push_back({100+int(fists.enemies.size()),2,at,at,200,200});fists.enemies.back().windup=.8f;
        }
        check(fists.beginMeleeHold(direction*-1)&&fists.releaseMeleeHold(direction)&&fists.enemies[0].hp==200,"jab winds up before hitting");
        for(int i=0;i<10;i++)fists.update(1.f/60,{},false);
        check(fists.enemies[0].hp<200&&fists.enemies[0].hp>=198&&fists.enemies[1].hp==200&&fists.enemies[2].hp==200&&fists.enemies[3].hp==200,"only one close enemy ahead takes the weak fist hit");
        for(float reach:{1.32f,1.48f}){
            Game jab=emptyArena();jab.equipment[0]={};
            V at=jab.player+normalized(direction)*reach;
            jab.enemies.push_back({100,2,at,at,200,200});jab.enemies.back().windup=.8f;
            jab.beginMeleeHold(direction);jab.releaseMeleeHold(direction);
            for(int i=0;i<10;i++)jab.update(1.f/60,{},false);
            check((jab.enemies[0].hp<200)==(reach<Game::PunchReach),"right jab contact follows its extended reach");
        }
        for(Kind weapon:{Kind::Axe,Kind::CopperHatchet,Kind::BasaltCleaver}){
            Game group=emptyArena();
            group.equipment[0]=item(weapon);
            const V forward=normalized(direction),side{-forward.y,forward.x};
            for(V offset:{forward*1.55f+side*.68f,forward*1.55f-side*.68f,forward*-1.45f}){
                const V at=group.player+offset;
                group.enemies.push_back({100+int(group.enemies.size()),2,at,at,200,200});
                group.enemies.back().windup=.8f;
            }
            check(group.beginMeleeHold(direction*-1)&&group.releaseMeleeHold(direction),"aim a short chop on release");
            for(int i=0;i<AxeImpactFrame;i++)group.update(1.f/60,{},false);
            check(group.enemies[0].hp<200&&group.enemies[1].hp<200&&group.enemies[2].hp==200,
                  "both enemies in front take damage without striking a closer enemy behind the hero");
        }
        Game far=emptyArena();position=far.player+normalized(direction)*2.2f;
        far.enemies.push_back({0,1,position,position,100,100});
        far.attack(direction);check(far.enemies[0].hp==100,"extended sword cannot hit beyond its 2.1 unit reach");
    }
    Game g=emptyArena();g.enemies.push_back({0,1,{16,15},{16,15},500,500});
    g.aimMelee({1,0});
    g.enemies[0].attack=99;
    for(int i=0;i<60;i++)g.update(1.f/60,{},false);
    check(g.enemies[0].hp==500&&cueCount(g,Cue::Swing)==0,"nearby monster never starts an automatic player attack");
    g.update(1.f/60,{},true);float afterPress=g.enemies[0].hp;
    check(afterPress<500&&cueCount(g,Cue::Swing)==1,"one left mouse press causes one sword swing");
    for(int i=0;i<120;i++)g.update(1.f/60,{},false);
    check(g.enemies[0].hp==afterPress&&cueCount(g,Cue::Swing)==1,"no new press means no repeated attacks after cooldown");
    g.update(1.f/60,{},true);
    check(g.enemies[0].hp<afterPress&&cueCount(g,Cue::Swing)==2,"a second press produces exactly one second swing");
    for(int type=0;type<EnemyTypeCount;type++){
        Game arena=emptyArena();Enemy foe{0,type,{15,15},{15,15},100,100};
        float expected=damageAfterArmor(20,enemyInfo(type).defense);arena.hit(foe,20);
        check(std::abs(foe.hp-(100-expected))<.001f,"displayed enemy defense is used by received damage");
        arena.enemies.push_back({0,type,{15.2f,15},{15.2f,15},100,100});arena.enemies[0].windup=.01f;
        float received=arena.incomingDamage(float(enemyInfo(type).attack),enemyInfo(type).attackType);
        if(type==CopperOwl){
            auto& bird=arena.enemies[0];bird.owlFlight=ridge::Flight::Dive;bird.owlClock=ridge::Dive-.01f;
            bird.owlFrom=bird.pos;bird.owlTarget=arena.player;
        }
        arena.update(.02f,{},false);
        check(std::abs(arena.hp-(100-received))<.001f,"displayed enemy attack is used by outgoing damage");
        check(arena.combatImpacts.size()==2&&arena.combatImpacts.back().material==ImpactMaterial::Armor&&
              arena.combatImpacts.back().type==enemyInfo(type).attackType,
              "enemy melee contact emits one hero burst with its damage type");
        Game feedback=emptyArena();
        V point=feedback.player+V{1.95f,0};
        feedback.enemies.push_back({0,type,point,point,100,100});
        auto& target=feedback.enemies[0];
        target.attack=target.windup=10;
        check(feedback.attack({1,0})&&feedback.combatImpacts.size()==1&&length(target.hitLean())>.01f,
              "all enemy types spark and visibly lean on a normal player strike");
        check(feedback.combatImpacts[0].material==impactMaterial(type),"hit particles retain the struck enemy material");
        const V initial=target.hitLean();
        const float halfReaction=enemyHitRecovery(type)*.5f;
        for(int tick=0;tick<4;tick++)feedback.update(halfReaction/4,{},false);
        check(length(target.hitLean())>0&&target.hitLean().x*initial.x<0&&distance(target.pos,point)<.001f,
              "hit reaction returns through a counter-sway without changing world position");
        const float finish=std::max(EnemyImpactLife,enemyHitRecovery(type))+.025f;
        for(int tick=0;tick<8;tick++)feedback.update((finish-halfReaction)/8,{},false);
        check(feedback.combatImpacts.empty()&&length(target.hitLean())==0,"impact particles and reaction expire");
    }
    check(impactMaterial(0)==ImpactMaterial::Slime&&impactMaterial(3)==ImpactMaterial::Stone&&
          impactMaterial(7)==ImpactMaterial::Bark,"slime, stone guardian and treant use distinct impact materials");
    Game feedback=emptyArena();V point=feedback.player+V{1,0};
    feedback.enemies.push_back({0,0,point,point,1,1});
    feedback.explode(point,20,true);
    check(feedback.combatImpacts.size()==1&&feedback.combatImpacts[0].critical&&
          feedback.combatImpacts[0].type==DamageType::Magic&&!feedback.enemies[0].alive,
          "lethal spell impacts still leave a visible burst");
    for(int type:{3,7})for(int fps:{30,60,120}){
        Game arena=emptyArena();V p=arena.player+V{1.18f,0};
        arena.enemies.push_back({13,type,p,p,500,500});
        auto& foe=arena.enemies[0];foe.boulderCd=10;
        const float dt=1.f/fps,contact=meleeWindup(type);
        arena.update(dt,{},false);
        check(foe.windup==contact&&foe.heavyMeleePhase()==0,"heavy melee opens with the complete visible windup");
        Game dodge=arena;
        int frame=0;
        while(foe.windup>0&&frame++<fps*2){
            if(dodge.enemies[0].windup<=.1f&&!dodge.rolling()&&dodge.rollCd<=0)
                dodge.startRoll({-1,0});
            dodge.update(dt,{},false);
            if(foe.windup>dt+.00001f)check(arena.hp==100,"heavy melee deals no damage before the contact pose");
            arena.update(dt,{},false);
        }
        check(std::abs(frame*dt-contact)<=dt+.00001f&&foe.strike>0&&arena.hp<100,
              "heavy melee hits on the authored contact and enters recovery");
        check(dodge.hp==100&&dodge.combatImpacts.empty(),"rolling before the heavy impact avoids damage and the hit burst");
        const float hp=arena.hp;
        for(int i=0;i<int(meleeRecovery(type)*fps);i++)arena.update(dt,{},false);
        check(arena.hp==hp,"heavy melee recovery never deals a second hit");
    }
}

