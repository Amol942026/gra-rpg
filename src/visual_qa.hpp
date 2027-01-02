#pragma once
#include "native_world.hpp"
void saveTexture(RenderTexture2D target,const std::string& path) {
    Image im=LoadImageFromTexture(target.texture);
    ImageFlipVertical(&im);
    if(!ExportImage(im,path.c_str()))TraceLog(LOG_ERROR,"Cannot save visual QA: %s",path.c_str());
    UnloadImage(im);
}
void prepareDisplay(int width,int height){
    displayLayout=DisplayLayout::fit(width,height);
    width=displayLayout.width;height=displayLayout.height;
    WorldW=displayLayout.logicalWidth-SidebarWidth;
    WorldH=displayLayout.logicalHeight;
    if(!canvas.id||canvas.texture.width!=width||canvas.texture.height!=height){
        if(canvas.id)UnloadRenderTexture(canvas);
        canvas=LoadRenderTexture(width,height);
        SetTextureFilter(canvas.texture,TEXTURE_FILTER_POINT);
        invalidatePausedWorld();
    }
    renderScale=displayLayout.zoom;
    typography.setScale(renderScale);
}
// Fixed-aspect captures explicitly request the design resolution.
void prepareCanvas(float pixelsPerUnit) {
    const int width=std::max(1,int(std::floor(W*pixelsPerUnit)));
    prepareDisplay(width,int(std::ceil(double(width)*H/W)));
}
Rectangle presentationViewport{};
Vector2 pointerToGame(Vector2 raw){
    return displayLayout.pointer(raw,viewport);
}
void refreshDisplayLayout(){
    if(GetRenderWidth()<1||GetRenderHeight()<1||GetScreenWidth()<1||GetScreenHeight()<1)return;
    prepareDisplay(GetRenderWidth(),GetRenderHeight());
    // Presentation is one-to-one in framebuffer pixels. Input arrives in
    // window coordinates, which can differ on a scaled Windows desktop.
    presentationViewport={0,0,float(canvas.texture.width),float(canvas.texture.height)};
    viewport={0,0,float(GetScreenWidth()),float(GetScreenHeight())};
    scale=renderScale*viewport.width/canvas.texture.width;
    // raylib 5.5 installs an inverse DPI mouse scale during InitWindow on
    // Windows and retains it after resizing/fullscreen. Our viewport already
    // handles that conversion; read raw client coordinates, just as drawn.
    SetMouseOffset(0,0);
    SetMouseScale(1,1);
    mouse=pointerToGame(GetMousePosition());
    game_cursor::update();
}
void presentCanvas(){
    // BeginDrawing() can carry a separate Windows DPI transform (e.g. 150%).
    // This final pass is explicitly one framebuffer pixel per canvas pixel.
    rlDrawRenderBatchActive();rlDisableScissorTest();
    bool shared=sync_present::begin(GetWindowHandle(),GetRenderWidth(),GetRenderHeight(),swapInterval);
    if(shared){rlEnableFramebuffer(sync_present::framebuffer());rlDisableBackfaceCulling();}
    ClearBackground(BLACK);
    rlViewport(0,0,GetRenderWidth(),GetRenderHeight());
    rlMatrixMode(RL_PROJECTION);rlLoadIdentity();
    // DirectX's first memory row is the top of the image, opposite to a native
    // OpenGL backbuffer. Write the shared surface in DirectX row order.
    if(shared)rlOrtho(0,GetRenderWidth(),0,GetRenderHeight(),0,1);
    else rlOrtho(0,GetRenderWidth(),GetRenderHeight(),0,0,1);
    rlMatrixMode(RL_MODELVIEW);rlLoadIdentity();
    // The canvas is a complete, opaque game frame. Its antialiased RGB has
    // already been composited; multiplying it by coverage alpha again darkens
    // and softens text. Copy pixels one-to-one instead of blending them twice.
    rlSetBlendFactors(RL_ONE,RL_ZERO,RL_FUNC_ADD);BeginBlendMode(BLEND_CUSTOM);
    DrawTexturePro(canvas.texture,{0,0,float(canvas.texture.width),-float(canvas.texture.height)},presentationViewport,{0,0},0,WHITE);EndBlendMode();
    if(shared){rlDrawRenderBatchActive();rlEnableBackfaceCulling();rlDisableFramebuffer();sync_present::end();}
}
Image presentedImage(){
    rlDrawRenderBatchActive();
    int width=0,height=0;
    if(auto* pixels=sync_present::readback(width,height))return {pixels,width,height,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    return {rlReadScreenPixels(GetRenderWidth(),GetRenderHeight()),GetRenderWidth(),GetRenderHeight(),1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
}
// A modal panel can reuse a stationary world. Keep its controls, labels
// and the complete HUD live and at native resolution.
struct PausedWorldCache {
    RenderTexture2D art{};
    bool ready=false,fallingBodies=false;
    float time=-1;
    V player{};
    WorldLocation location=WorldLocation::Forest;
    int floor=-1;
    Slot hiddenPickup{};
    unsigned builds=0;
} pausedWorldCache;
void invalidatePausedWorld(){pausedWorldCache.ready=false;}
void unloadPausedWorld(){if(pausedWorldCache.art.id)UnloadRenderTexture(pausedWorldCache.art);pausedWorldCache={};}
void prepareLiveWorld(const RenderTexture2D* background=nullptr){
 // The distant desert panorama has its own economical buffer. It never
 // contains characters, their shadows, or the immediate terrain.
 if(game.inDesert())desert_art::renderBackdrop(renderScale);
 if(game.inRidge())ridge_art::prepareGround();
 if(game.inMarsh())marsh_art::prepareGround();
 performance.end(RenderStage::Backdrop,true);
 if(background){
  // The sky and water are independent of actor poses and hit testing.
  // Submit them into the final world target before building the rigs so
  // the GPU can work during the CPU's most expensive part of the frame.
  // The sidebar is opaque. Clear colour and depth once on the entire
  // attachment, avoiding a second scissored clear of almost every pixel.
  BeginTextureMode(*background);ClearBackground(worldClearColor());
  BeginMode2D({{0,0},{0,0},0,renderScale});
  native_world::beginOpaqueFrame();clip(0,0,WorldW,WorldH);
  forest_cliff::view.target=background;
  drawWorldBackground(true);
  forest_cliff::view.target=nullptr;
  EndScissorMode();native_world::finishOpaqueBackground();EndMode2D();EndTextureMode();
  native_world::submitLayer();
 }
 world_shadows::prepare();performance.end(RenderStage::Shadows,true);
}
// Input arrives before the next render. Pick against the world scale the
// player actually saw, even when the controller just scheduled a new step.
float lastWorldScale=0;
Camera2D panelCamera(){
    const Vector2 offset=panelOrigin();
    return {{offset.x*renderScale,offset.y*renderScale},{0,0},0,renderScale};
}
void renderScene() {
    PlayClock::View view(playClock,game);
    lastWorldScale=0;
    if(!welcome)hero_portrait::prepare();
    if(welcome){
        PanelPointer pointer(mouse);
        BeginTextureMode(canvas);ClearBackground(Ink);BeginMode2D(panelCamera());
        native_world::beginOpaqueFrame();
        menu_scene::draw(menuClock);drawGameMenu();if(developerMenuOpen)drawDeveloperUi();
        native_world::finishOpaqueBackground();
        EndMode2D();EndTextureMode();performance.end(RenderStage::Hud,true);return;
    }
    if(intro.chamber()){
        world_shadows::prepare(true);
        PanelPointer pointer(mouse);
        BeginTextureMode(canvas);ClearBackground(Ink);BeginMode2D(panelCamera());
        if(paused)native_world::beginOpaqueFrame();
        drawIntroChamber();drawGameMenu();drawDeveloperUi();if(paused)native_world::finishOpaqueBackground();EndMode2D();EndTextureMode();actor_art::finishShadowFrame();performance.end(RenderStage::Hud,true);return;
    }
    if(towerStory.chamber()){
        if(!towerStory.credits())world_shadows::prepare(true);
        PanelPointer pointer(mouse);
        BeginTextureMode(canvas);ClearBackground(Ink);BeginMode2D(panelCamera());
        if(paused)native_world::beginOpaqueFrame();
        drawTowerChamber();drawGameMenu();drawDeveloperUi();if(paused)native_world::finishOpaqueBackground();EndMode2D();EndTextureMode();actor_art::finishShadowFrame();performance.end(RenderStage::Hud,true);return;
    }
    const bool freeze=(stack_picker::active()||journal_ui::active||statsOpen||skillsOpen||spellBookOpen||paused||help||audioOpen||
                       weaponWheelOpen||quickPickerSlot>=0||towerPanelOpen||developerMenuOpen)&&
                      !intro.active()&&!towerStory.active();
    const float nativeScale=renderScale;
    const int referenceWidth=freeze||nativeWorldRendering||intro.active()||towerStory.active()?0:
        graphicsQuality.worldWidth(nativeScale,graphicsQuality.scaleStep);
    const float worldScale=float(referenceWidth)/BaseWorldW;
    bool separateWorld=referenceWidth>0;
    if(separateWorld){
        const int width=int(std::ceil(WorldW*double(referenceWidth)/BaseWorldW));
        const int height=int(std::ceil(WorldH*double(referenceWidth)/BaseWorldW));
        if(!worldCanvas.id||worldCanvas.texture.width!=width||worldCanvas.texture.height!=height){
            if(worldCanvas.id)UnloadRenderTexture(worldCanvas);
            worldCanvas=LoadRenderTexture(width,height);
            if(worldCanvas.id&&worldCanvas.texture.id){
                SetTextureFilter(worldCanvas.texture,TEXTURE_FILTER_BILINEAR);
                // A filtered sample along the left edge must not pick up a
                // texel from the far side of the fractional world viewport.
                SetTextureWrap(worldCanvas.texture,TEXTURE_WRAP_CLAMP);
            }
            else{
                if(worldCanvas.id)UnloadRenderTexture(worldCanvas);
                worldCanvas={};separateWorld=false;graphicsQuality.scaleStep=0;
                graphicsQuality.settings.dynamic=false;
            }
        }
        if(separateWorld)lastWorldScale=renderScale=worldScale;
    }
    const bool earlyBackground=!freeze&&backdrop_visibility::enabled;
    if(freeze)hovered={};
    // Falls advance during mandatory allocation, but ESC and sound settings
    // suspend the allocation itself. Rebuild once more on the landing frame.
    const bool fallingBodies=freeze&&!paused&&!audioOpen&&game.allocationRequired&&
        std::any_of(game.enemies.begin(),game.enemies.end(),[](const Enemy& e){return e.dying();});
    // A pickup dragged into the wheel is absent from drawWorld until release,
    // including failed drops and focus loss. Inventory drags only affect the HUD.
    const Slot hidden=(dragging.place==Place::Ground||dragging.place==Place::Forage)?dragging:Slot{};
    const auto& cached=pausedWorldCache;
    bool refresh=!cached.ready||fallingBodies||cached.fallingBodies||cached.time!=game.time||
                 distance(cached.player,game.player)>0||cached.location!=game.location||cached.floor!=game.towerFloor||
                 cached.hiddenPickup.place!=hidden.place||cached.hiddenPickup.index!=hidden.index;
    if(freeze){
        if(!pausedWorldCache.art.id||pausedWorldCache.art.texture.width!=canvas.texture.width||pausedWorldCache.art.texture.height!=canvas.texture.height){
            if(pausedWorldCache.art.id)UnloadRenderTexture(pausedWorldCache.art);
            pausedWorldCache.art=LoadRenderTexture(canvas.texture.width,canvas.texture.height);SetTextureFilter(pausedWorldCache.art.texture,TEXTURE_FILTER_POINT);refresh=true;
        }
        if(refresh){
            prepareLiveWorld();
            BeginTextureMode(pausedWorldCache.art);ClearBackground(Ink);BeginMode2D({{0,0},{0,0},0,renderScale});
            native_world::beginOpaqueFrame();drawWorld();native_world::finishOpaqueBackground();actor_art::finishShadowFrame();EndMode2D();EndTextureMode();
            pausedWorldCache.hiddenPickup=hidden;
            pausedWorldCache.ready=true;pausedWorldCache.fallingBodies=fallingBodies;pausedWorldCache.time=game.time;pausedWorldCache.player=game.player;pausedWorldCache.location=game.location;pausedWorldCache.floor=game.towerFloor;pausedWorldCache.builds++;
        }
    }else{invalidatePausedWorld();prepareLiveWorld(earlyBackground?&(separateWorld?worldCanvas:canvas):nullptr);}
    actor_art::pickingFromPreparedFrame=!freeze||refresh;hovered=pickWorld(mouse);actor_art::pickingFromPreparedFrame=false;
    performance.end(RenderStage::Picking);
    if(separateWorld){
        BeginTextureMode(worldCanvas);if(!earlyBackground)ClearBackground(worldClearColor());BeginMode2D({{0,0},{0,0},0,renderScale});
        native_world::beginOpaqueFrame();drawWorld(earlyBackground);native_world::finishOpaqueBackground();actor_art::finishShadowFrame();
        EndMode2D();EndTextureMode();renderScale=nativeScale;
    }
    BeginTextureMode(canvas);
    if(!earlyBackground||separateWorld)ClearBackground(Ink);
    Camera2D camera{{0,0},{0,0},0,renderScale};
    BeginMode2D(camera);
    if(freeze){
        DrawTexturePro(pausedWorldCache.art.texture,{0,0,float(pausedWorldCache.art.texture.width),-float(pausedWorldCache.art.texture.height)},{0,0,canvas.texture.width/renderScale,canvas.texture.height/renderScale},{0,0},0,WHITE);
        if(paused)native_world::beginOpaqueFrame();
    }else if(separateWorld){
        rlSetBlendFactors(RL_ONE,RL_ZERO,RL_FUNC_ADD);BeginBlendMode(BLEND_CUSTOM);
        const float usedHeight=WorldH*worldScale;
        DrawTexturePro(worldCanvas.texture,{0,worldCanvas.texture.height-usedHeight,WorldW*worldScale,-usedHeight},
                       {0,0,float(WorldW),float(WorldH)},{0,0},0,WHITE);EndBlendMode();
        if(paused)native_world::beginOpaqueFrame();
    }else{native_world::beginOpaqueFrame();drawWorld(earlyBackground);if(!paused)native_world::finishOpaqueBackground();actor_art::finishShadowFrame();}
    if(earlyBackground)native_world::submitLayer();
    performance.end(RenderStage::World,true);
    // Labels and the complete HUD always use the native final pixel scale.
    drawWorldLabels();
    drawUI();
    if(!intro.active()){
        drawHoveredName();drawSkillHud();drawBowHud();drawWeaponWheel();tooltip();drawFieldSiteTooltip();drawQuickPicker();
    }
    if(!intro.active()&&!towerStory.active()&&dragging.place!=Place::None){
        Item* p=game.get(dragging);if(p)icon(*p,mouse.x,mouse.y,.95f,.9f);
    }
    if(centeredPanelOpen()){
        EndMode2D();BeginMode2D(panelCamera());
        PanelPointer pointer(mouse);
        if(intro.active())drawIntroArrival();
        else if(towerStory.active())drawTowerStoryOverlay();
        // F2 temporarily owns input. Keep the underlying panel and its
        // draft intact for the return, without painting both sets of controls.
        else if(audioOpen)drawAudioPanel();
        else if(stack_picker::active())stack_picker::draw();
        else if(journal_ui::active)journal_ui::draw();
        else{overlay();drawProgression();drawTowerPanel();}
        drawGameMenu();drawDeveloperUi();drawAttributeTooltip();
    }
    if(paused)native_world::finishOpaqueBackground();
    EndMode2D();EndTextureMode();performance.end(RenderStage::Hud,true);
}
// Inspect the exported PNG, including the boundary between two adjacent poses.
// The game draws each actor directly, so a sheet can be clipped even when the
// same pose is complete in the world.
int checkActorSheet(const std::string& path,int width,int height,int footY,std::ostream& log) {
    log<<path<<" cell="<<width<<'x'<<height<<" feet="<<width/2<<','<<footY<<'\n';
    Image sheet=LoadImage(path.c_str());
    if(!sheet.data||sheet.width!=8*width||sheet.height!=8*height||
       sheet.format!=PIXELFORMAT_UNCOMPRESSED_R8G8B8A8){
        log<<"FAIL: missing or invalid RGBA sheet "<<path<<'\n';
        if(sheet.data)UnloadImage(sheet);
        return 64;
    }
    const auto* pixels=static_cast<const Color*>(sheet.data);
    int failed=0;
    for(int dir=0;dir<8;++dir)for(int frame=0;frame<8;++frame){
        bool visible=false,border=false;
        for(int y=0;y<height;++y){
            const auto* row=pixels+(dir*height+y)*sheet.width+frame*width;
            for(int x=0;x<width;++x){
                visible|=row[x].a>=128;
                if(x==0||x==width-1||y==0||y==height-1)border|=row[x].a!=0;
            }
        }
        if(!visible||border){
            ++failed;
            log<<"FAIL: "<<path<<" direction="<<dir<<" frame="<<frame
               <<" visible="<<visible<<" edge="<<border<<'\n';
        }
    }
    UnloadImage(sheet);
    return failed;
}
bool exportVisualQA() {
    fs::create_directories("qa-v02");
    fs::create_directories("assets/generated/v02");
    std::ofstream log("qa-v02/atlas-tests.txt");
    int checks=0,failed=0;
    const char* names[]={"hero","slime","wolf","skeleton","guardian"};
    const char* states[]={"idle","walk","attack"};
    const char* compass[]={"E","SE","S","SW","W","NW","N","NE"};
    renderScale=1;typography.setScale(1);
    for(int actor=0;actor<5;actor++)for(int mode=0;mode<3;mode++){
        // Keep the original in-game scale. The guardian's raised knee and
        // extended fist need a wider, deeper cell in all three clips.
        const bool guardian=actor==4;
        const int frameWidth=guardian?192:actor==0&&mode==2?208:128;
        const int frameHeight=guardian?176:144,footY=guardian?136:125;
        RenderTexture2D atlas=LoadRenderTexture(frameWidth*8,frameHeight*8);
        BeginTextureMode(atlas);ClearBackground(BLANK);
        for(int direction=0;direction<8;direction++)for(int frame=0;frame<8;frame++){
            AnimationState pose;pose.direction=static_cast<Direction>(direction);
            pose.phase=frame/8.f;pose.moving=mode==1;pose.idleTime=frame*.25f;
            float attack=mode==2?std::sin((frame/7.f)*PI):0;
            actor_art::draw(actor,frame*float(frameWidth)+frameWidth*.5f,float(direction*frameHeight+footY),1,pose,attack,true,true,Kind::Sword,false,BLANK,nullptr,-1,actor==0&&mode==2?frame/7.f:-1.f);
        }
        EndTextureMode();
        const auto path=std::string("assets/generated/v02/")+names[actor]+"-"+states[mode]+".png";
        saveTexture(atlas,path);
        UnloadRenderTexture(atlas);
        failed+=checkActorSheet(path,frameWidth,frameHeight,footY,log);
        checks+=64;
    }
    for(int mode=0;mode<3;mode++){
        RenderTexture2D sheet=LoadRenderTexture(1260,870);
        BeginTextureMode(sheet);ClearBackground(Ink);
        txt(mode==0?"OSIEM KIERUNKÓW — BEZCZYNNOŚĆ":mode==1?"OSIEM KIERUNKÓW — CHÓD":"OSIEM KIERUNKÓW — ATAK",30,20,24,Text);
        for(int direction=0;direction<8;direction++)center(compass[direction],direction*140.f+205,67,16,Gold);
        for(int actor=0;actor<5;actor++){
            const char* labels[]={"BOHATER","SZLAM","WILK","SZKIELET","STRAŻNIK"};
            txt(labels[actor],18,actor*148.f+162,14,Gold);
            for(int direction=0;direction<8;direction++){
                float x=direction*140.f+205,y=actor*148.f+220;
                diamond(x,y,52,25,rgb(30,46,44));
                AnimationState pose;pose.direction=static_cast<Direction>(direction);pose.phase=.25f;pose.moving=mode==1;
                actor_art::draw(actor,x,y,1,pose,mode==2?.9f:0,true,true);
            }
        }
        EndTextureMode();saveTexture(sheet,std::string("qa-v02/directions-")+states[mode]+".png");UnloadRenderTexture(sheet);
    }
    mouse={0,0};game=Game{};
    for(float size:{1280.f/1440,1.f,1.2f}){
        prepareCanvas(size);
        std::string suffix=std::to_string(canvas.texture.width)+"x"+std::to_string(canvas.texture.height)+".png";
        welcome=true;renderScene();saveTexture(canvas,"qa-v02/welcome-"+suffix);
        welcome=false;renderScene();saveTexture(canvas,"qa-v02/game-"+suffix);
    }
    log<<"Checks: "<<checks<<"; failures: "<<failed<<std::endl;
    return log.good()&&failed==0;
}
