#pragma once

bool runPerformanceQA(){
    fs::create_directories("qa-v18");std::ofstream report("qa-v18/performance-tests.txt");int checks=0,failures=0;
    auto check=[&](bool ok,const char* label){checks++;failures+=!ok;report<<(ok?"PASS: ":"FAIL: ")<<label<<'\n';report.flush();};
    check(!audioSystem.available,"performance diagnostic has no audio device");
    check(!performance.enabled,"normal rendering never uses blocking GPU profiling barriers");
    {
        RenderTimer timer;
        check(timer.workMs(6,14)==14,"before the first GPU result the complete submission is used");
        timer.latestMs=9.5;timer.pending=1;
        graphics::Controller adaptive;
        adaptive.select({graphics::Mode::Auto,true});
        const auto simulate=[&](double cpu,double submit){
            for(int i=0;i<460;i++)adaptive.sample(timer.workMs(cpu,submit),32,1000./60,1.2f);
        };
        simulate(6,14);
        check(adaptive.active==graphics::Mode::High&&adaptive.percent()==100,
              "a slow display handoff alone cannot lower automatic quality");
        simulate(22,23);
        check(adaptive.active==graphics::Mode::Low&&adaptive.percent()==68,
              "sustained CPU work still reduces detail and world resolution");
        adaptive.select({graphics::Mode::Auto,true});timer.latestMs=23;
        simulate(6,8);
        check(adaptive.active==graphics::Mode::Low&&adaptive.percent()==68,
              "asynchronous GPU overload is detected even with a short CPU submission");
        timer.latestMs=9.5;timer.pending=unsigned(timer.queries.size());
        check(timer.workMs(6,14)==14,"a full GPU query ring cannot mask a slow submission");
    }
    {
        using namespace regional_enemy_art;
        const auto loaded=[](const Atlas& a){return a.art.id&&a.silhouette.id&&!a.alpha.empty();};
        const auto absent=[](const Atlas& a){return !a.art.id&&!a.silhouette.id&&a.alpha.empty();};
        check(loaded(sporekin::rig)&&std::all_of(sporekinFalls.begin(),sporekinFalls.end(),loaded)&&
              absent(atlases[0])&&absent(sporekinBack)&&absent(sporekinProfile),
              "Sporekin uses the turn rig and three fall views without duplicate sheets");
        check(volcano_actors::cinderhorn_turn::ready()&&absent(atlases[CinderhornType-SporekinType])&&
              absent(cinderhornBack)&&absent(cinderhornRest)&&
              std::all_of(cinderhornWalk.begin(),cinderhornWalk.end(),absent)&&
              std::all_of(cinderhornRush.begin(),cinderhornRush.end(),absent)&&
              std::all_of(cinderhornChargePose.begin(),cinderhornChargePose.end(),absent),
              "Cinderhorn loads its articulated graphics without the fifteen reference sheets");
        check(loaded(atlases[DuneEyeType-SporekinType])&&loaded(duneEyeFall),"Dune eye keeps its live and fallen poses");
    }
    {
        const auto mask=[](const Texture2D& t){
            return t.id&&(t.format==PIXELFORMAT_UNCOMPRESSED_GRAYSCALE||t.format==PIXELFORMAT_UNCOMPRESSED_GRAY_ALPHA);
        };
        check(std::all_of(wind_post::masks.begin(),wind_post::masks.end(),[&](Texture2D t){return mask(t)&&t.mipmaps>1;}),
              "all three weather masks retain their filtered mip chain in compact storage");
        using namespace volcano_art;
        check(std::all_of(std::begin(propOutlines),std::end(propOutlines),mask)&&
              mask(treasure_art::outline)&&mask(treasure_art::hingeOutline)&&mask(shrine_art::outline),
              "scenery, chest and shrine rims retain compact coverage");
        check(mask(portalOutline)&&mask(desertPortalOutline)&&mask(ridgeGateOutline),"three gate outlines use coverage textures");
        check(mask(sceneryEdge)&&sceneryEdge.id==extraSceneryEdge.id&&scenery.id!=extraScenery.id,
              "matching Caldera outlines share one texture while their artwork remains distinct");
        check(volcano_art::terrain.id&&abyssDistance.id&&!sky.id&&!tiles.id&&!road.id&&!macro.id&&!bank.id,
              "opaque Caldera panorama and baked terrain release redundant source layers");
    }
    // A previous diagnostic may have ended in the tower. Terrain projection,
    // height and the river clipping mask must refer to the same realm.
    game=Game{12593};
    RenderTexture2D sample=LoadRenderTexture(WorldW,H);renderScale=1;
    check(forest_water::cameraLocation>=0&&forest_water::timeLocation>=0,"the forest water shader has live projection and time uniforms");
    auto drawSurface=[&](float time){
        game.time=time;BeginTextureMode(sample);ClearBackground(BLANK);forest_water::draw();EndTextureMode();
        Image im=LoadImageFromTexture(sample.texture);ImageFlipVertical(&im);return im;
    };
    for(V camera:{ForestArrival,V{MapWalkMin,MapWalkMax},V{MapWalkMin,72},V{MapWalkMax,72},V{72,MapWalkMin},V{72,MapWalkMax}}){
        game.player=camera;
        Image first=drawSurface(.4f),second=drawSurface(1.8f);
        auto* a=static_cast<Color*>(first.data);auto* b=static_cast<Color*>(second.data);
        int changed=0,dark=0,bright=0,covered=0;
        for(int i=0;i<WorldW*H;i++)if(a[i].a){
            covered++;dark+=a[i].g<95;bright+=a[i].g>155;
            changed+=std::abs(int(a[i].g)-b[i].g)>(forest_water::valley.id?2:8);
        }
        report<<"Coast "<<camera.x<<','<<camera.y<<"; wave pixels="<<changed<<"; bright crests="<<bright<<'\n';
        if(forest_water::valley.id)
            check(covered>100000&&changed>12000&&dark>10000,"each painted riverbank has opaque, subdued water reflections that change over time");
        else check(changed>12000&&dark>10000&&bright>1000,"each shore has varied, readable and time-dependent wave crests");
        UnloadImage(first);UnloadImage(second);
    }
    game.player={72,72};Image inland=drawSurface(1.f);
    auto* pixels=static_cast<Color*>(inland.data);
    check(std::none_of(pixels,pixels+WorldW*H,[](Color c){return c.a!=0;}),"inland frames skip the water pass");
    UnloadImage(inland);
    game.player=ForestArrival;
    BeginTextureMode(sample);ClearBackground(BLANK);terrain_surface::draw(terrain.texture);EndTextureMode();
    Image shore=LoadImageFromTexture(sample.texture);ImageFlipVertical(&shore);
    pixels=static_cast<Color*>(shore.data);
    int stray=0,ground=0;Vector2 origin=screenFlat({0,0});
    for(int y=0;y<H;y++)for(int x=0;x<WorldW;x++)if(pixels[y*WorldW+x].a>30){
        float dx=(x+.5f-origin.x)/80,dy=(y+.5f-origin.y)/40;
        float wx=dx+dy,wy=dy-dx;
        if(wx<-3||wy>MapSize+2)stray++;else ground++;
    }
    check(stray==0&&ground>100000,"the start corner has continuous land and no wrapped grass in the water");
    UnloadImage(shore);
    // The safe prologue spawn is inland. The fallback ocean profile needs
    // exposed water beneath its test crest, even if the spawn moves again.
    game.player={MapWalkMin,MapWalkMax};
    origin=screenFlat({0,0});
    using namespace forest_wave_crests;
    const auto coastCrests=collect(origin,1.f);
    check(forest_wave_crests::timeLocation>=0&&std::any_of(coastCrests.crests.begin(),coastCrests.crests.begin()+coastCrests.count,
          [](const Crest& c){return c.height>=60&&c.center.x>=40&&c.center.x<WorldW-40&&c.center.y>120&&c.center.y<H;}),
          "visible high crests are active off the western forest bank");
    int displayedCrests=0;
    for(int frame=0;frame<20;frame++){
        const auto waves=collect(origin,frame*.35f);
        for(int i=0;i<waves.count;i++){
            const Crest& c=waves.crests[i];
            if(c.center.x>=0&&c.center.x<WorldW&&c.center.y>=0&&c.center.y<H&&c.opacity>=.20f&&c.height>=10)
                displayedCrests++;
        }
    }
    report<<"Visible crests across 20 west bank samples: "<<displayedCrests<<'\n';
    check(displayedCrests>=180,"the west bank sustains the denser crest field over a full wave cycle");
    Crest crest{{224,505},{.94f,.342f},{-.342f,.94f},137,98,48,1,2.4f,.45f};
    auto profileTop=[&](const Crest& shape){
        BeginTextureMode(sample);ClearBackground(BLANK);
        BeginShaderMode(forest_wave_crests::material);
        SetShaderValue(forest_wave_crests::material,forest_wave_crests::timeLocation,&game.time,SHADER_UNIFORM_FLOAT);
        drawProfile(shape,origin,forest_water::variation,game.time,Face,false);
        EndShaderMode();EndTextureMode();
        Image profile=LoadImageFromTexture(sample.texture);ImageFlipVertical(&profile);
        auto* colors=static_cast<Color*>(profile.data);int top=H;
        for(int y=0;y<H&&top==H;y++)for(int x=213;x<235;x++)if(colors[y*WorldW+x].a>90){top=y;break;}
        UnloadImage(profile);return top;
    };
    int raisedTop=profileTop(crest);crest.height=0;
    int flatTop=profileTop(crest);
    report<<"Raised crest silhouette: "<<flatTop-raisedTop<<" pixels above the flat profile"<<'\n';
    check(raisedTop>=0&&flatTop<H&&flatTop-raisedTop>=55,"large waves physically extend above their projected water footprint");
    game.player={72,72};
    check(collect(screenFlat({0,0}),1.4f).count==0,"raised waves are culled in the interior of the forest");
    // The same sand pixels must meet the ridge after a window resize.
    game.activateField(WorldLocation::Desert);
    game.player={2,41};
    auto sandApron=[&](){
        BeginTextureMode(sample);ClearBackground(BLANK);
        BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);desert_art::drawOutsideGround(true);EndBlendMode();
        EndTextureMode();
        Image image=LoadImageFromTexture(sample.texture);ImageFlipVertical(&image);return image;
    };
    const Vector2 firstOrigin=screenFlat({});
    Image originalSand=sandApron();
    WorldW+=160;WorldH+=80;
    const Vector2 secondOrigin=screenFlat({});
    Image resizedSand=sandApron();
    WorldW-=160;WorldH-=80;
    const int dx=int(std::round(secondOrigin.x-firstOrigin.x)),dy=int(std::round(secondOrigin.y-firstOrigin.y));
    int edgePixels=0,shifted=0;
    if(originalSand.data&&resizedSand.data&&originalSand.format==PIXELFORMAT_UNCOMPRESSED_R8G8B8A8&&resizedSand.format==originalSand.format){
        const auto* a=static_cast<const Color*>(originalSand.data);
        const auto* b=static_cast<const Color*>(resizedSand.data);
        for(int y=0;y<originalSand.height;y+=2)for(int x=0;x<originalSand.width;x+=2){
            if(x+dx<0||y+dy<0||x+dx>=resizedSand.width||y+dy>=resizedSand.height)continue;
            const auto p=a[y*originalSand.width+x],q=b[(y+dy)*resizedSand.width+x+dx];
            if(p.a>0&&p.a<255)++edgePixels;
            if(std::max({std::abs(p.r-q.r),std::abs(p.g-q.g),std::abs(p.b-q.b),std::abs(p.a-q.a)})>4)++shifted;
        }
    }
    report<<"Sand apron resize: "<<edgePixels<<" edge samples, "<<shifted<<" mismatches"<<'\n';
    check(edgePixels>100&&shifted<edgePixels/100,"sand transition stays at the same world coordinates in a wider viewport");
    UnloadImage(originalSand);UnloadImage(resizedSand);
    UnloadRenderTexture(sample);
    check(minimap_marker::dots.vao&&wind_post::snow::snowflakes.vao&&sprite_stream::stream.vao,
          "instanced markers, snow and the shared actor stream are available");
    check(volcano_actors::turn_art::warriorProgram.id!=0,"the live warrior shader compiled");
    // Inspect the real, vertically flipped render targets, independently
    // of the profile scan. A pixel can also influence the neighbouring row.
    auto coversInk=[](const auto& profile,Texture2D texture){
        if(!texture.id||profile.texture!=texture.id)return false;
        Image source=LoadImageFromTexture(texture);
        if(!source.data)return false;
        const int w=source.width,h=source.height,n=int(profile.strips.size());
        const Color* rgba=static_cast<const Color*>(source.data);
        bool covered=source.format==PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
        for(int i=0;i<n&&covered;i++){
            const auto band=profile.strips[i];
            const int first=std::max(0,i*h/n-1),end=std::min(h,((i+1)*h+n-1)/n+1);
            for(int y=first;y<end&&covered;y++)for(int x=0;x<w;x++){
                if(rgba[(h-1-y)*w+x].a&&(band.left>x/float(w)||band.right<(x+1)/float(w))){
                    covered=false;break;
                }
            }
        }
        UnloadImage(source);
        return covered;
    };
    for(int type=0;type<PropTypeCount;type++)if(tree_wind::moves(type))
        check(coversInk(prop_coverage::profiles[type],propArt[type].texture),"plant and shadow strips include all painted texels");
    for(size_t i=0;i<desert_art::mountainArt.size();i++)
        check(coversInk(desert_art::ridgeCoverage[i],desert_art::mountainArt[i].texture),"desert mountain strips include all painted texels");
    // Test the actual GPU ring texture, including fractional physical scale,
    // a small pan, a diagonal wrap, a teleport and a change to the ice seal.
    for(bool ridgeMap:{false,true}){
        game=Game{1337151};
        game.activateField(ridgeMap?WorldLocation::Ridge:WorldLocation::Swamp);
        auto& layer=ridgeMap?ridge_art::cliffs:marsh_art::peatLayer;
        const V origin=ridgeMap?ridge::Pass:marsh::Ferry;
        for(float scale:{1.f,1.1875f}){
            renderScale=scale;
            const int w=int(std::ceil(WorldW*scale)),h=int(std::ceil(WorldH*scale));
            const auto target=render_targets::colorOnly(w,h);
            if(!target.id){check(false,"ground comparison framebuffer");continue;}
            auto image=[&](bool cached){
                BeginTextureMode(target);ClearBackground(BLANK);BeginMode2D({{0,0},{0,0},0,scale});
                if(ridgeMap)ridge_art::ground(cached);else marsh_art::ground(true,true,cached);
                EndMode2D();EndTextureMode();
                return LoadImageFromTexture(target.texture);
            };
            for(V delta:{V{0,0},V{.18f,-.21f},V{2.8f,-.4f},V{-1.6f,2.4f},V{39,6},V{0,0}}){
                game.player=origin+delta;game.time+=.317f;
                if(ridgeMap&&delta.x==0)game.ridgeLight.steps=!game.ridgeLight.steps;
                if(ridgeMap)ridge_art::prepareGround();else marsh_art::prepareGround();
                const ground_cache::View view{ridgeMap?screen({0,0}):screenFlat({0,0}),
                                              ridgeMap?ridge_art::iceMask():marsh_art::reliefEnabled()};
                check(layer.matches(view),"ground layer covers the new view and matches its current state");
                Image a=image(false),b=image(true);
                bool valid=a.data&&b.data&&a.width==w&&a.height==h&&b.width==w&&b.height==h&&
                           a.format==PIXELFORMAT_UNCOMPRESSED_R8G8B8A8&&a.format==b.format;
                int peak=0,large=0,covered=0;
                if(valid)for(int i=0;i<w*h;i++){
                    const Color c=static_cast<Color*>(a.data)[i],d=static_cast<Color*>(b.data)[i];
                    const int error=std::max({std::abs(c.r-d.r),std::abs(c.g-d.g),std::abs(c.b-d.b),std::abs(c.a-d.a)});
                    peak=std::max(peak,error);large+=error>12;covered+=d.a>250;
                }
                report<<(ridgeMap?"Ridge":"Marsh")<<" ground at "<<scale<<"x, peak "<<peak<<", >12 "<<large<<'\n';
                check(valid&&covered>w*h*.99&&large<w*h/2000&&peak<100,"cached terrain agrees with a full redraw");
                UnloadImage(a);UnloadImage(b);
            }
            UnloadRenderTexture(target);
        }
    }
    refreshDisplayLayout();size_t prepared=typography.atlasCount();
    for(int scenario=0;scenario<13;scenario++){
        game=Game{};welcome=help=paused=audioOpen=statsOpen=skillsOpen=spellBookOpen=false;mouse={0,0};dragging={};
        quickPickerSlot=-1;towerStory={};
        if(scenario==1){game.enemies[0].pos=game.player+V{2,-2};Vector2 p=screen(game.enemies[0].pos);mouse={p.x,p.y-18};}
        if(scenario==2){game.hit(game.enemies[0],1000);game.player=game.enemies[0].pos;game.openCorpse(game.enemies[0].id);}
        if(scenario==3){game.attack();game.effects.push_back({game.player,"-120",.8f,4});}
        if(scenario==4){Rectangle r=bagRect(0);mouse={r.x+20,r.y+20};}
        if(scenario==5)help=true;
        if(scenario==6)openStats();
        if(scenario==7)openSpellBook();
        if(scenario==8)audioOpen=true;
        if(scenario==9)game.hp=0;
        if(scenario==10)openSkills();
        if(scenario==11)quickPickerSlot=SkillSlotCount;
        if(scenario==12){game.enterMageTower();towerStory.phase=TowerPhase::TravelOut;}
        renderScene();
        report<<"Typography scenario "<<scenario<<": "<<prepared<<" -> "<<typography.atlasCount()<<'\n';
        check(typography.atlasCount()==prepared,"first use of combat, hover and menu text does not load font atlases mid-frame");
    }
    towerStory={};quickPickerSlot=-1;
    // The modal UI must stay responsive without submitting a fresh world.
    // Releasing the panel resumes rendering even before the next game tick.
    game=Game{};welcome=statsOpen=skillsOpen=paused=help=spellBookOpen=audioOpen=false;
    for(bool* panel:{&paused,&spellBookOpen,&audioOpen,&help,&weaponWheelOpen,&developerMenuOpen}){
        const auto count=pausedWorldCache.builds;
        *panel=true;renderScene();mouse={500,316};renderScene();
        check(pausedWorldCache.ready&&pausedWorldCache.builds==count+1&&hovered.kind==HoverKind::None,
              "a suspended field is rendered once while the pointer moves over the panel");
        invalidatePausedWorld();renderScene();
        check(pausedWorldCache.builds==count+2,"an invalidated panel background is replaced even at the same game time");
        *panel=false;renderScene();
        check(!pausedWorldCache.ready,"the first live frame releases the frozen world");
    }
    auto count=pausedWorldCache.builds;
    quickPickerSlot=0;renderScene();quickPickerSlot=1;renderScene();
    check(pausedWorldCache.ready&&pausedWorldCache.builds==count+1,"switching shortcut slots reuses the suspended scene");
    quickPickerSlot=-1;renderScene();
    game.addGround(item(Kind::Sword),game.player+V{-1,1});
    game.forage.push_back({931,item(Kind::Mushroom),game.player+V{1,1}});
    for(Slot pickup:{Slot{Place::Ground,game.ground.back().id},Slot{Place::Forage,game.forage.back().id}}){
        beginDrag(pickup);openWeaponWheel(true);renderScene();
        count=pausedWorldCache.builds;
        renderScene();
        check(dragging.place==pickup.place&&pausedWorldCache.builds==count,"a held world pickup stays hidden during a drag");
        mouse=wheelCenter();mouse.y-=140;
        finishDrag();renderScene();renderScene();
        const auto* original=game.get(pickup);
        check(original&&!original->empty()&&dragging.place==Place::None&&pausedWorldCache.builds==count+1,
              "an unsupported wheel drop restores the pickup on release without advancing time");
        closeWeaponWheel();renderScene();
    }
    openWeaponWheel();renderScene();count=pausedWorldCache.builds;
    const auto hand=equipRect(0);
    mouse={hand.x+hand.width*.5f,hand.y+hand.height*.5f};
    beginDrag({Place::Bag,4});finishDrag();renderScene();renderScene();
    check(game.equipment[0].kind==Kind::Bow&&pausedWorldCache.builds==count+1,"changing equipped weapons in the wheel refreshes the hero once");
    closeWeaponWheel();renderScene();
    game.enterMageTower();game.towerFloor=MerchantFloor;game.player=MerchantPosition+V{-1,0};
    count=pausedWorldCache.builds;
    check(nearestTowerInteraction()&&towerPanelOpen,"open Miron at the counter");
    renderScene();renderScene();
    check(pausedWorldCache.ready&&pausedWorldCache.builds==count+1,"the shop can reuse the tower view");
    selectMerchantSale({Place::Equip,0});executeMerchantTrade(1);renderScene();
    check(game.equipment[0].empty()&&pausedWorldCache.builds==count+2,"trading equipped gear refreshes the tower view");
    closeTowerPanel();
    game=Game{};welcome=help=paused=audioOpen=statsOpen=skillsOpen=spellBookOpen=false;mouse={0,0};dragging={};refreshDisplayLayout();renderScene();
    BeginDrawing();ClearBackground(BLACK);presentCanvas();Image screenshot=presentedImage();ExportImage(screenshot,"qa-v18/optimized-fullscreen.png");UnloadImage(screenshot);EndDrawing();finishFramePacing();
    report<<"Checks: "<<checks<<"; failures: "<<failures<<'\n';return failures==0;
}


