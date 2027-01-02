#pragma once

bool runControlsQA(){
    fs::create_directories("qa-v13");std::ofstream report("qa-v13/controls-tests.txt");int checks=0,failures=0;
    auto check=[&](bool ok,const char* label){checks++;if(!ok)failures++;report<<(ok?"PASS: ":"FAIL: ")<<label<<'\n';report.flush();};
    auto reset=[](){playClock.cancel();game=Game{};bagScroll={};game.props.clear();game.enemies.clear();game.ground.clear();game.player={15,15};
        game.learnedSpells=spellBit(Spell::Fireball);game.chooseSpell(Spell::Fireball);
        welcome=help=paused=audioOpen=statsOpen=skillsOpen=spellBookOpen=spellLessonOpen=false;quickPickerSlot=-1;dragging={};inventoryClicks.clear();mouse={0,0};nearbyPage=0;};
    auto pointAt=[](Rectangle r){mouse={r.x+r.width/2,r.y+r.height/2};};
    for(auto here:{WorldLocation::Desert,WorldLocation::Volcano}){
        reset();game.activateField(here);game.player={73,73};game.messageTime=0;
        check(!useNearbyFieldExit()&&!game.messageTime&&!game.inTower(),"E away from the gate never prompts for Eldrin");
        check(!activatePortal()&&game.messageTime>0,"direct click still explains an out-of-reach gate");
        game.player=game.inVolcano()?VolcanoPortal:DesertPortal;
        check(useNearbyFieldExit()&&game.inTower(),"E at the gate still takes the hero to Eldrin");
    }
    reset();prepareCanvas(1.f);
    {
        game.bag[12]=item(Kind::Arrow,0,20);
        const Slot pack{Place::Bag,12};
        const V origin=game.player;
        const double before=game.time;
        auto dropPart=[&]{
            beginDrag(pack);mouse=screen(origin+V{-1,1});
            finishGameplayFrame(.03,{1,0},false,true,false);
        };
        dropPart();
        finishGameplayFrame(.10,{1,0},true,false,false);
        check(stack_picker::active()&&!gameplayInputAllowed()&&game.time==before&&distance(game.player,origin)==0&&
              game.ground.empty()&&game.bag[12].count==20,"pending stack drop stops the clock before the release frame");
        pointAt(stack_picker::back);stack_picker::pointer(true,true,false);
        check(!stack_picker::active()&&game.bag[12].count==20&&game.ground.empty(),"cancel preserves the whole stack");
        dropPart();
        mouse={stack_picker::centerX(),473};stack_picker::pointer(true,true,false);
        mouse.x=stack_picker::startX+stack_picker::span*6/19;stack_picker::pointer(false,false,true);
        const bool released=stack_picker::pending.amount==7&&stack_picker::confirm();
        check(released&&game.bag[12].count==13&&game.ground.size()==1&&game.ground.front().value.count==7,
              "dragging the horizontal handle releases exactly seven arrows");
        if(released&&game.ground.size()==1){
            const Slot pile{Place::Ground,game.ground.front().id};
            auto take=[&](Slot target){
                beginDrag(pile);pointAt(target.place==Place::Equip?equipRect(target.index):bagRect(target.index));finishDrag();
            };
            take(pack);
            stack_picker::change(-4);
            check(stack_picker::confirm()&&game.bag[12].count==13&&game.bag[5].count==23&&game.get(pile)&&game.get(pile)->count==4,
                  "partial pickup retains ground identity and fills the first compatible stack");
            const int prior=game.ammoCount();
            take({Place::Equip,0});
            check(stack_picker::active()&&stack_picker::confirm()&&!game.get(pile)&&game.equipment[0].kind==Kind::Sword&&
                  game.ammoCount()==prior+4,"last portion clears ground and selects ammo without displacing a weapon");
        }
        stack_picker::cancel();
        game.addGround(item(Kind::Mana,0,12),origin);
        const Slot ground{Place::Ground,game.ground.back().id};
        for(auto& it:game.bag)it=item(Kind::Helmet);
        game.bag[0]=item(Kind::Mana,0,96);
        stack_picker::request(ground,{Place::Bag,0});
        check(!stack_picker::active()&&game.get(ground)&&game.get(ground)->count==12&&game.bag[0].count==96&&
              game.message=="Brak miejsca w plecaku."&&game.messageTime>0,"full backpack rejects a pickup before the quantity prompt");
        game.bag[4]={};
        game.get(ground)->count=111; // a legacy pile requires two cells plus the existing stack
        stack_picker::request(ground,{Place::Bag,1});
        check(stack_picker::pending.limit==102&&stack_picker::confirm()&&game.get(ground)&&
              game.get(ground)->count==9&&game.bag[0].count==99&&game.bag[4].count==99&&game.bag[1].kind==Kind::Helmet,
              "picker offers precisely the available capacity and keeps occupied cells intact");
        stack_picker::request(ground,{Place::Bag,0});
        check(!stack_picker::active()&&game.get(ground)&&game.get(ground)->count==9,"full backpack leaves the pile in place");
        stack_picker::cancel();reset();
        game.addGround(item(Kind::Mana,0,96),origin);
        game.bag[10]=item(Kind::Mana,0,7);
        const Slot destination{Place::Ground,game.ground.back().id};
        stack_picker::request({Place::Bag,10},destination);
        check(stack_picker::pending.limit==3&&stack_picker::confirm()&&game.get(destination)->count==99&&
              game.bag[10].count==4,"a partial drop tops up a matching pile without losing the remainder");
        game.bag[10]=item(Kind::Shield);
        pointAt(lootRect(0));
        check(hoverSlot().place==Place::Ground,"pile in first nearby slot");
        beginDrag({Place::Bag,10});finishDrag();
        check(game.bag[10].empty()&&game.get(destination)&&game.get(destination)->count==99&&
              game.ground.size()==2&&game.ground.back().value.kind==Kind::Shield,
              "dropping gear over a stack cannot bypass the pickup dialog by swapping");
        reset();
    }
    {
        bool grounded=true;
        for(int i=1;i<ItemKindCount;i++){
            const auto contact=ground_items::feet[i];
            const auto target=ground_items::wornSpan(Kind(i));
            grounded&=contact.bottom>0&&contact.bottom<28*contact.scale&&contact.extent>0&&
                       (target>0?std::abs(contact.extent-target)<.01f:contact.bottom<=15);
        }
        check(grounded,"all ground icons have a measured visible bottom, including vials and books");
        auto halo=LoadImageFromTexture(ground_items::selection);
        int edge=0;
        if(halo.data){
            for(int y=0;y<halo.height;y++)for(int x=0;x<halo.width;x++){
                const auto a=GetImageColor(halo,x,y).a;
                edge+=a>48&&a<248;
            }
            UnloadImage(halo);
        }
        check(edge>400&&ground_items::selection.mipmaps>1,"ground selection has smooth coverage and mipmaps");
        for(int slots=InitialBagSlots;slots<=MaxBagSlots;slots+=BagUpgradeSlots){
            game.bag.assign(slots,{});
            std::fill_n(game.bag.begin(),BagSize,item(Kind::Sword));
            check(!bagScroll.last(),"25 occupied slots fit without a scrollbar");
            game.bag.back()=item(Kind::Armor);
            check(bagScroll.last()>0,"26 occupied slots enable scroll");
            pointAt(bagRect(4));
            bagScroll.pointer(false,-10,false,false,false);pointAt(bagRect(24));
            check(hoverSlot().index==slots-1&&bagScroll.first()==slots-25,"last purchased row is clickable");
            game.bag[3]={};
            bagScroll.pointer(false,10,false,false,false);
            pointAt(bagRect(3));
            check(!bagScroll.last()&&bagScroll.first()==0&&hoverSlot().index==slots-1&&game.bag[3].empty(),
                  "a late item stays visible in the gap with its own drag index");
            game.bag[4]={};game.bag[slots-2]=item(Kind::Ring);
            check(bagIndex(3)==slots-2&&bagIndex(4)==slots-1&&bagIndex(5)==5,
                  "sparse backpack projects two distinct items without moving neighbours");
        }
        reset();
        using namespace hero_motion;
        for(int frame=0;frame<=24;frame++){
            auto pose=evaluate(0,0,0,0);
            const auto key=scout_gesture::sample(scout_keys::jab,frame/24.f);
            scout_gesture::body(pose,key,true);
            scout_gesture::looseHand(pose,false,0,0);scout_gesture::looseHand(pose,true,0,0);
            scout_gesture::rightJab(pose,key);
            scout_gesture::unarmedStance(pose,nullptr);
            const auto shoulder=pose.world[data::UpperArmL].p,elbow=pose.world[data::ForearmL].p;
            const auto fist=pose.world[data::HandL].p,idle=pose.world[data::HandR].p;
            check(shoulder.x<0&&idle.x>0&&idle.z<33&&std::abs(length(shoulder-elbow)-13)<.01f&&
                  std::abs(length(elbow-fist)-13)<.01f,"anatomical right hand only, both arm segments retain their lengths");
            if(frame==9)check(fist.y>32&&length(fist-shoulder)>25.96f,"full right extension on the exact damage frame");
        }
    }
    {
        const float initialScale=renderScale;
        const int initialWidth=WorldW,initialHeight=WorldH;
        auto tangentDrop=[&](int seed,WorldLocation realm,int width,int height,V from,V to){
            reset();game=Game(seed);
            if(realm!=WorldLocation::Forest)game.activateField(realm);
            if(realm==WorldLocation::Ridge)game.ridgeLight={true,true,true};
            const auto view=DisplayLayout::fit(width,height);
            renderScale=view.zoom;WorldW=view.logicalWidth-SidebarWidth;WorldH=view.logicalHeight;
            game.player=from;game.bag[12]=item(Kind::Mana,0,9);
            const auto before=game.ground.size();
            mouse=screen(to);
            check(game.canDropAt(to)&&!game.canDropAt(toWorld(mouse)),"Only the edge of the cursor pixel is within reach");
            beginDrag({Place::Bag,12});finishDrag();
            check(stack_picker::active()&&stack_picker::confirm(),"full drop after confirming a stack on a boundary");
            const auto& ground=game.ground;
            check(game.bag[12].empty()&&ground.size()==before+1&&ground.back().value.count==9&&
                  game.canDropAt(ground.back().pos)&&screen(ground.back().pos).x==mouse.x&&screen(ground.back().pos).y==mouse.y,
                  "Drop stays in the indicated pixel and is immediately reachable");
            if(ground.size()!=before+1)return;
            const Slot onGround{Place::Ground,ground.back().id};
            mouse=screen(from+normalized(to-from)*3.f);
            if(hoverSlot().place==Place::Ground){
                // Do not implicitly collect a different stack behind the pointer.
                game.bag[13]=item(Kind::Health);
                beginDrag({Place::Bag,13});finishDrag();
                check(game.bag[13].empty()&&game.get(onGround)&&game.get(onGround)->count==9&&ground.size()==before+2&&
                      ground.back().value.kind==Kind::Health,"unrelated piles remain separate on the same spot");
                if(ground.size()==before+2)check(game.transfer({Place::Ground,ground.back().id},{Place::Bag,13}),
                      "the other pile remains separately accessible");
            }
            check(game.transfer(onGround,{Place::Bag,12})&&ground.size()==before,
                  "Item placed at the edge can be retrieved");
            game.bag[14]=item(Kind::Health);
            check(!game.canDropAt(dropPositionAt(mouse))&&hoverSlot().place==Place::None,
                  "The second drag ends beyond reach on an empty patch");
            beginDrag({Place::Bag,14});finishDrag();
            check(game.bag[14].kind==Kind::Health&&game.ground.size()==before,"An out-of-reach drag stays in the bag");
        };
        tangentDrop(778049,WorldLocation::Ridge,1280,720,{35.6773376f,99.8332291f},{37.423172f,101.622658f});
        tangentDrop(1033360,WorldLocation::Forest,3440,1440,{138.467422f,116.151382f},{140.235886f,114.384323f});
        tangentDrop(1964158,WorldLocation::Forest,1280,720,{43.8566017f,22.5448723f},{41.7481842f,21.2015285f});
        tangentDrop(2068391,WorldLocation::Desert,1366,768,{21,41},{23.1971931f,39.8073807f});
        tangentDrop(2792345,WorldLocation::Desert,1280,720,{10,128},{8.62487888f,125.91217f});
        renderScale=initialScale;WorldW=initialWidth;WorldH=initialHeight;
    }
    for(bool bow:{false,true})for(bool available:{false,true}){
        reset();mouse={750,436};
        game.shrines={};game.shrines[Game::SpeedGift][0]={game.player+V{-2,0},!available,0};
        if(bow)game.equipment[0]=item(Kind::Bow);
        check(bow?game.beginBow({1,0}):game.beginMeleeHold({1,0}),"prepare a release by the shrine");
        for(int i=0;i<20;i++)game.update(.05f,{},false);
        const auto start=game.time;
        check(interactInReach(false),"a spent or available shrine consumes only the interaction key");
        finishGameplayFrame(.02f,{},false,true,false);
        check(game.time>start&&!game.holdingMelee()&&!game.bowDrawing,"field interaction still processes button up and the world clock");
        const bool released=bow?game.arrows.size()==1:game.swing>0;
        check(released!=available&&(game.speedSeconds>0)==available,"only a successful blessing cancels a held attack");
    }
    reset();game.activateField(WorldLocation::Desert);game.player=DesertFountains[0]+V{1.8f,0};
    game.fountainUsed[0]=true;
    check(game.startRoll({0,1})&&interactInReach(false),"a dry fountain can be passed during a dodge");
    const float rollBefore=game.rollRemaining;
    finishGameplayFrame(.02f,{},false,false,false);
    check(game.rollRemaining<rollBefore&&game.rolling(),"E at the fountain does not stall the dodge");
    reset();
    auto key=[](int code){return [code](int keyCode){return code==keyCode;};};
    const Spell order[]={Spell::Fireball,Spell::IceShard,Spell::LightningOrb,Spell::FireRain,Spell::StoneSkin,Spell::Fury};
    const int row[]={KEY_ONE,KEY_TWO,KEY_THREE,KEY_FOUR,KEY_FIVE,KEY_SIX};
    const int pad[]={KEY_KP_1,KEY_KP_2,KEY_KP_3,KEY_KP_4,KEY_KP_5,KEY_KP_6};
    game.learnedSpells=AllSpells;game.hp=15;game.mana=14;
    const auto healthCount=game.bag[0].count,manaCount=game.bag[1].count;
    for(int i=0;i<6;i++)for(int k:{row[i],pad[i]}){
        game.chooseSpell(Spell::None);gameplayShortcuts(key(k));
        check(game.selectedSpell==order[i]&&!spellBookOpen,"number row and keypad follow book order");
        check(game.hp==15&&game.mana==14&&game.bag[0].count==healthCount&&game.bag[1].count==manaCount&&
              game.fireballs.empty()&&!game.rain.waveDamage&&game.spellRemaining(order[i])==0,
              "spell selection does not cast or drink either potion");
    }
    game.mana=game.maxMana();
    check(castGameplaySpell()&&game.enchantmentTime(Spell::Fury)==15,"C casts the numbered selection");
    gameplayShortcuts(key(KEY_TWO));gameplayShortcuts(key(KEY_SIX));
    check(game.selectedSpell==Spell::Fury&&game.spellRemaining(Spell::Fury)==45&&
          game.enchantmentTime(Spell::Fury)==15&&!castGameplaySpell(),"switching preserves active effects and cooldowns");
    openSpellBook();
    check(selectSpellShortcut(key(KEY_KP_4))&&!spellBookOpen&&game.selectedSpell==Spell::FireRain,
          "ordinary book supports keypad selection");
    reset();game.hp=10;game.mana=10;
    gameplayShortcuts(key(KEY_TWO));
    check(game.selectedSpell==Spell::Fireball&&game.mana==10&&game.hp==10,"locked hotkey preserves current spell and potions");
    game.learnedSpells|=spellBit(Spell::Fury);
    gameplayShortcuts(key(KEY_SIX));
    check(game.selectedSpell==Spell::Fury,"unlearned slots do not renumber later spells");
    openSpellBook();
    check(!selectSpellShortcut(key(KEY_FOUR))&&spellBookOpen&&!spellBookNotice.empty()&&game.selectedSpell==Spell::Fury,
          "locked entry keeps book open with a hint");
    spellLessonOpen=true;game.gold=22000;
    check(!selectSpellShortcut(key(KEY_ONE))&&!selectSpellShortcut(key(KEY_FOUR))&&game.gold==22000&&
          !game.knowsSpell(Spell::FireRain)&&game.selectedSpell==Spell::Fury&&spellLessonOpen&&spellBookOpen,
          "digits never buy a lesson or close Eldrin's shop");
    reset();gameplayShortcuts(key(KEY_ZERO));
    check(game.selectedSpell==Spell::Fireball,"unbound digit leaves selection unchanged");
    const V offsets[]={{1.15f,0},{1.1f,1.05f},{-1.1f,0}};
    for(int i=0;i<3;i++){V p=game.player+offsets[i];game.enemies.push_back({i,0,p,p,500,500});game.enemies.back().windup=100;}
    Vector2 target=screen(game.enemies[0].pos);mouse={target.x,target.y-18};
    leftClickGameplay({});
    check(game.holdingMelee()&&game.swing==0&&releaseWorldAttack()&&game.swing>0&&game.attackCd>0,"short LPM release starts a sword swing");
    check(game.enemies[0].hp<500&&game.enemies[1].hp<500&&game.enemies[2].hp==500,
          "one LPM press damages both forward enemies and leaves the nearby rear enemy unharmed");
    float hp=game.enemies[0].hp;
    for(int i=0;i<120;i++)game.update(1.f/60,{},false);
    check(game.enemies[0].hp==hp&&game.swing==0,"held mouse without another press never repeats the swing");
    leftClickGameplay({});releaseWorldAttack();check(game.enemies[0].hp<hp&&game.enemies[2].hp==500,"a new LPM tap starts another forward swing after cooldown");

    reset();V position=game.player+V{3,-2};game.enemies.push_back({44,0,position,position,100,100});
    target=screen(position);mouse={target.x,target.y-18};
    check(castGameplaySpell()&&game.mana==90&&game.fireballs.size()==1&&game.swing==0,"C casts the selected spell for ten mana without a sword swing");
    check(!game.fireballs.empty()&&distance(normalized(game.fireballs.front().velocity),normalized(position-game.player))<.001f,"C aims at the actual hovered monster position");
    check(!castGameplaySpell()&&game.mana==90&&game.fireballs.size()==1,"spell cooldown rejects an immediate second click without spending mana");
    game.spellCd=0;game.mana=9;
    check(!castGameplaySpell()&&game.mana==9,"C cannot cast with insufficient mana");

    for(Spell s:order){
        for(Rectangle r:{bagRect(7),equipRect(3),minimapRect(),journalRect(),actionRect(1),skillActionRect(1)}){
            reset();game.learnedSpells=AllSpells;game.chooseSpell(s);pointAt(r);
            const bool self=selfSpell(s);
            check(!worldPointerAllowed(mouse)&&castGameplaySpell()==self&&game.fireballs.empty()&&!game.rain.waveDamage&&
                  game.mana==game.maxMana()-(self?spellDefinition(s).mana:0)&&((game.spellRemaining(s)>0)==self),
                  "only self enchantments can spend mana or start cooldowns with the pointer over the HUD");
        }
        reset();game.learnedSpells=AllSpells;game.chooseSpell(s);mouse=screen(game.player+V{2,-1});
        check(castGameplaySpell()&&game.mana==game.maxMana()-spellDefinition(s).mana,
              "aiming back at the map accepts the selected spell");
    }
    for(bool bow:{false,true}){
        reset();if(bow)game.selectWeapon(1);
        mouse=screen(game.player+V{2,-1});leftClickGameplay({});
        const int steps=bow?112:52;
        for(int f=1;f<steps;f++)game.update(.01f,{},false);
        check(game.powerHoldFraction()<1,"input has not reached full power one tick before the threshold");
        game.update(.01f,{},false);
        check(game.powerHoldFraction()==1&&releaseWorldAttack()&&game.activePowerVisual()==(bow?PowerStyle::Bow:PowerStyle::Sword),
              "releasing LPM when the meter first fills activates the charged attack");
    }

    // At this point in a roll the simulation camera is several pixels
    // ahead. The outermost pixel that showed the item must still select it.
    reset();game.addGround(item(Kind::Sword),game.player+V{2,-2});
    game.startRoll({1,-1});playClock.beginInput();playClock.advance(game,.0126f,{1,-1});
    const V afterRollStep=game.player;
    {
        PlayClock::View view(playClock,game);
        const auto loot=screen(game.ground[0].pos);mouse={loot.x+15.5f,loot.y-14};
        check(pickWorld(mouse).kind==HoverKind::Ground,"hover includes visible edge while the camera is moving");
    }
    playClock.beginInput();
    check(mouse.x>=screen(game.ground[0].pos).x+16,"roll moves the simulation camera past the test pixel");
    const auto clicked=pickWorld(mouse);
    check(clicked.kind==HoverKind::Ground&&clicked.index==game.ground[0].id&&distance(game.player,afterRollStep)==0,
          "click at a visible edge uses the displayed camera without changing movement");
    // An item leaves reach on the last tick of a roll. The pointer must
    // still identify the first card it saw, never use its new neighbour.
    reset();game.forage.clear();game.chests={};game.hp=25;game.mana=15;
    game.startRoll({1,-1});playClock.beginInput();playClock.advance(game,.0126f,{1,-1});
    const V landed=game.player;
    V shown{};Vector2 releasePixel{};
    {
        PlayClock::View view(playClock,game);
        shown=game.player;releasePixel=screen(shown+V{1,1});
    }
    const V rollStep=landed-shown;
    game.addGround(item(Kind::Mana),shown+rollStep*.5f-normalized(rollStep)*2.5f);
    game.addGround(item(Kind::Health),shown+V{-1,0});
    for(int i=1;i<=4;i++)game.addGround(item(Kind::Sword),shown+V{.35f*i,-.3f});
    {
        PlayClock::View view(playClock,game);
        check(nearbyEntries().size()==6,"the visible roll frame has a second page of nearby items");
    }
    playClock.beginInput();pointAt(lootRect(0));
    check(nearby().size()==5&&hoverSlot().index==game.ground.front().id&&distance(landed,game.player)==0,
          "input retains the visible nearby order as the first item leaves range");
    check(!rightClickWorldOrInventory()&&game.hp==25&&game.mana==15&&game.ground.size()==6,
          "right click neither consumes a different potion nor uses the old one beyond reach");
    changeLootPage(1);
    check(nearbyPage==1&&hoverSlot().index==game.ground.back().id,"the page button addresses the displayed final item");
    game.bag[7]=item(Kind::Helmet);beginDrag({Place::Bag,7});mouse=releasePixel;finishDrag();
    {
        PlayClock::View view(playClock,game,PlayClock::Pass::Pointer);
        const Vector2 placed=screen(game.ground.back().pos);
        check(game.bag[7].empty()&&game.ground.back().value.kind==Kind::Helmet&&
              placed.x==releasePixel.x&&placed.y==releasePixel.y,"dropping from the bag uses the rendered ground pixel during a roll");
    }
    check(distance(landed,game.player)==0,"a moving inventory release never rewinds the player");
    reset();game.addGround(item(Kind::Sword),game.player+V{-1,0});
    target=screen(game.ground[0].pos);mouse={target.x,target.y-14};leftClickGameplay({});
    check(dragging.place==Place::Ground&&game.swing==0,"LPM on ground loot begins dragging without attacking");
    check(!castGameplaySpell()&&game.mana==100,"C cannot cast while an item is being dragged");
    game.learnedSpells=AllSpells;gameplayShortcuts(key(KEY_SIX));
    check(game.selectedSpell==Spell::Fireball,"inventory drag blocks switching");
    const int firstFree=game.stowTarget().index;
    pointAt(bagRect(7));finishDrag();
    check(firstFree>=0&&game.bag[firstFree].kind==Kind::Sword&&dragging.place==Place::None,"a loose weapon goes to the first free cell");
    const auto potionCount=game.bag[0].count;
    const auto nextFree=game.stowTarget().index;
    game.addGround(item(Kind::Axe),game.player);
    beginDrag({Place::Ground,game.ground.back().id});pointAt(bagRect(0));finishDrag();
    check(game.bag[0].kind==Kind::Health&&game.bag[0].count==potionCount&&nextFree>=0&&game.bag[nextFree].kind==Kind::Axe,
          "dropping on a potion stows the axe without displacing the potion");
    check(game.ground.empty()&&nearby().empty(),"dragging into the bag clears the ground and nearby list");
    pointAt(bagRect(0));leftClickGameplay({});
    check(dragging.place==Place::Bag&&game.swing==0,"LPM on a backpack item keeps inventory drag behavior");
    finishDrag();game.hp=20;int count=game.bag[0].count;
    check(rightClickWorldOrInventory()&&game.hp==70&&game.bag[0].count==count-1&&game.mana==100,"PPM on a backpack potion drinks it without casting");
    pointAt(bagRect(12));leftClickGameplay({});
    check(game.swing==0&&!rightClickWorldOrInventory()&&game.mana==100,"empty inventory cells consume clicks without combat");
    reset();game.addGround(item(Kind::Mana),game.player+V{-1,0});
    target=screen(game.ground[0].pos);mouse={target.x,target.y-14};
    check(!rightClickWorldOrInventory()&&game.mana==100&&game.ground[0].value.count==1&&game.fireballs.empty(),"PPM on a ground potion at full mana does not cast or consume it");
    game.mana=65;
    check(rightClickWorldOrInventory()&&game.mana==100&&game.ground.empty()&&nearby().empty(),
          "drinking the last ground potion with RMB leaves no clickable item");

    reset();
    for(int i=0;i<5;i++){
        pointAt(actionRect(i));leftClickGameplay({});
        check(game.swing==0,"action-bar clicks never attack");
        check(game.fireballs.empty(),"action-bar clicks never cast into the world");
        spellBookOpen=false;quickPickerEvent(true,false);
    }
    for(int slot=0;slot<int(DefaultPotions.size());slot++){
        reset();game.hp=20;game.mana=30;
        const int picker=SkillSlotCount+slot;
        const auto bounds=quickPickerBounds(picker,2);
        const int count=game.bag[slot].count;
        const auto untouched=[&](){return game.hp==20&&game.mana==30&&game.bag[slot].count==count&&game.potionCd==0;};
        pointAt(actionRect(slot+2));leftClickGameplay({});
        check(quickPickerSlot==picker&&untouched(),"LPM on each potion tile opens its menu without using the potion");
        check(!worldPointerAllowed({600,430})&&!activatePotionSlot(slot)&&untouched(),"potion picker blocks combat and potion hotkeys");
        renderScene();saveTexture(canvas,slot==0?"qa-v13/health-potion-picker.png":"qa-v13/mana-potion-picker.png");
        pointAt(quickPickerOption(bounds,1));quickPickerEvent(false,true);
        check(quickPickerSlot<0&&game.potionAssigned[slot]==Kind::None&&untouched(),"LPM can clear a potion assignment without drinking");
        check(!activatePotionSlot(slot)&&untouched(),"unassigned potion hotkey consumes nothing");
        pointAt(actionRect(slot+2));leftClickGameplay({});
        pointAt(quickPickerOption(bounds,0));quickPickerEvent(false,true);
        check(quickPickerSlot<0&&game.potionAssigned[slot]==DefaultPotions[slot]&&untouched(),"LPM assigns the potion without drinking");
        const int otherCount=game.bag[1-slot].count;
        gameplayShortcuts(key(slot==0?KEY_R:KEY_F));
        check(game.selectedSpell==Spell::Fireball&&game.bag[slot].count==count-1&&game.bag[1-slot].count==otherCount&&
              game.hp==(slot==0?70:20)&&game.mana==(slot==1?65:30),"hotkey drinks only the assigned potion");
        reset();game.hp=20;game.mana=30;game.potionAssigned[slot]=Kind::None;
        pointAt(bagRect(slot));
        check(rightClickWorldOrInventory()&&game.bag[slot].count==count-1,"PPM in the backpack works independently of HUD assignment");
        reset();game.bag[slot]={};game.hp=20;game.mana=30;
        check(!activatePotionSlot(slot)&&game.hp==20&&game.mana==30&&game.bag[1-slot].count==otherCount,
              "a missing assigned potion never falls back to the other kind");
    }
    reset();pointAt(actionRect(2));leftClickGameplay({});
    pointAt(actionRect(3));quickPickerEvent(false,true);
    check(quickPickerSlot==SkillSlotCount+1,"LPM switches directly between potion pickers");
    pointAt(skillActionRect(0));quickPickerEvent(false,true);
    check(quickPickerSlot==0,"LPM switches from a potion picker to a skill picker");
    mouse={400,390};quickPickerEvent(false,true);
    check(quickPickerSlot<0&&game.swing==0,"outside LPM closes the picker without attacking");
    pointAt(actionRect(2));leftClickGameplay({});
    check(quickPickerEvent(true,false)&&quickPickerSlot<0&&!paused,"Escape closes the picker before the pause menu");
    reset();
    for(Vector2 p:{Vector2{minimapRect().x+90,minimapRect().y+118},Vector2{journalRect().x+22,journalRect().y+16},Vector2{180,55},Vector2{-20,400}}){
        mouse=p;leftClickGameplay({});
        check(!rightClickWorldOrInventory()&&game.mana==100&&game.swing==0,"minimap, journal, title and outside-window clicks do not trigger combat");
    }
    for(bool* blocked:{&welcome,&help,&paused,&audioOpen,&statsOpen,&skillsOpen,&spellBookOpen}){
        reset();*blocked=true;mouse={650,450};leftClickGameplay({});
        check(!rightClickWorldOrInventory()&&!castGameplaySpell()&&game.swing==0&&game.fireballs.empty(),"each modal state blocks combat and corpse interactions");
        game.learnedSpells=AllSpells;gameplayShortcuts(key(KEY_THREE));
        check(game.selectedSpell==Spell::Fireball,"gameplay hotkeys cannot leak through modal panels");
    }
    reset();game.allocationRequired=true;game.attributePoints=5;mouse={650,450};leftClickGameplay({});
    check(!rightClickWorldOrInventory()&&!game.startRoll({1,0})&&game.swing==0,"mandatory advancement blocks mouse attacks, spells and rolling");
    reset();game.hp=0;mouse={650,450};leftClickGameplay({});
    check(!rightClickWorldOrInventory()&&game.swing==0,"death blocks both mouse combat buttons");
    check(!helpAction(true,false)&&!help&&!helpAction(false,true),"F1 cannot intercept the restart key on the death screen");
    reset();
    check(helpAction(true,false)&&help,"F1 opens the guide");
    check(helpAction(true,false)&&!help&&!helpAction(false,false),"closing the guide consumes that frame only");
    check(helpAction(true,false)&&helpAction(false,true)&&!help,"the guide consumes its dismiss button");
    for(int target:{0,4,22}){
        reset();game.bag[6]={};const auto previous=game.bag[target];
        beginDrag({Place::Equip,0});pointAt(bagRect(target));finishDrag();
        check(game.equipment[0].empty()&&game.bag[6].kind==Kind::Sword&&game.bag[target].kind==previous.kind,
              "an occupied or empty bag target stows the equipped weapon in the first free slot");
    }
    reset();for(auto& it:game.bag)it=item(Kind::Bow);
    beginDrag({Place::Equip,0});pointAt(bagRect(4));finishDrag();
    check(game.equipment[0].kind==Kind::Sword&&game.bag[4].kind==Kind::Bow,"a full bag cannot swap or lose worn gear");
    reset();beginDrag({Place::Bag,4});openWeaponWheel(false);
    check(weaponWheelOpen&&dragging.place==Place::None,"Q on the release frame discards a finished drag");
    pointAt(equipRect(0));finishDrag();
    check(game.equipment[0].kind==Kind::Sword&&game.bag[4].kind==Kind::Bow,"a later release cannot equip the stale item");
    closeWeaponWheel();beginDrag({Place::Bag,4});openWeaponWheel(true);
    mouse={wheelCenter().x+140,wheelCenter().y};finishDrag();
    check(game.weaponWheel[2].kind==Kind::Bow&&game.bag[4].kind==Kind::Bow&&dragging.place==Place::None,
          "holding LMB through Q still binds the dragged weapon");
    closeWeaponWheel();

    {
        reset();
        game=Game::newAdventure(12593,Difficulty::Normal);
        game.props.clear();game.enemies.clear();game.player={15,15};
        check(game.equipment[4].kind==Kind::Boots&&!game.bagCount(Kind::ScoutBoots)&&!game.bagCount(Kind::Boots),
              "a campaign begins with one pair of traveller boots and no spare");
        prepareCanvas(1.f);
        auto pair=[&](Rectangle box,double time){
            pointAt(box);
            for(double t:{time,time+.18}){
                leftClickGameplay({},t);
                if(dragging.place!=Place::None)finishDrag();
            }
        };
        const auto initial=game.equipment;
        for(int slot:{0,3,4}){
            pair(equipRect(slot),100+slot);
            check(game.equipment[slot].empty()&&game.bagCount(initial[slot].kind)==1,"double-click unequips a starter item once");
        }
        mouse={};game.animation.facingInitialized=false;game.animation.face(1,1);
        renderScene();saveTexture(canvas,"qa-v13/controls-scout.png");
        mouse={675,390};leftClickGameplay({});
        check(releaseWorldAttack()&&game.swing>0&&game.meleeDuration==Game::PunchDuration,"empty hands use a jab from the regular world mouse handler");
        for(int i=0;i<9;i++)game.update(1.f/60,{},false);
        renderScene();saveTexture(canvas,"qa-v13/controls-jab.png");
        for(int slot:{0,3,4}){
            for(int index=0;index<BagSize;index++)if(game.bag[index].kind==initial[slot].kind){
                pair(bagRect(index),120+slot);break;
            }
            check(game.equipment[slot].kind==initial[slot].kind,"backpack double-click restores the starter item");
        }
        for(auto kind:{Kind::Shield,Kind::SunPrimer}){
            reset();game.equipment[2]=item(kind);mouse={645,480};
            check(castGameplaySpell()&&game.spellGesture>0,"normal spell input starts a hand gesture with off-hand gear");
            for(int i=0;i<10;i++)game.update(1.f/60,{},false);
            check(game.equipment[2].kind==kind&&game.spellGestureProgress()>0,"spell keeps the equipped off-hand item");
            renderScene();saveTexture(canvas,kind==Kind::Shield?"qa-v13/controls-guard-cast.png":"qa-v13/controls-book-cast.png");
        }
    }
    reset();game.startRoll({1,-1});mouse={650,450};leftClickGameplay({});
    check(!castGameplaySpell()&&game.swing==0&&game.mana==100,"the existing roll blocks sword and spell actions");
    for(int i=0;i<8;i++)game.update(.05f,{},false,true);
    const V runRollEnd=game.player;
    const bool runRollFinished=!game.rolling();
    reset();game.startRoll({1,-1});
    for(int i=0;i<8;i++)game.update(.05f,{},false,false);
    check(runRollFinished&&!game.rolling()&&distance(game.player,V{15,15})>1.f&&
          distance(game.player,runRollEnd)<.002f,"holding run leaves roll distance unchanged");
    for(float factor:{.8f,1.f,1.2f}){
        reset();prepareCanvas(factor);renderScene();saveTexture(canvas,TextFormat("qa-v13/controls-hud-%d.png",int(factor*100)));
        help=true;renderScene();saveTexture(canvas,TextFormat("qa-v13/controls-help-%d.png",int(factor*100)));
    }
    reset();prepareCanvas(1.f);openPauseMenu();menuPageTo(MenuPage::Controls);
    renderScene();saveTexture(canvas,"qa-v13/controls-options.png");
    for(const auto& binding:expeditionControls)check(textWidth(binding.action,14)<244,"control label fits its column");
    resumeFromMenu();
    reset();openSpellBook();renderScene();saveTexture(canvas,"qa-v13/controls-spell-book.png");
    // The following tests capture live gameplay from the same renderer.
    spellBookOpen=spellLessonOpen=false;
    spellBookNotice.clear();
    invalidatePausedWorld();
    report<<"Checks: "<<checks<<"; failures: "<<failures<<'\n';return failures==0;
}
