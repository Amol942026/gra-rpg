#pragma once
#include <chrono>
bool runMapLabelsQA(){
 fs::create_directories("qa-v44");std::ofstream report("qa-v44/labels-tests.txt");int checks=0,failures=0;
 const fs::path output=fs::path("qa-v44")/("capture-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 fs::create_directories(output);report<<"Capture directory: "<<output.generic_string()<<'\n';
 auto check=[&](bool ok,const std::string& label){checks++;failures+=!ok;report<<(ok?"PASS: ":"FAIL: ")<<label<<'\n';report.flush();};
 auto reset=[](){game=Game{};intro={};towerStory={};clearStoryMenus();developerActive=developerMenuOpen=false;welcome=help=paused=audioOpen=false;dragging={};mouse={0,0};hovered={};game.enterMageTower();game.player={12,14};game.dawnQuest=DawnQuest::AtTower;game.messageTime=0;game.effects.clear();};
 auto read=[](RenderTexture2D target){Image im=LoadImageFromTexture(target.texture);ImageFlipVertical(&im);return im;};
 auto labels=[](){std::vector<MapNameplate> result;forEachMapNameplate([&](const MapNameplate& label){result.push_back(label);});return result;};
 auto crop=[&](Image image,const MapNameplate& label){Rectangle b=mapNameplateBounds(label);return ImageFromImage(image,{std::round(b.x*renderScale),std::round(b.y*renderScale),std::round(b.width*renderScale),std::round(b.height*renderScale)});};
 check(!audioSystem.available,"map-label diagnostics never open the audio device");
 reset();
 const auto markers=LoadRenderTexture(180,156);
 const Rectangle map{0,0,180,156};
 const float oldScale=renderScale;
 prepareCanvas(1.f);
 check(ornament_art::badges[0].normal.id&&ornament_art::badges[1].normal.id&&ornament_art::badges[2].normal.id,
       "load the level, gold and armour icons");
 for(auto realm:{WorldLocation::Forest,WorldLocation::Desert,WorldLocation::Volcano,WorldLocation::Swamp,WorldLocation::Ridge}){
  game.activateField(realm);
  if(game.inDesert()||game.inVolcano()){
   const auto& throne=fieldRegion(realm,game.inDesert()?DesertBossHome:VolcanoBossHome);
   const auto& entrance=fieldRegion(realm,game.inDesert()?DesertArrival:VolcanoArrival);
   std::string objective=journal_ui::chapters[game.inDesert()?1:2].objective;
   // Directions are relative to the portal. On the enlarged map both
   // encounters are west of centre, far from the old compass quadrants.
   check(std::string(dawnQuestHint(game)).find(game.inDesert()?"Tron Żywej Wydmy":"Tronu Serca Kaldery")!=std::string::npos&&
         std::string(throne.id)==(game.inDesert()?"desert-boss":"volcano-boss")&&
         objective.find(game.inDesert()?"Od Bramy Piasków":"Od Bramy Popiołu")!=std::string::npos&&
         std::string(entrance.id)==(game.inDesert()?"desert":"volcano"),"journal directions match the entry and boss markers: "+std::string(throne.name));
  }
  game.player=game.inRidge()?ridge::Roost:V{72,72};
  // Test a plain red disc. Bosses have an extra gold diamond underneath.
  const auto ordinary=std::find_if(game.enemies.begin(),game.enemies.end(),[](const auto& e){return !enemyBoss(e.type);});
  check(ordinary!=game.enemies.end(),"an ordinary monster is available for the marker check");
  if(ordinary==game.enemies.end())continue;
  game.enemies={game.makeEnemy(1220,ordinary->type,game.player)};
  auto& e=game.enemies.front();
  auto at=[&](V position,bool visible){
   e.pos=position;
   BeginTextureMode(markers);ClearBackground(BLACK);drawEnemyMarkers(map);EndTextureMode();
   auto image=read(markers);
   const auto center=fieldMinimapPoint(map,position);
   // Coverage on black is proportional to the red channel. Counting
   // opaque pixels alone biases the centroid at fractional coordinates.
   float sx=0,sy=0,red=0;
   for(int y=0;y<image.height;++y)for(int x=0;x<image.width;++x){
    auto c=GetImageColor(image,x,y);
    if(c.r>0&&c.g<70&&c.b<70){
     const float coverage=c.r/255.f;
     red+=coverage;sx+=(x+.5f)*coverage;sy+=(y+.5f)*coverage;
    }
   }
   UnloadImage(image);
   return !visible?red==0:red>5&&red<7.5f&&std::hypot(sx/red-center.x,sy/red-center.y)<.26f;
  };
  check(at(game.player+V{4,-2},true)&&at(game.player+V{-5,3},true),
        "small red marker follows both axes of field "+std::to_string(int(realm)));
  check(at(game.player+V{19,-19},false),"offscreen enemy has no marker");
  e.alive=false;
  check(at(game.player+V{1,1},false),"corpse has no red marker");
 }
 UnloadRenderTexture(markers);
 reset();game.activateField(WorldLocation::Forest);
 game.player=game.enemies.front().pos+V{3,-3};prepareLiveWorld();renderScene();
 auto profile=read(canvas);
 ImageCrop(&profile,{minimapRect().x-6,0,float(W)-minimapRect().x+6,203});
 check(ExportImage(profile,(output/"minimapa-i-hud.png").string().c_str()),"export minimap alongside native HUD emblems");
 UnloadImage(profile);
 prepareCanvas(oldScale);
 reset();
 for(int floor=0;floor<TowerFloorCount;floor++){
  game.towerFloor=floor;auto names=labels();
  int stairs=0,merchants=0,mages=0,guests=0;for(const auto& label:names){guests+=label.name=="SAMIR";stairs+=label.name.find("SCHODY")==0;merchants+=label.name=="MIRON";mages+=label.name=="ELDRIN";}
  check(stairs==0&&merchants==(floor==MerchantFloor)&&mages==(floor==0)&&guests==(floor==0),"only NPCs get labels on floor "+std::to_string(floor+1));
 }
 // Check the actual key target where the cauldron and Miron are both in range.
 auto hint=[&](const char* name){
  for(const auto& label:labels())if(label.name==name)return label.hint;
  return std::string{};
 };
 reset();
 int shared=0,stairPairs=0,hintErrors=0;
 for(int floor=0;floor<TowerFloorCount;floor++){
  game.towerFloor=floor;
  const auto& room=towerFurnishings(floor);
  for(int x=-26;x<=26;x++)for(int y=-26;y<=26;y++){
   game.player=TowerCenter+V{x*.25f,y*.25f};
   if(!game.walkable(game.player))continue;
   const auto chosen=nearestTowerTarget();
   auto verify=[&](HoverKind kind,int index){
    WorldHover hit;hit.kind=kind;hit.index=index;
    const auto text=inspectWorld(hit).secondary;
    const bool key=chosen.kind==kind&&chosen.index==index;
    if(!key){shared++;if(kind==HoverKind::TowerStair)stairPairs++;}
    if((text.find("E /")!=std::string::npos)!=key||text.find("PPM")==std::string::npos)hintErrors++;
   };
   for(int dir:{-1,1})if(game.stairReachable(dir))verify(HoverKind::TowerStair,dir);
   for(int i=0;i<int(room.size());i++)if(game.towerObjectReachable(i))verify(HoverKind::TowerObject,i);
  }
 }
 check(shared>0&&stairPairs>0&&hintErrors==0,"only the nearest reachable tower object or stair offers the E key");
 reset();game.towerFloor=MerchantFloor;game.player={11,10.7f};
 check(game.walkable(game.player)&&game.merchantReachable()&&hint("MIRON")=="PPM · HANDEL"&&
       nearestTowerInteraction()&&towerPanelOpen&&towerPanelObject==0,
       "E opens the nearer cauldron and Miron advertises only the mouse");
 reset();game.towerFloor=MerchantFloor;game.player=MerchantPosition+V{-1,0};
 check(hint("MIRON")=="E / PPM · HANDEL"&&nearestTowerInteraction()&&towerPanelOpen&&
       towerPanelObject>=0&&towerFurnishings(MerchantFloor)[towerPanelObject].type==MerchantObjectType,
       "Miron offers E again when he is the nearest target");
 reset();game.activateField(WorldLocation::Ridge);
 game.player=ridge::Portal+V{2.85f,0};
 check(game.walkable(game.player)&&hint("BRAMA POWROTNA").empty()&&!game.useRidgePortal(),
       "the return portal has no key hint just outside its reach");
 game.player=ridge::Portal+V{2.75f,0};
 check(game.walkable(game.player)&&!hint("BRAMA POWROTNA").empty()&&game.useRidgePortal(),
       "the key hint inside the portal range leads to the tower");
 reset();game.activateField(WorldLocation::Ridge);
 game.ridgeLight.steps=game.ridgeLight.gate=true;game.level=20;game.collectedFragments=4;
 game.player=ridge::Roost;
 auto owl=std::find_if(game.enemies.begin(),game.enemies.end(),[](const Enemy& e){return e.type==CopperOwl;});
 check(owl!=game.enemies.end(),"the ridge contains the guardian");
 if(owl!=game.enemies.end()){
  owl->owlFlight=ridge::Flight::Above;owl->owlClock=.3f;
  game.hit(*owl,10000,DamageType::Physical,false,{0,-1},HitSource::BowArrow,Kind::Arrow);
  game.advanceEnemyDeaths(.04f);
  check(owl->dying()&&hint("ODŁAMEK SERCA ŚWITU").empty()&&!game.pickRidgeShard(),
        "the shard cannot be collected while the owl is falling");
  game.settleEnemyDeaths();
  game.player=ridge::Roost+V{2.525f,0};
  check(game.walkable(game.player)&&hint("ODŁAMEK SERCA ŚWITU").empty()&&!game.pickRidgeShard(),
        "the shard has no key hint beyond corpse reach");
  game.player=ridge::Roost+V{2.5f,0};
  check(game.walkable(game.player)&&!hint("ODŁAMEK SERCA ŚWITU").empty()&&game.pickRidgeShard()&&
        hint("ODŁAMEK SERCA ŚWITU").empty(),"the shard prompt works at exact reach and disappears on pickup");
 }
 reset();game.activateField(WorldLocation::Ridge);
 for(int i=0;i<3;i++){
  const auto prop=std::find_if(game.props.begin(),game.props.end(),[&](const Prop& p){return p.type==RidgeMirror&&distance(p.pos,ridge::Mirrors[i])<.01f;});
  WorldHover hit;hit.kind=HoverKind::Prop;hit.index=int(prop-game.props.begin());
  game.player=ridge::Mirrors[i]+V{2,0};
  auto description=inspectWorld(hit).secondary;
  check(!description.empty()&&(description.find("Shift+E")!=std::string::npos)==(i>0),
        "only a mirror with two directions advertises Shift+E");
 }
 for(bool vaultFirst:{false,true}){
  game.ridgeLight={};game.ridgeMelt={};
  for(int barrier:{0,vaultFirst?2:1,vaultFirst?1:2}){
   const int mirror=barrier==0?0:1;
   game.player=ridge::Mirrors[mirror]+V{2,0};
   const auto prop=std::find_if(game.props.begin(),game.props.end(),[&](const Prop& p){
    return p.type==RidgeMirror&&distance(p.pos,ridge::Mirrors[mirror])<.01f;
   });
   WorldHover hit;hit.kind=HoverKind::Prop;hit.index=int(prop-game.props.begin());
   check(game.useRidgeMirror(mirror,barrier==2),"begin melting the selected seal");
   game.advanceSolarIce(ridge::MeltDuration*.5f);
   const auto notice=hint("ZWIERCIADŁO");
   check(game.thawingBarrier(mirror)==barrier&&notice.find("topnieje")!=std::string::npos&&
         prop!=game.props.end()&&inspectWorld(hit).secondary==notice&&textWidth(notice,15)<=InspectionWidth,
         "the mirror label and inspection describe the thaw instead of a blocked action");
   if(!game.ridgeLight.gate)check(dawnQuestHint(game)==notice,"journal stops requesting a busy mirror");
   const auto left=game.ridgeMelt;
   check(game.useRidgeMirror(mirror,barrier!=2)&&left==game.ridgeMelt,"repeat or opposite input cannot restart a thaw");
   game.advanceSolarIce(ridge::MeltDuration*.5f);
   const auto after=hint("ZWIERCIADŁO");
   check(game.thawingBarrier(mirror)<0&&after!=notice&&prop!=game.props.end()&&inspectWorld(hit).secondary==after&&
         textWidth(after,15)<=InspectionWidth,"the same label and card change as soon as the ice is gone");
   if(mirror==0||game.ridgeLight.gate==game.ridgeLight.vault)
    check(after.find("E ·")==std::string::npos,"cleared targets have no redundant action hint");
   else check((after.find("Shift+E")!=std::string::npos)==game.ridgeLight.gate,"only the unopened path is offered");
  }
 }
 game.player=ridge::Mirrors[0]+V{2,0};
 check(!hint("ZWIERCIADŁO").empty()&&game.startRoll({0,-1})&&hint("ZWIERCIADŁO").empty()&&
       !interactInReach(false),"a roll suspends both the mirror shortcut and its hint");
 reset();
 int motionSamples=0;
 for(float requestedScale:{.8f,1.f,1.2f,1.5f}){
  prepareCanvas(requestedScale);size_t atlases=typography.atlasCount();
  RenderTexture2D overlay=LoadRenderTexture(canvas.texture.width,canvas.texture.height);
  for(int floor:{0,MerchantFloor}){
   reset();game.towerFloor=floor;std::vector<Image> reference;
   for(int frame=0;frame<16;frame++){
    // Exercise fractional camera phases in both axes, including offsets much
    // smaller than one final pixel. Whole-pixel translation is allowed;
    // glyph coverage and padding must remain byte-for-byte identical.
    game.player=V{12,14}+V{frame*.0037f,frame*.0059f};hovered={};
    BeginTextureMode(overlay);ClearBackground(BLANK);BeginMode2D({{0,0},{0,0},0,renderScale});drawWorldLabels();EndMode2D();EndTextureMode();
    Image image=read(overlay);auto names=labels();
    for(size_t i=0;i<names.size();i++){
     Image sample=crop(image,names[i]);Color* current=LoadImageColors(sample);
     int visible=0;for(int p=0;p<sample.width*sample.height;p++)visible+=current[p].a>180&&current[p].r>100;
     check(visible>20,"native glyph interiors remain visible: "+names[i].name);
     check(current[0].a==0&&current[sample.width-1].a==0&&current[sample.width*sample.height-1].a==0,
           "NPC text has transparent corners and no panel: "+names[i].name);
     if(frame==0)reference.push_back(ImageCopy(sample));
     else{
      Color* initial=LoadImageColors(reference[i]);int different=0;
      bool sameSize=sample.width==reference[i].width&&sample.height==reference[i].height;
      if(sameSize)for(int p=0;p<sample.width*sample.height;p++)different+=current[p].r!=initial[p].r||current[p].g!=initial[p].g||current[p].b!=initial[p].b||current[p].a!=initial[p].a;
      check(sameSize&&different==0,"subpixel camera motion preserves exact glyph pixels: "+names[i].name);
      if(different)report<<"  scale="<<renderScale<<" frame="<<frame<<" changed="<<different<<'\n';
      UnloadImageColors(initial);
     }
     UnloadImageColors(current);UnloadImage(sample);
    }
    if(frame==0){
     for(const auto& label:names){
      const bool merchant=label.name=="MIRON";
      const auto box=mapNameplateBounds(label);
      const bool samir=label.name=="SAMIR";
      const auto foot=screen(samir?CharmerPosition:merchant?MerchantPosition:MagePosition);
      int inkBottom=-1,nameBottom=-1,hintTop=image.height;
      const int top=std::lround(box.y*renderScale),bottom=std::lround((box.y+box.height)*renderScale);
      for(int y=top;y<bottom;++y)for(int x=std::lround(box.x*renderScale);x<std::lround((box.x+box.width)*renderScale);++x){
       const Color ink=static_cast<const Color*>(image.data)[y*image.width+x];
       if(ink.a>=80)inkBottom=std::max(inkBottom,y);
       if(ColorIsEqual(ink,label.color))nameBottom=std::max(nameBottom,y);
       if(ColorIsEqual(ink,label.hintColor))hintTop=std::min(hintTop,y);
      }
      const float lineGap=(hintTop-nameBottom-1)/renderScale;
      report<<label.name<<" space between name and role at scale "<<renderScale<<": "<<lineGap<<" design pixels\n";
      check(nameBottom>=top&&hintTop<bottom&&lineGap>=2&&lineGap<=12,
            "the name sits immediately above its separate role or interaction prompt: "+label.name);
      int crown=overlay.texture.height;
      for(float phase:{0.f,.115f,.263f,.457f,.482f,.628f,.852f}){
       const float t=phase*(merchant?miron_idle::Period:tower_idle_data::HallEldrin.period);
       BeginTextureMode(overlay);ClearBackground(BLANK);BeginMode2D({{0,0},{0,0},0,renderScale});
       if(merchant)tower_furniture::drawSprite(tower_furniture::MerchantSprite,foot,tower_furniture::MerchantScale,WHITE,false,t);
       else if(samir)charmer_art::draw(foot,t);
       else eldrin_art::draw(foot,eldrin_art::WorldSize,t,0,false);
       EndMode2D();EndTextureMode();
       Image posed=read(overlay);
       // Restrict Eldrin's head measurement to the hood; his staff stands beside him.
       for(int y=std::max(0,int((foot.y-160)*renderScale));y<std::min(crown,int((foot.y-65)*renderScale));++y)
        for(int x=int((foot.x-(merchant?22:10))*renderScale);x<int((foot.x+23)*renderScale);++x)
         if(static_cast<const Color*>(posed.data)[y*posed.width+x].a>=100){crown=y;break;}
       UnloadImage(posed);
      }
      const float gap=(crown-inkBottom-1)/renderScale;
      report<<label.name<<" ink-to-head clearance at scale "<<renderScale<<": "<<gap<<" design pixels\n";
      check(inkBottom>=top&&crown<overlay.texture.height&&gap>=3.f&&gap<=27.f,
            "both lines sit close above the moving head: "+label.name);
     }
     renderScene();Image scene=read(canvas);Color* expected=LoadImageColors(image);Color* actual=LoadImageColors(scene);
     int nameInk=0,hintInk=0,mismatch=0,outside=0;
     for(int y=0;y<image.height;y++)for(int x=0;x<image.width;x++){
      const Color a=expected[y*image.width+x],b=actual[y*image.width+x];
      if(x>=int(std::round(WorldW*renderScale)))outside+=a.a!=0;
      if(a.a==255){
       for(const auto& label:names){
        nameInk+=ColorIsEqual(a,label.color);hintInk+=ColorIsEqual(a,label.hintColor);
       }
       mismatch+=!ColorIsEqual(a,b);
      }
     }
     report<<"Opaque name and hint pixels at scale "<<renderScale<<": "<<nameInk<<", "<<hintInk<<"; mismatches: "<<mismatch<<'\n';
     check(nameInk>=5&&hintInk>=5&&mismatch==0,"actual scene draws both label lines after the world resolve at native scale");
     check(outside==0,"map labels cannot overlap the right-hand HUD");
     std::string path=(output/("floor-"+std::to_string(floor+1)+"-"+std::to_string(int(std::round(renderScale*100)))+".png")).string();
     check(ExportImage(scene,path.c_str()),"export native-resolution label reference");
     UnloadImageColors(expected);UnloadImageColors(actual);UnloadImage(scene);
    }
    UnloadImage(image);motionSamples++;
   }
   for(auto& image:reference)UnloadImage(image);
  }
  check(typography.atlasCount()==atlases,"movement loads no new font atlases");
  UnloadRenderTexture(overlay);
 }
 reset();game.towerFloor=MerchantFloor;game.player=MerchantPosition+V{-1,0};refreshDisplayLayout();
 auto names=labels();bool merchant=false;
 for(const auto& label:names)if(label.name=="MIRON")merchant=label.bold&&!label.title&&label.size==20&&label.hint=="E / PPM · HANDEL";
 check(merchant,"reachable Miron uses real Lato Bold at size 20 and retains the trade prompt");
 renderScene();saveTexture(canvas,(output/"merchant-near-native.png").string());
 // Present an actual frame as well as FBO readbacks, respecting the existing
 // high-DPI viewport and V-sync path. Never change the saved audio preferences.
 BeginDrawing();presentCanvas();
 Image displayed=presentedImage();check(displayed.width==GetRenderWidth()&&displayed.height==GetRenderHeight(),"final presentation uses the current framebuffer resolution");
 Image source=read(canvas);Color* expected=LoadImageColors(source);Color* actual=LoadImageColors(displayed);int different=0,nonblack=0;
 for(int y=0;y<source.height;y++)for(int x=0;x<source.width;x++){
  Color a=expected[y*source.width+x],b=actual[(y+int(presentationViewport.y))*displayed.width+x+int(presentationViewport.x)];
  // The presentation pass copies the already-composited canvas RGB one-to-one.
  different+=std::abs(int(a.r)-b.r)>1||std::abs(int(a.g)-b.g)>1||std::abs(int(a.b)-b.b)>1;
  nonblack+=int(b.r)+b.g+b.b>10;
 }
 check(different==0&&nonblack>source.width*source.height*.9,"final presented scene matches native label pixels without extra scaling or cropping");
 check(ExportImage(displayed,(output/"merchant-display.png").string().c_str()),"export final displayed frame");
 UnloadImageColors(expected);UnloadImageColors(actual);UnloadImage(source);UnloadImage(displayed);EndDrawing();finishFramePacing();
 reset();report<<"Camera samples: "<<motionSamples<<"\nChecks: "<<checks<<"; failures: "<<failures<<'\n';
 std::printf("Map labels: %d/%d checks passed\n",checks-failures,checks);return failures==0;
}
