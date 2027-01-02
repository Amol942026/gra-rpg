#pragma once
#include <cstring>
extern "C" int glfwGetWindowAttrib(GLFWwindow*,int);

bool runEnvironmentQA(){
    if(fullScreen()){toggleFullScreen();BeginDrawing();EndDrawing();refreshDisplayLayout();}
    fs::create_directories("qa-v14");std::ofstream report("qa-v14/environment-display-tests.txt");int checks=0,failures=0;
    auto check=[&](bool ok,const char* label){checks++;if(!ok)failures++;report<<(ok?"PASS: ":"FAIL: ")<<label<<'\n';report.flush();};
    auto pump=[](){BeginDrawing();ClearBackground(Ink);EndDrawing();refreshDisplayLayout();};
    game=Game{};welcome=help=paused=audioOpen=statsOpen=skillsOpen=spellBookOpen=false;dragging={};mouse={0,0};
    prepareCanvas(1);Prop prop{game.player,0,1};
    check(plant_filter::shader.id!=0,"shared plant coverage shader loaded");
    // Exercise the real pointer transform even on a smaller monitor.
    for(auto display:{DisplayLayout::fit(1366,768),DisplayLayout::fit(3840,2160),
                      DisplayLayout::fit(4921,2593),DisplayLayout::fit(7611,4235)}){
        const Rectangle client{0,0,float(display.width),float(display.height)};
        const plant_filter::View view{display.zoom,display.zoom};
        int wrong=0;
        for(int x=0;x<display.width;x++)
            wrong+=view.column(display.pointer({float(x),0},client).x)!=x;
        for(int y=0;y<display.height;y++)
            wrong+=view.row(display.pointer({0,float(y)},client).y)!=y;
        check(!wrong,"foliage picking retains every native cursor pixel at fractional zoom");
    }
    tree_wind::beginFrame();
    check(treeShift(prop,208,2)==0&&treeShift(prop,220,7)==0,"tree root and ground shadow remain anchored");
    check(std::abs(treeShift(prop,45,0)-treeShift(prop,45,2))>1,"tree crown changes position with wind");
    Prop other=prop;other.pos=other.pos+V{2,3};
    check(std::abs(treeShift(prop,45,2)-treeShift(other,45,2))>.2f,"trees have spatially staggered sway");
    check(std::abs(treeShift(prop,45,2))>std::abs(treeShift(prop,180,2)),"crown bends more than lower trunk");
    RenderTexture2D sample=LoadRenderTexture(720,600);std::vector<Color> previous;
    for(float size:{.8f,1.4f})for(float time:{0.f,1.1f,2.4f,4.7f}){
        prop.size=size;game.time=time;
        // Use the world blend equation: a covered leaf contributes its
        // sampled alpha once, not alpha squared on a transparent target.
        BeginTextureMode(sample);ClearBackground(BLANK);native_world::beginOpaqueFrame();
        drawPropTexture(prop,propArt[0].texture,false,WHITE);
        native_world::finishOpaqueBackground();EndTextureMode();
        Image im=LoadImageFromTexture(sample.texture);ImageFlipVertical(&im);Color* pixels=LoadImageColors(im);
        int compared=0,mismatches=0,coverageErrors=0,opaque=0,changed=0;
        Vector2 base=screen(prop.pos);
        for(int y=int(base.y-177*size);y<int(base.y+17*size);y+=2)for(int x=int(base.x-75*size);x<int(base.x+75*size);x+=2){
            bool visible=pixels[y*720+x].a>=160,hit=propContains(prop,{x+.5f,y+.5f});
            coverageErrors+=propMaskRow(prop,base,y+.5f).coverage(x+.5f)!=pixels[y*720+x].a;
            compared++;mismatches+=visible!=hit;opaque+=visible;
        }
        report<<"Sway scale="<<size<<", t="<<time<<", silhouette mismatches="<<mismatches<<"/"<<compared<<'\n';
        report<<"Coverage mismatches="<<coverageErrors<<"/"<<compared<<'\n';
        check(opaque>400&&mismatches==0&&coverageErrors==0,"animated GPU silhouette and mouse picking agree");
        if(!previous.empty()){for(int i=0;i<720*600;i++)changed+=pixels[i].a!=previous[i].a;check(changed>150,"wind changes the rendered tree across frames");}
        previous.assign(pixels,pixels+720*600);UnloadImageColors(pixels);UnloadImage(im);
    }
    UnloadRenderTexture(sample);
    // Include translated cameras, fractional scales, the last partial strip
    // and both integer mouse coordinates and pixel centres. Requiring every
    // byte also catches errors that have not yet crossed the picking threshold.
    {
        const auto savedQuality=graphicsQuality;
        constexpr int w=760,h=920;
        const auto target=LoadRenderTexture(w,h);
        const Vector2 offset{w*.5f+.31f,h-103.17f};
        int points=0,different=0,wrong=0,variants=0;
        for(int mode=1;mode<=4;mode++){
            graphicsQuality.select({graphics::Mode(mode),false});
            for(int type=0;type<PropTypeCount;type++)if(tree_wind::moves(type))for(int f=0;f<3;f++){
                tree_wind::beginFrame();
                const float zoom=f==0?.79f:f==1?1.f:1.319f;
                game.time=.37f+1.371f*f;
                // Include both sides of a tall hill, including the root transition.
                const V at=f==0?game.player:f==1?V{9,55}:V{19,55};
                const Prop p{at+V{.115f+f*.23f,.31f-f*.066f},type,.81f+f*.231f};
                const Vector2 base=screen(p.pos);
                BeginTextureMode(target);ClearBackground(BLANK);BeginMode2D({offset,base,0,zoom});
                native_world::beginOpaqueFrame();drawPropTexture(p,propArt[type].texture,false,WHITE);
                native_world::finishOpaqueBackground();EndMode2D();EndTextureMode();
                Image picture=LoadImageFromTexture(target.texture);
                if(!picture.data||picture.format!=PIXELFORMAT_UNCOMPRESSED_R8G8B8A8){
                    check(false,"leaf alpha readback");if(picture.data)UnloadImage(picture);continue;
                }
                const auto* pixels=static_cast<Color*>(picture.data);
                const float s=zoom*propArtSize(p);
                int solid=0,bytes=0,hits=0;
                for(int y=std::max(0,int(offset.y-210*s));y<std::min(h,int(offset.y+24*s));++y){
                    auto row=propMaskRow(p,base,base.y+(y+.5f-offset.y)/zoom);
                    auto pointer=propMaskRow(p,base,base.y+(y-offset.y)/zoom);
                    for(int x=std::max(0,int(offset.x-110*s));x<std::min(w,int(offset.x+110*s));++x){
                        const int alpha=pixels[(h-1-y)*w+x].a;
                        bytes+=row.coverage(base.x+(x+.5f-offset.x)/zoom)!=alpha;
                        hits+=pointer.contains(base.x+(x-offset.x)/zoom)!=(alpha>=160);
                        ++points;solid+=alpha>=160;
                    }
                }
                if(solid<=60||bytes||hits)report<<"plant="<<type<<" quality="<<mode<<" zoom="<<zoom
                    <<" opaque="<<solid<<" coverage="<<bytes<<" pointer="<<hits<<'\n';
                check(solid>60&&!bytes&&!hits,"wind, zoom and mouse use the same leaf edges");
                ++variants;different+=bytes;wrong+=hits;UnloadImage(picture);
            }
        }
        report<<"Wind variants="<<variants<<" points="<<points<<" alpha errors="<<different<<" pointer errors="<<wrong<<'\n';
        // Cross the batch boundary, then interrupt it with a static object.
        auto crowns=[&](bool grouped){
            tree_wind::beginFrame();
            BeginTextureMode(target);ClearBackground(BLANK);
            BeginMode2D({{w*.5f,h*.5f+120},screen(game.player),0,1.12f});
            native_world::beginOpaqueFrame();
            plant_filter::Batch batch;
            for(int i=0;i<plant_filter::BatchSize+9;++i){
                const int type=i==plant_filter::BatchSize+2?6:i%3==0?0:i%3==1?4:5;
                if(!tree_wind::moves(type))batch.finish();
                const V d{float(i%5-2),float(i/5-2)};
                Prop p{game.player+d*1.7f,type,.8f+i*.023f};
                drawPropTexture(p,propArt[type].texture,false,Fade(WHITE,i%3?.55f:1.f),grouped?&batch:nullptr);
            }
            batch.finish();native_world::finishOpaqueBackground();EndMode2D();EndTextureMode();
            return LoadImageFromTexture(target.texture);
        };
        auto one=crowns(false),many=crowns(true);
        check(one.data&&many.data&&one.format==PIXELFORMAT_UNCOMPRESSED_R8G8B8A8&&many.format==one.format&&
              std::memcmp(one.data,many.data,w*h*sizeof(Color))==0,"batching preserves every colour and alpha byte across crowns and static objects");
        UnloadImage(one);UnloadImage(many);
        UnloadRenderTexture(target);graphicsQuality=savedQuality;tree_wind::beginFrame();
    }
    // Measure the actual surface pass before particles, wind, shadows and
    // actors. They move independently and are allowed to cross dry grass.
    game=Game{};game.player={3,15};game.props.clear();game.enemies.clear();game.messageTime=0;mouse={0,0};
    for(int i=0;i<2;i++){game.time=i*1.8f;renderScene();saveTexture(canvas,TextFormat("qa-v14/water-%d.png",i));}
    check(forest_water::valley.id&&forest_water::riverBanks.id&&forest_water::banksLocation>=0,
          "painted valley and its river bounds are available");
    int waterChanges=0,landChanges=0,waterPixels=0,landPixels=0,dryChanges=0,dryPixels=0;
    int cliffPixels=0,cliffChanges=0;
    // Include the actual spawn and a view where the near cliff exposes
    // the painted river. Moving the spawn inland need not expose any water.
    for(V camera:{V{3,15},ForestArrival,V{MapWalkMin,MapWalkMax}}){
        game.player=camera;
        // The near cliff covers part of the valley. Its silhouette is
        // independent of the water shader and must itself stay still.
        BeginTextureMode(canvas);ClearBackground(BLANK);forest_cliff::draw();EndTextureMode();
        Image cliff=LoadImageFromTexture(canvas.texture);ImageFlipVertical(&cliff);
        Color* wall=LoadImageColors(cliff);UnloadImage(cliff);
        auto paintSurface=[&](bool reuse){
            BeginTextureMode(canvas);ClearBackground(worldClearColor());
            native_world::beginOpaqueFrame();clip(0,0,WorldW,WorldH);
            forest_cliff::view.target=reuse?&canvas:nullptr;
            drawWorldSurface(true);
            forest_cliff::view.target=nullptr;
            EndScissorMode();native_world::finishOpaqueBackground();EndTextureMode();
        };
        // Include both cold and warm starts, then change the projection.
        // Compare the entire pass, including the river between rock faces.
        for(int i=0;i<5;i++)paintSurface(true);
        std::array<Color*,2> frames{};
        for(int i=0;i<2;i++){
            game.time=i*1.8f;
            paintSurface(false);
            Image reference=LoadImageFromTexture(canvas.texture);
            paintSurface(true);
            Image replay=LoadImageFromTexture(canvas.texture);
            check(reference.data&&replay.data&&reference.format==PIXELFORMAT_UNCOMPRESSED_R8G8B8A8&&
                replay.format==reference.format&&reference.width==replay.width&&reference.height==replay.height&&
                std::memcmp(reference.data,replay.data,size_t(reference.width)*reference.height*4)==0,
                "after a camera stop, reusing opaque cliff pixels preserves the animated river exactly");
            UnloadImage(reference);ImageFlipVertical(&replay);
            frames[i]=LoadImageColors(replay);UnloadImage(replay);
        }
        const auto crop=terrain_paint::panoramaCrop(forest_water::valley);
        for(int y=40;y<WorldH-30;y++)for(int x=30;x<WorldW-30;x++){
            const V world=toWorld({x+.5f,y+.5f});
            const int k=y*canvas.texture.width+x;
            const Color a=frames[0][k],b=frames[1][k];
            const bool changed=a.r!=b.r||a.g!=b.g||a.b!=b.b;
            const float u=crop.x+(x+.5f)*crop.width/WorldW,v=crop.y+(y+.5f)*crop.height/WorldH;
            if(waterAt(world)){
                if(wall[k].a==255){++cliffPixels;cliffChanges+=changed;}
                else if(u>440&&u<580&&v>650&&v<785){++waterPixels;waterChanges+=changed;}
                else if(v<275){++dryPixels;dryChanges+=changed;}
            }
            if(world.x>1.5f&&world.x<5.5f&&world.y>8&&world.y<22&&std::abs(x-525)>100){
                ++landPixels;landChanges+=changed;
            }
        }
        UnloadImageColors(wall);
        for(auto* frame:frames)UnloadImageColors(frame);
    }
    report<<"Water changed pixels="<<waterChanges<<"/"<<waterPixels<<", land changes="<<landChanges<<"/"<<landPixels
          <<", distant forest changes="<<dryChanges<<"/"<<dryPixels
          <<", cliff changes="<<cliffChanges<<"/"<<cliffPixels<<'\n';
    check(waterPixels>3000&&waterChanges>700&&waterChanges>waterPixels/4,"wind visibly animates the rendered river");
    check(cliffPixels>10000&&cliffChanges==0,"the foreground cliff hides the animated river");
    check(landPixels>10000&&landChanges<60,"water animation does not move or paint over land");
    check(dryPixels>10000&&dryChanges==0,"refraction never moves distant trees or mountain ridges");
    game=Game{};mouse={0,0};
    for(int i=0;i<3;i++){
        game.time=.6f+i*.44f;renderScene();saveTexture(canvas,TextFormat("qa-v14/forest-arrival-water-%d.png",i));
    }
    game=Game{};game.player={5,15};game.enemies.clear();game.props={{{3,15},0,1.4f},{{4,14},0,1},{{6,13},0,.85f}};
    for(int i=0;i<3;i++){
        game.time=i*1.1f;Vector2 base=screen(game.props[0].pos);
        mouse={base.x+treeShift(game.props[0],80,game.time)*1.4f,base.y+(80-208)*1.4f};
        check(pickWorld(mouse).kind==HoverKind::Prop,"swaying canopy retains hover and HUD information");
        renderScene();saveTexture(canvas,TextFormat("qa-v14/wind-trees-%d.png",i));
    }
    if(IsWindowHidden())ClearWindowState(FLAG_WINDOW_UNDECORATED);
    pump();
    int width=GetScreenWidth(),height=GetScreenHeight();
    auto centered=[](int monitor){
        const auto area=windowWorkArea(monitor);const auto frame=windowFrame();const auto p=GetWindowPosition();
        const float dx=2*(p.x-frame.left-area.x)+GetScreenWidth()+frame.left+frame.right-area.width;
        const float dy=2*(p.y-frame.top-area.y)+GetScreenHeight()+frame.top+frame.bottom-area.height;
        return area.width>0&&area.height>0&&std::abs(dx)<=2&&std::abs(dy)<=2&&
               GetScreenWidth()+frame.left+frame.right<=area.width&&GetScreenHeight()+frame.top+frame.bottom<=area.height;
    };
    const auto visible=[](){constexpr int GlfwVisible=0x00020004;return glfwGetWindowAttrib(glfwGetCurrentContext(),GlfwVisible)!=0;};
    // Real raylib window transitions, using the same F11 and Options actions as gameplay.
    welcome=true;paused=true;dragging={Place::Bag,0};audioDragging=0;
    check(displayAction(true),"F11 action is available even in welcome/pause");pump();
    int monitor=GetCurrentMonitor();
    check(fullScreen()&&GetScreenWidth()==GetMonitorWidth(monitor)&&GetScreenHeight()==GetMonitorHeight(monitor),"borderless fullscreen covers the monitor at its native resolution");
    check(dragging.place==Place::None&&audioDragging<0,"display transition cancels item and volume drags");
    check(welcome&&paused,"display transition preserves open menu and pause state");
    float logicalWidth=viewport.width,logicalHeight=viewport.height;
    check(logicalWidth==GetScreenWidth()&&logicalHeight==GetScreenHeight()&&canvas.texture.width==GetRenderWidth()&&canvas.texture.height==GetRenderHeight(),"fullscreen fills the entire monitor");
    bool bagMapping=true;
    for(int i=0;i<BagSize;i++){
        Rectangle r=bagRect(i);Vector2 p{r.x+r.width/2,r.y+r.height/2};
        Vector2 native{viewport.x+p.x*renderScale*viewport.width/GetRenderWidth(),viewport.y+p.y*renderScale*viewport.height/GetRenderHeight()};
        mouse=pointerToGame(native);
        Slot hit=hoverSlot();bagMapping&=hit.place==Place::Bag&&hit.index==i;
    }
    check(bagMapping,"all 25 inventory cells map correctly in fullscreen");
    mouse={0,0};renderScene();saveTexture(canvas,"qa-v14/fullscreen-welcome.png");
    check(textWidth("Pełny ekran",17)<menuScreenChoice(true).width,"fullscreen label fits its Options button");
    welcome=paused=false;renderScene();saveTexture(canvas,"qa-v14/fullscreen-game.png");
    paused=true;menuPageTo(MenuPage::Options);auto windowChoice=menuScreenChoice(false);
    mouse={windowChoice.x+windowChoice.width/2,windowChoice.y+windowChoice.height/2};
    gameMenuEvent(false,0,false,true);check(!fullScreen()&&paused,"Options returns to windowed mode without leaving pause");pump();
    const auto area=windowWorkArea(monitor);const auto frame=windowFrame();
    check(!fullScreen()&&GetScreenWidth()==std::min(width,area.width-frame.left-frame.right)&&
          GetScreenHeight()==std::min(height,area.height-frame.top-frame.bottom),"window dimensions fit the work area with its decorated frame");
    check(centered(monitor),"the full window frame is centered in the monitor work area");
    check(IsWindowHidden()&&!visible(),"real fullscreen transitions leave the diagnostic window hidden");
    paused=false;mouse={500,450};check(!displayAction(false)&&!fullScreen(),"without F11 the world input does not toggle fullscreen");
    statsOpen=true;game.allocationRequired=true;float hp=game.hp,mana=game.mana,time=game.time;
    displayAction(true);pump();displayAction(true);pump();
    check(statsOpen&&game.allocationRequired&&game.hp==hp&&game.mana==mana&&game.time==time,"fullscreen switches preserve mandatory level allocation and game state");
    statsOpen=false;game.allocationRequired=false;
    SetWindowPosition(area.x+frame.left,area.y+frame.top-60);
    GLFWwindow* native=glfwGetCurrentContext();
    auto iconify=glfwSetWindowIconifyCallback(native,nullptr);
    glfwSetWindowIconifyCallback(native,iconify);
    check(iconify==windowIconifyChanged,"production restore handler is chained to the GLFW callback");
    if(iconify){
        // Replay iconify events through the owned hidden window's callback.
        // The real centering path runs without bringing any window onscreen.
        const auto before=GetWindowPosition();
        iconify(native,1);updateWindowPlacement();
        check(IsWindowMinimized()&&GetWindowPosition().y==before.y,"minimization leaves the window untouched");
        iconify(native,0);updateWindowPlacement();pump();
        check(!IsWindowMinimized()&&centered(monitor),"restoring a window from minimization recenters the decorated frame");
        check(IsWindowHidden()&&!visible(),"restore callback test never displays the diagnostic window");
    }
    game=Game{};welcome=help=paused=audioOpen=statsOpen=skillsOpen=spellBookOpen=false;dragging={};mouse={0,0};
    report<<"Checks: "<<checks<<"; failures: "<<failures<<'\n';return failures==0;
}
