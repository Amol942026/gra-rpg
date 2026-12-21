#pragma once
template<class Check,class Click,class Key,class Shot,class Start>
void graphicsQualityChecks(const fs::path& output,Check check,Click click,Key key,Shot shot,Start start){
 using graphics::Mode;
 graphics::Controller c;
 auto simulate=[&](int count,double work,double frame){
  for(int n=0;n<count;n++)c.sample(work,frame,1000./60,1.2f);
 };
 simulate(350,25,30);
 check(c.settings.mode==Mode::Ultra&&c.active==Mode::Ultra&&!c.adaptive()&&c.scaleStep==0&&c.percent()==100,"native Ultra stays locked even under load by default");
 c.select({Mode::Auto,true});
 simulate(65,13,16.67);simulate(1,145,150);simulate(60,13,16.67);
 check(c.active==Mode::High&&c.scaleStep==0,"a single long frame does not change automatic quality");
 simulate(400,24,33);
 check(c.active==Mode::Low&&c.percent()==68,"sustained overload scales details and then resolution down");
 simulate(240,5,16.67);
 check(c.active==Mode::Low&&c.percent()==68,"brief headroom cannot bounce between settings");
 simulate(3300,5,16.67);
 check(c.active==Mode::Ultra&&c.percent()==100,"ample headroom restores native resolution and full effects");
 c.select({Mode::Auto,false});simulate(250,22,33);
 check(c.active==Mode::Low&&c.worldWidth(1.2f,c.scaleStep)==0,"automatic details can keep the native resolution locked");
 for(auto mode:{Mode::Low,Mode::Medium,Mode::High,Mode::Ultra}){
  c.select({mode,true});simulate(350,25,30);
  check(c.active==mode&&c.scaleStep==4,"dynamic resolution respects manual details");
  c.select({mode,false});simulate(350,25,30);
  check(c.active==mode&&c.scaleStep==0,"fixed preset and native resolution survive load");
 }
 c.select({Mode::Auto,true});simulate(350,25,30);c.resize(1152);
 check(c.scaleStep==0&&c.worldWidth(.8f,4)==700,"small displays keep a minimum usable world buffer");
 c.select({Mode::Auto,true});simulate(200,24,31);auto rank=c.active;int step=c.scaleStep;
 simulate(350,13,16.67);
 check(rank==c.active&&c.scaleStep==step,"normal workload holds current quality");
 const auto settingsFile=output/"profile"/"graphics.cfg";
 graphicsQuality.select({Mode::Low,true});
 loadGraphicsSettings(settingsFile);
 check(graphicsQuality.active==Mode::Ultra&&!graphicsQuality.adaptive()&&!fs::exists(settingsFile),"first launch uses native Ultra without writing settings");
 fs::create_directories(settingsFile.parent_path());
 saves::atomicWrite(settingsFile,"graphics-v1 9 -3\n");
 loadGraphicsSettings(settingsFile);
 check(graphicsQuality.active==Mode::Ultra&&!graphicsQuality.adaptive(),"invalid preferences restore native Ultra");
 start();prepareCanvas(1);click(2);click(5);
 check(menuPage==MenuPage::Graphics&&menuRowCount()==7&&welcome&&menuSelection==4,"graphics page opens on Ultra by default");
 shot("graphics-default");
 click(0);click(5);
 graphicsQuality.select({});loadGraphicsSettings(settingsFile);
 check(graphicsQuality.settings.mode==Mode::Auto&&graphicsQuality.settings.dynamic&&graphicsQuality.active==Mode::High,"saved automatic settings override the default");
 shot("graphics-auto");
 for(int n=0;n<6;n++)check(!CheckCollisionRecs(menuRowRect(n),menuRowRect(n+1)),"no overlapping graphics controls");
 for(int i=1;i<=4;i++){
  click(i);
  check(int(graphicsQuality.active)==i&&int(graphicsQuality.settings.mode)==i,"mouse selects a preset");
 }
 click(5);shot("graphics-ultra");
 graphicsQuality.select({Mode::Auto,true});loadGraphicsSettings(settingsFile);
 check(graphicsQuality.active==Mode::Ultra&&!graphicsQuality.settings.dynamic,"manual mode survives reloading preferences");
 key(0,false,true,0);check(menuPage==MenuPage::Options&&menuSelection==5,"back returns to the graphics option");
 start();welcome=false;openPauseMenu();click(2);menuSelection=5;key(0,true,false,0);
 check(paused&&menuPage==MenuPage::Graphics&&menuSelection==4,"graphics page via keyboard from pause");
 key(-1,false,false,0);key(0,true,false,0);check(graphicsQuality.active==Mode::High,"keyboard changes the preset");
 graphicsQuality.select({});loadGraphicsSettings(settingsFile);
 check(graphicsQuality.settings.mode==Mode::High&&!graphicsQuality.settings.dynamic,"manual lower quality from pause persists across launches");
 click(5);click(0);shot("graphics-pause");click(6);click(6);
 check(paused&&menuPage==MenuPage::Home&&graphicsQuality.settings.mode==Mode::Auto&&graphicsQuality.settings.dynamic,"options can return to pause without resuming");
 graphicsSettingsFile.clear();
 start();welcome=false;paused=false;mouse={0,0};nativeWorldRendering=false;
 check(forest_water::waterLayersLocation>=0&&desert_art::oasis_water::waterLayersLocation>=0&&
       wind_post::layersUniform>=0&&marsh_art::surfaceDetailLoc>=0&&marsh_art::floorReady,"quality uniforms on all seasonal shaders");
 const struct {WorldLocation realm;V at;const char* name;} scenes[]={
  {WorldLocation::Forest,{23,5},"forest"},{WorldLocation::Desert,DesertOasis+V{0,-4},"desert"},
  {WorldLocation::Volcano,{32,44},"volcano"},{WorldLocation::Swamp,{32.5f,98.5f},"swamp"},
  {WorldLocation::Ridge,ridge::Arrival,"ridge"}
 };
 RenderTimer timer;timer.init();
 auto finish=reinterpret_cast<void(*)()>(glfwGetProcAddress("glFinish"));
 std::ofstream timing(output/"render-ms.tsv");
 timing<<"realm\tpreset\tworld_width\tHUD_width\tvisible_props\tall_props\tcompleted_ms\n";
 std::vector<Color> previousWorld;
 for(auto scene:scenes){
  game.activateField(scene.realm);game.player=scene.at;game.time=2.3f;game.messageTime=0;
  check(game.location==scene.realm&&game.props.size()>10,std::string(scene.name)+" loaded");
  prepareCanvas(1.2f);const auto order=worldDrawOrder();
  size_t included=0;bool complete=true;
  for(size_t i=0;i<game.props.size();++i){
   const auto& p=game.props[i];
   const bool found=std::any_of(order.begin(),order.end(),[&](DrawObject o){return o.type==0&&o.index==int(i);});
   if(found)++included;
   if(propVisible(p,screen(p.pos))&&!found)complete=false;
  }
  check(complete&&included<game.props.size(),"all on-screen foliage survives culling and distant props are skipped");
  for(int i=4;i>=1;i--){
   graphicsQuality.select({Mode(i),true});
   std::vector<Color> hud;
   for(int stepIndex:{0,3}){
    graphicsQuality.scaleStep=stepIndex;
    renderScene();finish();
    const auto started=GetTime();timer.begin();renderScene();timer.end();finish();
    const double ms=(GetTime()-started)*1000;
    const auto& target=stepIndex?worldCanvas:canvas;
    timing<<scene.name<<'\t'<<i<<'\t'<<(stepIndex?target.texture.width:1260)<<'\t'<<canvas.texture.width<<'\t'<<included<<'\t'<<game.props.size()<<'\t'<<ms<<'\n';
    check(!stepIndex||(worldCanvas.texture.width==945&&worldCanvas.texture.height==810),"world buffer keeps 7:6 aspect and selected resolution");
    check(renderScale==1.2f&&canvas.texture.width==1728&&canvas.texture.height==1080&&!native_world::drawingWorld,"full-size UI and render state restored");
    check(world_shadows::ready&&world_shadows::visibleCasters>0,"visible shadow pass");
    Image pixels=LoadImageFromTexture(canvas.texture);Color* colors=LoadImageColors(pixels);
    std::vector<Color> now,world;int visible=0;
    for(int y=0;y<pixels.height;y++){
     auto row=colors+y*pixels.width;now.insert(now.end(),row+1260,row+pixels.width);
     for(int x=0;x<1260;x+=16)if(row[x].r>35||row[x].g>48||row[x].b>52)++visible;
     if(y>=160&&y<900&&y%16==0)for(int x=80;x<1180;x+=16)world.push_back(row[x]);
    }
    check(visible>1200,"world is present in the composite");
    // A lost context can return the last valid texture on every read.
    // Adjacent captures always switch between native and 75% resolution.
    if(!previousWorld.empty()){
     size_t changed=0;
     for(size_t k=0;k<std::min(world.size(),previousWorld.size());++k){
      Color a=world[k],b=previousWorld[k];
      changed+=a.r!=b.r||a.g!=b.g||a.b!=b.b;
     }
     check(world.size()==previousWorld.size()&&changed>world.size()/100,
           std::string(scene.name)+" world refreshed after changing the render scale, preset "+std::to_string(i));
    }
    previousWorld=std::move(world);
    if(!stepIndex)hud=std::move(now);
    else check(hud.size()==now.size()&&!std::memcmp(hud.data(),now.data(),hud.size()*sizeof(Color)),std::string(scene.name)+" identical native HUD at 75% world scale, preset "+std::to_string(i));
    if((i==1&&stepIndex)||(i==4&&!stepIndex)){
     ImageFlipVertical(&pixels);
     check(ExportImage(pixels,(output/(std::string(scene.name)+(i==1?"-low.png":"-ultra.png"))).string().c_str()),"export graphics test");
    }
    UnloadImageColors(colors);UnloadImage(pixels);
   }
  }
  for(float size:{.8f,1.f,1.5f}){
   prepareCanvas(size);graphicsQuality.scaleStep=4;renderScene();
   check(renderScale==size&&worldCanvas.texture.width*6==worldCanvas.texture.height*7&&worldCanvas.texture.width>=700,"world buffer resized without resizing the HUD");
  }
 }
 check(!timer.queries[0]||timer.latestMs>0,"asynchronous GPU timer returns a duration on supported drivers");
 game=Game{};game.enemies.clear();game.props.clear();game.player={15,15};game.messageTime=0;
 game.props.push_back({{14,16},0,1});
 for(int i=1;i<=4;i++){
  graphicsQuality.select({Mode(i),true});
  graphicsQuality.scaleStep=3;
  const auto& tree=game.props.front();
  check(treeShift(tree,208,2)==0,"wind at every detail level leaves the base of a tree grounded");
  prepareCanvas(1.2f);
  const auto foot=screen(tree.pos);mouse={foot.x,foot.y-100};
  renderScene();
  check(hovered.kind==HoverKind::Prop&&hovered.index==0&&lastWorldScale==.9f,"scaled canopy keeps pointer hit at all detail levels");
  const auto uiScale=renderScale;renderScale=lastWorldScale;
  const auto hit=pickWorld(mouse);renderScale=uiScale;
  check(hit.kind==hovered.kind&&hit.index==hovered.index,"click resolves to the same scaled object as hover");
 }
 timer.unload();
 check(IsWindowHidden()&&!audioSystem.available,"quality checks use hidden graphics and no sound");
 graphicsQuality.select({});start();prepareCanvas(1);
}
