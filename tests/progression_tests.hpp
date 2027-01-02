#pragma once

void earnLevel(Game& g){g.xp=experienceForLevel(1)-1;Enemy foe{90,0,g.player,g.player,1,1};g.hit(foe,10);}
void recoveryTimingTests(){
    const auto base=emptyArena();
    for(int missing:{1,35,36}){
        Game g=base;g.mana=g.maxMana()-missing;g.manaRegenTime=4.98;
        check(g.potion(Kind::Mana)&&g.spell({1,0}),"refill then spend mana on the same frame");
        const float after=g.mana;g.update(.04f,{},false);
        check(g.mana==after+(missing>35?1:0),"only a partial refill can retain regeneration progress");
    }
    for(int hz:{20,60,100,120,240}){
        auto g=base;g.hp=1;g.mana=1;
        check(g.potion(Kind::Health),"drink health potion before shared cooldown");
        for(int n=1;n<hz*65/100;n++)g.update(1.f/hz,{},false);
        check(!g.potion(Kind::Mana),"cannot bypass recovery by switching potion");
        g.update(1.f/hz,{},false);
        check(g.potion(Kind::Mana),"a different potion works on the first frame after recovery");
    }
    for(int hz:{20,60,144,332}){
        auto g=base;g.learnedSpells=AllSpells;
        check(g.chooseSpell(Spell::LightningOrb)&&g.spell({1,0}),"begin the longest shared projectile cooldown");
        for(int n=1;n<7*hz/2;n++)g.update(1.f/hz,{},false);
        check(g.chooseSpell(Spell::Fireball)&&!g.spell({1,0}),"changing spells cannot shorten recovery");
        g.update(1.f/hz,{},false);
        check(g.spell({1,0}),"cast immediately after three and a half seconds");
    }
    for(int i=0;i<SkillCount;i++){
        auto g=base;const auto skill=Skill(i);const auto& profile=skillProfile(skill);
        g.skillRanks[i]=1;g.hp=1;
        if(skill!=Skill::Healing)g.equipment[0]=item(profile.weapon);
        auto activate=[&](){
            if(skill==Skill::Healing)return g.heal();
            if(skill!=Skill::PiercingArrow)return g.useMeleeSkill(skill,{1,0});
            if(!g.preparePiercingArrow()||!g.beginBow({1,0}))return false;
            g.bowDrawTime=BowDrawDuration;return g.releaseBow();
        };
        check(activate(),"start skill recharge");
        for(int n=1;n<std::lround(60*profile.cooldown);n++)g.update(1.f/60,{},false);
        check(!g.skillAllowed(skill),"the last tick of a skill cooldown still blocks it");
        g.update(1.f/60,{},false);
        check(activate(),"reactivate the skill on the first ready frame");
    }
}
void allocationPreviewTests(){
    const auto base=emptyArena();
    for(auto weapon:{Kind::None,Kind::Sword,Kind::Bow})for(const auto& ammo:AmmoTypes)for(bool gift:{false,true}){
        auto g=base;
        g.equipment[0]=weapon==Kind::None?Item{}:item(weapon);
        if(weapon==Kind::Bow){
            g.bag[10]=item(ammo.kind);
            check(g.selectAmmo(ammo.kind),"preview uses the chosen ammunition");
        }
        earnLevel(g);
        g.attackSeconds=gift?60:0;
        const int shown=g.displayedAttack(5);
        check(g.distribute({5,0,0,0,0,0})&&shown==g.displayedAttack(),"attack preview matches committed points with and without a weapon and shrine");
        if(weapon==Kind::None){
            check(shown==(gift?3:2)&&g.damage()==2,"fists do not get weapon strength or gear bonuses");
            g.equipment[0]=item(Kind::Sword);
            check(g.damage()==base.damage()+10,"equipping the sword applies the strength earned empty-handed");
        }
    }
    for(bool developer:{false,true}){
        auto g=base;
        g.equipment[2]=item(Grimoires[0].kind);
        g.developerSession=developer;
        g.level=developer?100:2;
        g.attributePoints=5;g.allocationRequired=true;
        const int hp=g.maxHp(3),mana=g.maxMana(2);
        check(g.distribute({0,0,0,0,3,2})&&hp==g.maxHp()&&mana==g.maxMana(),"HP and mana previews include current book and developer floors");
    }
}
void progressionTests(){
    recoveryTimingTests();
    allocationPreviewTests();
    check(experienceForLevel(1)==100&&experienceForLevel(2)==204&&experienceForLevel(3)==312&&experienceForLevel(5)==540,"new XP curve is slower with increasing per-level increments");
    for(int level=1;level<100000;level+=31)check(experienceForLevel(level+1)>experienceForLevel(level)&&experienceForLevel(level)>std::int64_t(level)*80,"XP cost rises and remains above the old curve across the supported save range");
    Game boundary=emptyArena();boundary.xp=experienceForLevel(1)-enemyInfo(0).experience-1;Enemy first{92,0,boundary.player,boundary.player,1,1};boundary.hit(first,10);
    check(boundary.level==1&&boundary.xp==experienceForLevel(1)-1&&!boundary.allocationRequired,"one XP below the threshold cannot advance early");
    Game start=emptyArena();
    check(start.mana==100&&start.maxMana()==100&&start.maxHp()==100,"new hero starts with 100 mana and 100 HP");
    check(start.magicDamage()>start.damage(),"initial fireball damage is greater than sword damage");
    earnLevel(start);
    check(start.level==2&&start.attributePoints==5&&start.allocationRequired,"one level grants five points and requires the allocation menu");
    start.enemies.push_back({0,0,{17,15},{17,15},100,100});start.enemies.back().windup=.01f;
    start.fireballs.push_back({{16,15},{8,0},8,28});start.mana=50;start.manaRegenTime=4.99f;
    V position=start.player,enemy=start.enemies.back().pos,ball=start.fireballs[0].pos;
    float time=start.time,health=start.hp;
    for(int i=0;i<120;i++)start.update(1.f/60,{1,0},true);
    check(distance(start.player,position)==0&&distance(start.enemies.back().pos,enemy)==0&&distance(start.fireballs[0].pos,ball)==0,
        "level pause freezes player, monsters and flying projectiles");
    check(start.time==time&&start.hp==health&&start.mana==50&&start.enemies.back().windup==.01f,
        "level pause freezes clocks, enemy strikes and mana regeneration");
    check(!start.attack()&&!start.spell()&&!start.startRoll({1,0})&&!start.use({Place::Bag,1}),"no combat or potion action can bypass mandatory level pause");
    Attributes partial{1,1,1,0,0,0},negative{-1,0,0,0,0,6},extra{6,0,0,0,0,0};
    check(!start.distribute(partial)&&!start.distribute(negative)&&!start.distribute(extra)&&start.attributePoints==5,
        "incomplete, negative and oversized allocations do not spend points");
    check(start.distribute({1,1,0,0,2,1})&&start.skillAllocationPending()&&start.attributePoints==0,"valid attributes advance to mandatory skill allocation");
    start.update(.05f,{1,0},true);check(start.time==time,"world stays frozen between attribute and skill confirmations");
    check(start.trainSkills({1,0})&&!start.allocationRequired,"skill confirmation resumes the game atomically");
    check(start.damage()==16&&start.magicDamage()==31&&start.maxHp()==120&&start.maxMana()==105,"allocated attributes change physical damage, magic damage, HP and mana separately");
    check(!start.distribute({5,0,0,0,0,0}),"a confirmed level cannot spend the same points again");
    start.update(.05f,{},false);check(start.time>time&&(start.fireballs.empty()||distance(start.fireballs[0].pos,ball)>0),"projectiles and clocks resume after confirmation");

    Game multi=emptyArena();multi.xp=experienceForLevel(1)+experienceForLevel(2)+10;Enemy foe{90,0,multi.player,multi.player,1,1};multi.hit(foe,10);
    check(multi.level==3&&multi.attributePoints==10&&multi.allocationRequired,"two simultaneous level gains provide ten points");
    check(multi.distribute({0,0,0,0,5,5})&&multi.maxHp()==150&&multi.maxMana()==125,"multiple levels preserve exact 10 HP and 5 mana per point");
    for(int index=0;index<AttributeCount;index++){
        Game build=emptyArena();earnLevel(build);Attributes allocation{};allocation[index]=5;build.distribute(allocation);
        check(build.damage()==(index==0?24:14)&&build.magicDamage()==(index==1?43:28),"strength and magic power affect only their own attack type");
        check(build.maxHp()==(index==4?150:100)&&build.maxMana()==(index==5?125:100),"HP and mana growth comes only from the corresponding attribute");
        check(build.incomingDamage(25,DamageType::Physical)==(index==2?21.4f:23.65f),"physical defense reduces physical damage only");
        check(build.incomingDamage(25,DamageType::Magic)==(index==3?22.75f:25),"magic defense reduces magical damage only");
    }
    for(int fps:{30,60,120}){
        Game mana=emptyArena();mana.mana=0;
        for(int i=0;i<fps*5-1;i++)mana.update(1.f/fps,{},false);
        check(mana.mana==0,"mana is not restored before five seconds");
        mana.update(1.f/fps,{},false);check(mana.mana==1,"one mana point is restored at five seconds at any FPS");
        for(int i=0;i<fps*10;i++)mana.update(1.f/fps,{},false);
        check(mana.mana==3,"mana restores three points in fifteen seconds at any FPS");
    }
    Game full=emptyArena();full.manaRegenTime=4.9f;full.update(.05f,{},false);full.spell({1,0});
    for(int i=0;i<98;i++)full.update(.05f,{},false);
    check(full.mana==90,"full mana cannot bank regeneration time before a spell");
    for(int i=0;i<2;i++)full.update(.05f,{},false);
    check(full.mana==91,"regeneration restarts normally after spending mana");
    full.mana=100;for(int i=0;i<200;i++)full.update(.05f,{},false);check(full.mana==100,"mana regeneration respects maximum capacity");

    Game manaCost=emptyArena();manaCost.mana=10;
    check(manaCost.spell({1,0})&&manaCost.mana==0&&manaCost.fireballs.size()==1,"fireball consumes exactly ten mana and creates one projectile");
    check(!manaCost.spell({1,0})&&manaCost.mana==0&&manaCost.fireballs.size()==1,"cooldown cannot create a duplicate fireball");
    manaCost.spellCd=0;manaCost.mana=9;
    check(!manaCost.spell({1,0})&&manaCost.mana==9&&manaCost.fireballs.size()==1,"insufficient mana does not consume resources or create a projectile");
    manaCost.chooseSpell(Spell::None);manaCost.mana=100;
    check(!manaCost.spell({1,0})&&manaCost.mana==100,"casting requires an equipped spell");
    check(manaCost.chooseSpell(Spell::Fireball)&&manaCost.spell({1,0}),"choosing fireball enables casting again");
    for(int type=0;type<EnemyTypeCount;type++){
        Game magic=emptyArena();V target{19,15};magic.enemies.push_back({0,type,target,target,100,100});magic.enemies[0].windup=100;
        magic.spell({1,0});check(magic.enemies[0].hp==100,"fireball must travel before dealing damage");
        for(int i=0;i<30;i++)magic.update(.05f,{},false);
        float expected=100-damageAfterArmor(28,magic.enemies[0].magicDefense());
        check(std::abs(magic.enemies[0].hp-expected)<.001f&&magic.fireballs.empty(),"fireball uses magical resistance and damages its victim once");
    }
    Game blocked=emptyArena();blocked.props.push_back({{17,15},0,1});V target{21,15};
    blocked.enemies.push_back({0,0,target,target,100,100});blocked.enemies[0].windup=100;blocked.spell({1,0});
    for(int i=0;i<30;i++)blocked.update(.05f,{},false);
    check(blocked.enemies[0].hp==100&&blocked.fireballs.empty(),"scenery stops a fireball before a distant enemy");
    Game far=emptyArena();target={26,15};far.enemies.push_back({0,0,target,target,100,100});far.enemies[0].windup=100;far.spell({1,0});
    for(int i=0;i<30;i++)far.update(.05f,{},false);
    check(far.enemies[0].hp==100&&far.fireballs.empty(),"fireball expires instead of reaching targets beyond its range");
    Game group=emptyArena();group.xp=experienceForLevel(1)-5;
    group.enemies.push_back({0,0,{18,15},{18,15},1,36});group.enemies.push_back({1,0,{18.1f,15.5f},{18.1f,15.5f},1,36});
    group.enemies[0].windup=group.enemies[1].windup=100;group.spell({1,0});
    for(int i=0;i<30&&!group.allocationRequired;i++)group.update(.05f,{},false);
    check(group.kills==2&&group.attributePoints==5&&group.allocationRequired&&group.ground.empty()&&group.findCorpse(group.enemies[0].id)&&group.findCorpse(group.enemies[1].id),
        "fireball explosion finishes all nearby hits and corpse loot before level pause");
}

