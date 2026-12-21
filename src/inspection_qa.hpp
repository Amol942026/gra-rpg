#pragma once

bool runInspectionQA(const fs::path& output) {
    fs::create_directories(output);std::ofstream report(output/"inspection-tests.txt");int checks=0,failures=0;
    auto check=[&](bool ok,const char* text){checks++;if(!ok)failures++;report<<(ok?"PASS: ":"FAIL: ")<<text<<'\n';report.flush();};
    auto reset=[](){game=Game{};game.props.clear();game.enemies.clear();game.ground.clear();game.forage.clear();weaponWheelOpen=false;welcome=paused=help=audioOpen=false;dragging={};mouse={0,0};};
    reset();
    // Missing atlas entries render as '?', even when the source string and
    // measured width look right. Compare the rendered glyphs in the actual UI fonts.
    auto punctuation=[&](bool title,float size,std::initializer_list<const char*> symbols){
        constexpr int cell=64;
        const int stride=cell*(1+int(symbols.size()));
        auto strip=LoadRenderTexture(stride,cell);
        BeginTextureMode(strip);ClearBackground(BLACK);
        // Use the HUD camera so each logical position maps to its 64-pixel cell.
        BeginMode2D({{0,0},{0,0},0,renderScale});
        txt("?",0,2,size,WHITE,title);
        int x=0;
        for(const auto glyph:symbols){x+=cell;txt(glyph,x/renderScale,2,size,WHITE,title);}
        EndMode2D();EndTextureMode();
        auto image=LoadImageFromTexture(strip.texture);
        auto* pixels=LoadImageColors(image);
        bool ok=pixels!=nullptr;
        for(int start=cell;pixels&&start<stride;start+=cell){
            bool visible=false,distinct=false;
            for(int y=0;y<cell;y++)for(int col=0;col<cell;col++){
                int i=y*stride+col;
                visible|=pixels[i+start].r>0;
                distinct|=pixels[i+start].r!=pixels[i].r;
            }
            if(!visible||!distinct)report<<"Glyph "<<symbols.begin()[start/cell-1]<<" visible="<<visible<<" distinct="<<distinct<<'\n';
            ok&=visible&&distinct;
        }
        UnloadImageColors(pixels);UnloadImage(image);UnloadRenderTexture(strip);
        return ok;
    };
    for(float scale:{.8f,1.f,1.2f}){
        prepareCanvas(scale);
        report<<"Glyph scale: "<<renderScale<<'\n';
        check(punctuation(false,14,{"„","”","…","—","–","↑","↓","→"}),"loot quotes, dialogue ellipsis and menu symbols have distinct glyphs");
        check(punctuation(true,26,{"…"}),"Eldrin travel title renders the ellipsis");
    }
    for(int type=0;type<4;type++){
        reset();const auto& stats=enemyInfo(type);V position=game.player+V{1,-2};
        game.enemies.push_back({73,type,position,position,stats.health,stats.health});
        auto& enemy=game.enemies[0];enemy.attack=99;
        Vector2 p=screen(position);mouse={p.x,p.y-(type==0?18.f:type==1?36.f:type==2?66.f:92.f)};
        WorldHover hit=pickWorld(mouse);Inspection info=inspectWorld(hit);
        check(hit.kind==HoverKind::Enemy&&hit.index==73,"pointer finds stable enemy ID for inspection");
        check(info.source==HoverKind::None,"living enemies have no sidebar inspection text");
        game.hit(enemy,10);info=inspectWorld(hit);
        check(enemy.hp<enemy.maxHp&&inspectWorld(hit).source==HoverKind::None,"damage leaves health in the overhead bar only");
        // A hit leans the rig away from the blow. Find a point on the current
        // silhouette before exercising the click-to-aim path.
        const Vector2 beforeHit=mouse;
        auto pointsAtEnemy=[](Vector2 point){
            const WorldHover picked=pickWorld(point);
            return picked.kind==HoverKind::Enemy&&picked.index==73;
        };
        bool currentTarget=pointsAtEnemy(mouse);
        for(int y=-12;y<=12&&!currentTarget;y+=2)for(int x=-12;x<=12&&!currentTarget;x+=2){
            const Vector2 point{beforeHit.x+x,beforeHit.y+y};
            if(pointsAtEnemy(point)){mouse=point;currentTarget=true;}
        }
        check(currentTarget,"the damaged monster remains selectable in its current hit pose");
        const Direction direction=directionFor(position.x-game.player.x,position.y-game.player.y,game.animation.direction);
        check(clickWorldOrInventory()&&releaseWorldAttack(),"left tap on a monster starts one area swing");
        check(game.animation.direction==direction&&game.swing>0&&game.attackCd>0&&dragging.place==Place::None,"monster click aims the swing without starting item drag");
        game.swing=game.attackCd=0;
        activateMouseAction(0,{});
        check(game.swing==0&&game.attackCd==0,"clicking sword indicator cannot attack");
        renderScene();saveTexture(canvas,(output/("enemy-"+std::to_string(type)+".png")).string());
        enemy.alive=false;check(inspectWorld(hit).source==HoverKind::None,"dead enemy cannot leave stale details");
    }
    for(int type=0;type<4;type++){
        reset();V position=game.player+V{1,-2};game.props.push_back({position,type,1});
        Vector2 p=screen(position);bool found=false;
        // Detailed bushes have gaps between their leaves. Inspect an actually
        // rendered part rather than assuming that the geometric center is opaque.
        for(int y=-190;y<=5&&!found;y+=2)for(int x=-65;x<=65&&!found;x+=2){
            Vector2 point{p.x+x,p.y+y};WorldHover candidate=pickWorld(point);
            if(candidate.kind==HoverKind::Prop&&candidate.index==0){mouse=point;found=true;}
        }
        WorldHover hit=pickWorld(mouse);Inspection info=inspectWorld(hit);
        check(hit.kind==HoverKind::Prop&&info.name==propInfo(type).name&&info.kind==propInfo(type).kind,"terrain object name and type shown from its actual hovered shape");
        if(type==0){renderScene();saveTexture(canvas,(output/"tree.png").string());}
    }
    reset();game.ground.clear();game.addGround(item(Kind::Health,0,3),game.player+V{1,-2});
    Vector2 p=screen(game.ground[0].pos);mouse={p.x,p.y-14};
    check(inspectWorld(pickWorld(mouse)).source==HoverKind::Ground,"ground loot also has an inspection card");
    mouse={1130,747};check(inspectWorld(pickWorld(mouse)).source==HoverKind::None,"moving into HUD clears world inspection");
    paused=true;mouse={p.x,p.y-14};check(inspectWorld(pickWorld(mouse)).source==HoverKind::None,"pause clears inspection");paused=false;
    reset();nearbyPage=0;
    game.chests[0].location=game.location;game.chests[0].pos=game.player+V{0,1.5f};
    V body=game.player+V{1.2f,0};
    game.enemies.push_back({95,0,body,body,0,50});game.enemies.back().alive=false;
    game.enemies.back().loot[0]=item(Kind::Gold,0,8);
    const auto entries=nearbyEntries();
    check(entries.size()==2&&entries[0].target.kind==HoverKind::Chest&&entries[1].target.kind==HoverKind::Corpse,
          "nearby panel finds chests and fallen enemies alongside normal pickups");
    if(entries.size()!=2)return false;
    const auto chestHit=entries[0].target,bodyHit=entries[1].target;
    check(inspectWorld(bodyHit).detail.find("PPM")!=std::string::npos,"a closed body explains how to open the loot");
    mouse={lootRect(1).x+26,lootRect(1).y+18};renderScene();saveTexture(canvas,(output/"nearby-containers.png").string());
    leftClickGameplay({});
    check(game.openedCorpse==95&&hoverSlot().place==Place::Corpse,"left click opens the corpse loot in the nearby panel");
    const auto bodyTip=inspectWorld(bodyHit);
    check(bodyTip.detail.find("Weź wszystko")!=std::string::npos&&textWidth(bodyTip.detail,14)<=301,
          "the open body offers collection instead of another open prompt");
    check(game.takeAllLoot()&&inspectWorld(bodyHit).detail=="Ciało jest puste."&&inspectWorld(bodyHit).secondary.empty(),
          "empty remains no longer invite a collection or drag");
    game.closeCorpse();mouse={lootRect(0).x+26,lootRect(0).y+18};
    check(rightClickWorldOrInventory()&&game.openedChest==game.chests[0].id,"right click opens a nearby chest");
    const auto chestTip=inspectWorld(chestHit);
    check(chestTip.secondary.find("Weź wszystko")!=std::string::npos&&textWidth(chestTip.secondary,14)<=301,
          "the active chest offers its collect action");
    game.closeCorpse();
    check(inspectWorld(chestHit).secondary.find("otworzyć")!=std::string::npos,
          "closing a partially looted chest restores the prompt to open it");
    check(game.openChest(chestHit.index)&&game.takeAllLoot()&&inspectWorld(chestHit).secondary.empty(),
          "an emptied chest has no stale instruction");
    game.closeCorpse();
    check(game.openChest(chestHit.index)&&game.message=="Skrzynia jest pusta.",
          "reopening the empty chest reports its real contents");
    for(int i=0;i<7;++i)game.addGround(item(Kind::Sword),game.player+V{1,0});
    mouse={lootPageRect().x+102,lootPageRect().y+12};
    leftClickGameplay({});changeLootPage(1);
    check(nearbyEntries().size()>5&&nearbyPage==0,"click and scroll in a chest cannot page the hidden nearby list");
    game.closeCorpse();leftClickGameplay({});leftClickGameplay({});
    check(nearbyPage==1,"the visible nearby list stops at its last page even before the next render");
    auto& contents=game.enemies.back().loot;
    for(int i:{4,5,14})contents[i]=item(Kind::Health);
    check(game.openCorpse(95)&&corpsePages()==3,"scattered loot still uses its original slot numbers");
    changeLootPage(1);
    mouse={lootRect(0).x+20,lootRect(0).y+20};
    check(hoverSlot().index==5&&game.quickTransfer(hoverSlot()),"the middle page can be emptied by taking one item");
    mouse={lootRect(4).x+20,lootRect(4).y+20};
    check(corpsePages()==2&&hoverSlot().index==14&&hoverSlot().owner==95,
          "an emptied middle row reveals the next row without renumbering its slots");
    inventoryClicks.press(hoverSlot(),contents[14],1,mouse.x,mouse.y);
    changeLootPage(-1);
    check(inventoryClicks.time<0&&hoverSlot().index==4&&game.quickTransfer(hoverSlot()),
          "changing pages resets a pending double click and selects the correct earlier row");
    check(corpsePages()==1&&hoverSlot().index==14&&game.quickTransfer(hoverSlot())&&game.lootCount(contents)==0,
          "taking the last item on the first page leaves the final item immediately accessible");
    check(nearbyPage==1,"browsing a corpse preserves the player's previous nearby page");
    nearbyPage=0;
    game.closeCorpse();game.player=game.player+V{6,0};
    check(nearbyEntries().empty(),"out-of-reach bodies and chests leave the tray");
    {
        reset();nearbyPage=0;game.player={15,14};game.messageTime=0;
        check(std::all_of(nearby_art::ready.begin(),nearby_art::ready.end(),[](bool built){return built;}),
              "every enemy and boss has a living thumbnail");
        for(int i=0;i<7;i++){
            const V pos=game.player+(i==6?V{2.51f,0}:V{float(i%3)-1,float(i/3)+1});
            game.enemies.push_back({900+i,i,pos,pos,30,50});
        }
        check(nearbyEntries().size()==6&&nearbyPages(nearbyEntries().size())==2,
              "only live opponents in reach appear and can be paged");
        mouse={lootRect(0).x+20,lootRect(0).y+18};
        renderScene();saveTexture(canvas,(output/"nearby-living.png").string());
        check(hovered.kind==HoverKind::Enemy&&hovered.index==900&&!clickWorldOrInventory()&&
              !rightClickWorldOrInventory()&&game.swing==0&&game.openedCorpse<0&&dragging.place==Place::None,
              "hover identifies the live enemy without attacking or opening loot");
        changeLootPage(1);
        check(nearbyUnderPointer().target.index==905,"the next page refers to the right living actor");
        auto& lost=game.enemies[5];lost.alive=false;lost.hp=0;lost.loot[0]=item(Kind::Gold,0,1);
        check(nearbyEntries().size()==6&&nearbyUnderPointer().target.kind==HoverKind::Corpse&&
              clickWorldOrInventory()&&game.openedCorpse==905,"the dead opponent becomes one lootable body in the same slot");
        game.closeCorpse();nearbyPage=0;reset();
    }
    {
        const Rectangle card=lootRect(0);
        check(fallen_art::ThumbnailWidth==fallen_art::ThumbnailDensity*(card.width-2)&&
              fallen_art::ThumbnailHeight==fallen_art::ThumbnailDensity*(card.height-2),
              "the corpse atlas fills the interior of its nearby card at double resolution");
        for(int side:{1,-1}){
            Image image=LoadImageFromTexture(fallen_art::thumbnails[side<0].texture);
            check(image.data!=nullptr,"both flank pages of the corpse atlas can be read back");
            if(!image.data)continue;
            ImageFlipVertical(&image);
            bool complete=true;
            std::vector<std::vector<unsigned char>> silhouettes;
            Color* pixels=LoadImageColors(image);
            for(int type=0;type<EnemyTypeCount;type++)for(int direction=0;direction<fallen_art::Directions;direction++){
                const Rectangle r=fallen_art::thumbnailCell(type,direction);
                int visible=0,clipped=0;
                std::vector<unsigned char> shape;
                for(int y=0;y<r.height;y++)for(int x=0;x<r.width;x++){
                    const auto p=pixels[(int(r.y)+y)*image.width+int(r.x)+x];
                    const bool opaque=p.a>96;
                    shape.push_back(opaque);
                    visible+=opaque;
                    clipped+=opaque&&(x==0||y==0||x==r.width-1||y==r.height-1);
                }
                complete&=fallen_art::thumbnailReady[fallen_art::thumbnailType(type,side)][direction]&&visible>140&&clipped==0;
                if(direction!=int(Direction::SE))continue;
                complete&=std::find(silhouettes.begin(),silhouettes.end(),shape)==silhouettes.end();
                silhouettes.push_back(std::move(shape));
            }
            UnloadImageColors(pixels);UnloadImage(image);
            check(complete&&silhouettes.size()==EnemyTypeCount,
                  "all species have distinct, fitted corpse thumbnails across all eight directions on this flank");
        }
        reset();
        const int species[]={0,2,DesertBossType,VolcanoBossType,CinderhornType};
        for(int i=0;i<int(std::size(species));i++){
            const V at=game.player+V{float(i-2)*.57f,1.05f};
            game.enemies.push_back({201+i,species[i],at,at,0,100});
            auto& e=game.enemies.back();
            e.alive=false;e.animation.direction=Direction(i);
        }
        check(nearbyEntries().size()==std::size(species),"nearby tray accepts visible bodies from every renderer");
        renderScene();saveTexture(canvas,(output/"nearby-corpse-thumbnails.png").string());
        mouse={card.x+card.width*.5f,card.y+card.height-5};
        const bool pointsAtBody=nearbyUnderPointer().target.index==201;
        leftClickGameplay({});
        check(pointsAtBody&&game.openedCorpse==201,
              "the bottom of the enlarged thumbnail opens the same corpse loot");
        game.closeCorpse();
    }
    for(int i=0;i<BagSize;i++){
        Rectangle r=bagRect(i);mouse={r.x+r.width/2,r.y+r.height/2};Slot slot=hoverSlot();
        check(slot.place==Place::Bag&&slot.index==i,"all 25 compact backpack slots remain clickable");
    }
    mouse={0,0};renderScene();saveTexture(canvas,(output/"idle-hud.png").string());
    welcome=true;renderScene();saveTexture(canvas,(output/"help.png").string());
    report<<"Checks: "<<checks<<"; failures: "<<failures<<'\n';return failures==0;
}
