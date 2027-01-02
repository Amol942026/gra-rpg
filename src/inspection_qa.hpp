#pragma once

bool runInspectionQA(const fs::path& output) {
    fs::create_directories(output);std::ofstream report(output/"inspection-tests.txt");int checks=0,failures=0;
    auto check=[&](bool ok,const char* text){checks++;if(!ok)failures++;report<<(ok?"PASS: ":"FAIL: ")<<text<<'\n';report.flush();};
    auto reset=[](){game=Game{};game.props.clear();game.enemies.clear();game.ground.clear();game.forage.clear();weaponWheelOpen=false;welcome=paused=help=audioOpen=false;dragging={};mouse={0,0};};
    reset();
    {
        const auto r=lootRect(4);
        for(const auto& amount:{"100","199","245","270"}){
            const float x=slotCountX(r,amount);
            check(x>=r.x+2&&x+textWidth(amount,12)<=r.x+r.width-3,
                  "Liczba monet z bossa mieści się w polu łupu.");
        }
        check(slotCountX(r,"99")==r.x+r.width-20,"Zwykły stos zachowuje położenie licznika.");
        const auto pager=lootPageRect();
        check(std::abs(lootPageMid()-pager.x-pager.width*.5f)<.01f,"Podział pól zmiany strony odpowiada środkowi napisu.");
    }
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
    reset();nearbyPage=0;game.player={15,15};
    auto named=[&](const Inspection& info,HoverKind expected){
        return info.source==expected&&!info.name.empty()&&!info.kind.empty()&&!info.detail.empty()&&
               textWidth(info.name,inspectionTitleSize(info.name))<=InspectionWidth&&
               textWidth(info.kindLine(),15)<=InspectionWidth;
    };
    auto visible=[&](V at,HoverKind kind,int id){
        const auto origin=screen(at);
        for(int rise=4;rise<=224;rise+=5)for(int dx:{0,-8,8,-20,20,-35,35,-52,52}){
            const Vector2 point{origin.x+dx,origin.y-rise};
            const auto target=pickWorld(point);
            if(target.kind==kind&&target.index==id){mouse=point;return true;}
        }
        return false;
    };
    const V spot=game.player+V{1.6f,-1.6f};
    const auto slot=lootRect(0);
    Image portraits=LoadImageFromTexture(nearby_portraits::atlas.texture);
    if(portraits.data)ImageFlipVertical(&portraits);
    for(int type=0;type<EnemyTypeCount;type++){
        game.location=enemyInfo(type).realm;
        game.enemies={game.makeEnemy(300+type,type,spot)};
        auto& e=game.enemies.front();e.animation.face(1,0);
        const bool pointed=visible(spot,HoverKind::Enemy,e.id);
        const auto world=inspectWorld(pickWorld(mouse));
        mouse={slot.x+19,slot.y+20};
        const auto card=inspectWorld(inspectionTarget());
        if(!pointed||!named(world,HoverKind::Enemy)||!named(card,HoverKind::Enemy))report<<"Species "<<type<<"\n";
        check(pointed&&named(world,HoverKind::Enemy)&&named(card,HoverKind::Enemy)&&card.name==world.name&&
              card.hp==e.hp&&card.maxHp==e.maxHp&&card.name==enemyInfo(type).name&&!card.secondary.empty(),
              "the living silhouette and nearby card identify the same species and health");
        bool portrait=portraits.data&&nearby_portraits::ready[type];
        if(portrait){
            auto cell=ImageFromImage(portraits,nearby_portraits::cell(type));
            const auto box=GetImageAlphaBorder(cell,.28f);
            portrait=box.width>12&&box.height>10&&box.x>0&&box.y>0&&
                     box.x+box.width<cell.width&&box.y+box.height<cell.height;
            UnloadImage(cell);
        }
        if(!portrait)report<<"Thumbnail "<<type<<"\n";
        check(portrait,"the living thumbnail fits in its card without clipping");
        check(hoverSlot().place==Place::None&&!clickWorldOrInventory()&&!rightClickWorldOrInventory()&&
              game.swing==0&&dragging.place==Place::None&&game.openedCorpse<0,"a living card cannot enter a drag, attack or loot action");
        e.alive=false;e.hp=0;
        check(inspectionTarget().kind==HoverKind::Corpse&&inspectionTarget().index==e.id,"a defeated enemy changes its card to remains");
        check(inspectWorld(inspectionTarget()).kindLine()==(type==CopperOwl?"Uwolniona strażniczka":"Pokonany przeciwnik"),
              "remains use a direct status line without a category label");
        e.pos=game.player+V{2.51f,0};
        const bool gone=nearbyEntries().empty();
        e.alive=true;check(gone&&nearbyEntries().empty(),"both living and fallen cards use the nearby radius");
    }
    if(portraits.data)UnloadImage(portraits);
    game.enemies.clear();
    for(auto difficulty:{Difficulty::Easy,Difficulty::Normal,Difficulty::Hard}){
        game.difficulty=difficulty;
        for(int type=0;type<EnemyTypeCount;type++){
            game.enemies={game.makeEnemy(97,type,spot)};
            const auto& enemy=game.enemies.front();
            const int power=enemy.damage()*(difficulty==Difficulty::Easy?8:difficulty==Difficulty::Hard?12:10);
            const auto expected=std::to_string(power/10)+(power%10?","+std::to_string(power%10):"");
            const auto card=inspectWorld({true,spot,HoverKind::Enemy,enemy.id});
            check(enemyAttackText(enemy)==expected&&card.detail.find("  "+expected+"   ·")!=std::string::npos&&
                  textWidth(card.detail,15)<=InspectionWidth,"the enemy's attack shows the difficulty-adjusted hit before armour, with room for XP");
        }
        game.enemies={game.makeEnemy(97,CopperOwl,spot)};
        auto& owl=game.enemies.front();
        owl.owlFlight=ridge::Flight::Gust;owl.owlClock=2.5f;
        const auto wind=inspectWorld({true,spot,HoverKind::Enemy,owl.id});
        check(wind.secondary.find("Podmuch odpycha")!=std::string::npos&&wind.secondary.find("czaru")!=std::string::npos&&
              textWidth(wind.secondary,15)<=InspectionWidth,"the grounded owl warns about the push and allows ranged magic");
        owl.owlFlight=ridge::Flight::Storm;owl.owlClock=2.5f;
        check(inspectWorld({true,spot,HoverKind::Enemy,owl.id}).secondary.find("użyj łuku")!=std::string::npos,
              "only the high storm phase calls for a bow");
        owl.owlClock=0;
        for(auto state:{ridge::Flight::Watch,ridge::Flight::Exposed}){
            owl.owlFlight=state;
            const auto card=inspectWorld({true,spot,HoverKind::Enemy,owl.id});
            check(card.maxHp==owl.maxHp&&card.armor==game.enemyDefense(owl,DamageType::Physical)&&
                  card.ward==game.enemyDefense(owl,DamageType::Magic),"the owl card follows difficulty and the mirror's defense penalty");
        }
    }
    game.enemies.clear();game.difficulty=Difficulty::Normal;
    for(auto location:{WorldLocation::Desert,WorldLocation::Volcano,WorldLocation::Swamp}){
        game.location=location;
        for(int i=0;i<FountainCount;++i){
            const auto info=inspectWorld({true,game.fountains()[i],HoverKind::Fountain,i});
            check(named(info,HoverKind::Fountain)&&info.name==game.fountainLabel(i)&&!info.secondary.empty(),
                  "each fountain shows the correct resource and interaction");
        }
    }
    for(int type=0;type<PropTypeCount;++type){
        game.location=type>=RidgePropStart?WorldLocation::Ridge:type>=MarshPropStart?WorldLocation::Swamp:
            type>=VolcanoDecorationStart||(type>=14&&type<ForestDecorationStart)?WorldLocation::Volcano:
            type>=DesertDecorationStart||(type>=7&&type<14)?WorldLocation::Desert:WorldLocation::Forest;
        game.props={{spot,type,1}};
        const bool pointed=visible(spot,HoverKind::Prop,0);
        const auto info=inspectWorld(pickWorld(mouse));
        if(!pointed||!named(info,HoverKind::Prop))report<<"Prop "<<type<<"\n";
        check(pointed&&named(info,HoverKind::Prop)&&info.name==propInfo(type).name&&info.kind==propInfo(type).kind,
              "every scenery sprite is selectable and has a readable name, category and description");
    }
    // The label over an object and the card at right must agree on when
    // the same E / mouse action is actually available.
    reset();
    for(auto land:FieldRealms){
        game.activateField(land);
        auto available=[&](WorldHover hit,bool expect){
            const auto hint=shrineOrFountainHint(hit);
            const auto info=inspectWorld(hit);
            return (std::string(hint.suffix).find("PPM")!=std::string::npos)==expect&&
                   (info.secondary.find("PPM")!=std::string::npos)==expect&&
                   info.secondary==hint.detail&&textWidth(info.secondary,14)<=301;
        };
        for(int i=0;i<Game::ShrineCount;++i){
            const auto* gift=game.shrine(i);
            check(gift!=nullptr,"a field has each shrine");
            if(!gift)continue;
            const WorldHover hit{true,gift->pos,HoverKind::Shrine,i};
            game.player=gift->pos+V{2.6f,0};
            check(available(hit,false),"distant shrine does not advertise an immediate interaction");
            game.player=gift->pos+V{1.8f,0};
            check(available(hit,true),"shrine in reach lists the working keys");
            auto& time=game.*Game::ShrineTypes[i].timer;
            time=2;
            check(available(hit,false),"a blessing still active from another field blocks the prompt");
            time=0;
            check(game.useShrine(i)&&available(hit,false),"a spent shrine no longer invites activation");
            time=0;
        }
        if(game.hasFountains())for(int i=0;i<FountainCount;++i){
            const WorldHover hit{true,game.fountains()[i],HoverKind::Fountain,i};
            float& resource=i?game.hp:game.mana;
            resource=50;
            game.player=hit.tile+V{2.6f,0};
            check(available(hit,false),"fountain out of reach only invites an approach");
            game.player=hit.tile+V{1.8f,0};
            check(available(hit,true),"fountain in range offers the resource that is missing");
            resource=i?game.maxHp():game.maxMana();
            check(available(hit,false)&&!game.useFountain(i)&&!game.fountainSpent(i),
                  "a full resource keeps the fountain available for later");
            resource=50;
            check(game.useFountain(i)&&available(hit,false),"a drained fountain offers no action");
        }
    }
    reset();game.player={15,15};
    for(int i=0;i<6;++i)game.enemies.push_back(game.makeEnemy(660+i,i,spot));
    game.enemies[2].alive=false;game.enemies[2].hp=0;
    game.addGround(item(Kind::Mana),spot);
    mouse={slot.x+19,slot.y+20};
    check(inspectionTarget().kind==HoverKind::Ground&&named(inspectWorld(inspectionTarget()),HoverKind::Ground),
          "nearby pickups keep their drag slots and supply inspection data");
    changeLootPage(1);
    check(nearbyPage==1&&inspectionTarget().index==664&&inspectionTarget().kind==HoverKind::Enemy,
          "the second page of a mixed nearby list selects the correct live enemy");
    game.enemies[4].alive=false;game.enemies[4].hp=0;
    check(inspectionTarget().kind==HoverKind::Corpse&&inspectionTarget().index==664,
          "a death on the second page keeps the same target under the pointer");
    nearbyPage=0;
    reset();game.enterMageTower();
    for(int floor=0;floor<TowerFloorCount;++floor){
        game.towerFloor=floor;
        const auto& props=towerFurnishings(floor);
        for(int i=0;i<int(props.size());++i){
            const auto info=inspectWorld({true,props[i].pos,HoverKind::TowerObject,i});
            check(named(info,HoverKind::TowerObject)&&info.name==towerObjectName(props[i].type),
                  "each furnishing or merchant on each floor has an inspection card");
        }
        for(int step:{-1,1})if(game.stairPresent(step))
            check(named(inspectWorld({true,{},HoverKind::TowerStair,step}),HoverKind::TowerStair),"each stair identifies the destination floor");
    }
    game.towerFloor=0;
    check(named(inspectWorld({true,MagePosition,HoverKind::Mage,0}),HoverKind::Mage),"the mage has an inspection card");
    for(int type=0;type<4;type++){
        reset();const auto& stats=enemyInfo(type);V position=game.player+V{1,-2};
        game.enemies.push_back({73,type,position,position,stats.health,stats.health});
        auto& enemy=game.enemies[0];enemy.attack=99;
        Vector2 p=screen(position);mouse={p.x,p.y-(type==0?18.f:type==1?36.f:type==2?66.f:92.f)};
        WorldHover hit=pickWorld(mouse);Inspection info=inspectWorld(hit);
        check(hit.kind==HoverKind::Enemy&&hit.index==73,"pointer finds stable enemy ID for inspection");
        check(info.source==HoverKind::Enemy&&info.name==stats.name&&info.kind==stats.kind&&info.hp==enemy.hp&&info.maxHp==enemy.maxHp,
              "a living enemy supplies its name, species and current health to the inspection panel");
        game.hit(enemy,10);info=inspectWorld(hit);
        check(enemy.hp<enemy.maxHp&&info.hp==enemy.hp&&info.maxHp==enemy.maxHp,"the sidebar tracks the same damage as the overhead bar");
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
    game.rollRemaining=.2f;
    check(inspectWorld(bodyHit).detail==fieldWaitHint()&&inspectWorld(chestHit).secondary==fieldWaitHint(),
          "a roll temporarily blocks using a chest or searching a body");
    game.rollRemaining=0;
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
    mouse={extraWidth()+1390,678};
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
        if(sprite_stream::stream.vao){
            // A ghost of the previous pose still fits inside the card. Compare
            // against the standard rlgl renderer, keeping the live pages intact.
            const auto pages=fallen_art::thumbnails;
            const auto ready=fallen_art::thumbnailReady;
            const auto vao=sprite_stream::stream.vao;
            fallen_art::thumbnails={};
            fallen_art::thumbnailReady={};
            sprite_stream::stream.vao=0;
            fallen_art::initThumbnails();
            sprite_stream::stream.vao=vao;
            for(int page=0;page<2;page++){
                Image current=LoadImageFromTexture(pages[page].texture);
                Image reference=LoadImageFromTexture(fallen_art::thumbnails[page].texture);
                bool same=current.data&&reference.data&&current.width==reference.width&&current.height==reference.height&&
                          current.format==PIXELFORMAT_UNCOMPRESSED_R8G8B8A8&&reference.format==current.format;
                if(same){
                    const auto* a=static_cast<const Color*>(current.data);
                    const auto* b=static_cast<const Color*>(reference.data);
                    for(int i=0;i<current.width*current.height;i++){
                        if((a[i].a>96)!=(b[i].a>96)){same=false;break;}
                    }
                }
                UnloadImage(reference);UnloadImage(current);
                check(same,"corpse cards have the same silhouette with streamed and ordinary triangles");
            }
            fallen_art::unloadThumbnails();
            fallen_art::thumbnails=pages;
            fallen_art::thumbnailReady=ready;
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
