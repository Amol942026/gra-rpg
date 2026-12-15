#pragma once
// Capture native gameplay frames in the same process as the inspection suite.
bool runShrineQA(const fs::path& output){
 fs::create_directories(output);
 std::ofstream log(output/"shrine-tests.txt");
 int checks=0,failures=0;
 auto check=[&](bool ok,const char* label){
  checks++;failures+=!ok;log<<(ok?"PASS: ":"FAIL: ")<<label<<'\n';log.flush();
 };
 constexpr int Width=144,Height=184;
 Image sheets[Game::ShrineCount]{};
 for(auto& sheet:sheets)sheet=GenImageColor(Width*FieldRealms.size(),Height,BLACK);
 constexpr const char* shots[Game::ShrineCount]={"dar-wichru.png","dar-furii.png","dar-ochrony.png"};
 int frames=0;
 double seconds=0;
 auto capture=[&]{
  const auto start=GetTime();
  renderScene();
  auto frame=LoadImageFromTexture(canvas.texture);
  seconds+=GetTime()-start;
  frames++;
  ImageFlipVertical(&frame);
  return frame;
 };
 prepareCanvas(1);
 check(shrine_art::atlas.id&&shrine_art::outline.id,"art and hover outlines loaded");
 for(auto realm:FieldRealms){
  const int index=regionIndex(realm);
  log<<"Field "<<index<<'\n';
  game=Game(19334);game.activateField(realm);intro={};towerStory={};clearStoryMenus();clearTransientUi();
  welcome=paused=developerActive=developerMenuOpen=false;mouse={};game.messageTime=0;
  for(int k=0;k<Game::ShrineCount;k++){
   const auto* s=game.shrine(k);
   const auto& desc=Game::ShrineTypes[k];
   check(s&&!s->spent,"new shrine");
   if(!s)continue;
   game.player=s->pos+V{1.45f,-1.45f};
   check(game.walkable(game.player)&&game.nearbyShrine()==k,"clear space beside the shrine");
   const auto marker=fieldMinimapPoint(minimapRect(),s->pos);
   const auto* site=hoveredFieldSite(realm,marker);
   check(site&&std::string(site->id)==desc.id,"hover identifies minimap shortcut");
   auto frame=capture();
   const auto p=screen(s->pos);
   const Rectangle clip={std::round(p.x)-Width/2,std::round(p.y)-150,Width,Height};
   const Rectangle tile={float(index*Width),0,Width,Height};
   ImageDraw(&sheets[k],frame,clip,tile,WHITE);
   UnloadImage(frame);
   mouse={p.x,p.y-60};
   auto hit=pickWorld(mouse);
   check(hit.kind==HoverKind::Shrine&&hit.index==k&&inspectWorld(hit).detail.find("30%")!=std::string::npos,"emblem is selectable and explains the effect");
   check(!shrine_art::contains(k,p,{p.x-48,p.y-137}),"transparent margin does not catch clicks");
   const bool used=(index+k)%2?rightClickWorldOrInventory():clickWorldOrInventory();
   check(used&&s->spent&&game.shrineSeconds(k)==60,"activate through world click");
   const auto* left=hoveredFieldSite(realm,marker);
   check(!left||std::string(left->id)!=desc.id,"no used shrine on the minimap");
   check(!rightClickWorldOrInventory()&&game.shrineSeconds(k)==60,"repeat activation rejected");
   mouse={};hovered={};game.messageTime=0;
   auto spent=capture();
   if(!index)check(ExportImage(spent,(output/shots[k]).string().c_str()),"export spent state and HUD");
   UnloadImage(spent);
   if(k==Game::AttackGift){
    check(game.attackSeconds==60&&game.speedSeconds==60&&shrine_art::overTimer({60,140}),"both gifts have live HUD rows");
    check(game.displayedAttack()==int(std::lround(1.3f*game.damage())),"equipped sword attack is boosted in HUD");
   }
   if(k==Game::DefenseGift){
    check(game.defenseSeconds==60&&game.attackSeconds==60&&game.speedSeconds==60&&shrine_art::overTimer({60,175}),"all three gifts have live HUD rows");
    check(statValueText(game.defense())=="3,9"&&statValueText(attributeValue(int(Attribute::Defense),5))=="10,4","armor HUD and point preview preserve fractional defense");
    check(!shrine_art::overTimer({60,206}),"no extra row blocks world interaction");
   }
   if(!index&&k==Game::DefenseGift){
    game.player=s->pos-V{1.15f,1.15f};
    auto behind=capture();
    check(ExportImage(behind,(output/"za-kapliczka.png").string().c_str()),"export hero behind shrine");
    UnloadImage(behind);
   }
  }
 }
 check(ExportImage(sheets[Game::SpeedGift],(output/"kapliczki.png").string().c_str()),"export speed shrines");
 check(ExportImage(sheets[Game::AttackGift],(output/"kapliczki-ataku.png").string().c_str()),"export attack shrines");
 check(ExportImage(sheets[Game::DefenseGift],(output/"kapliczki-obrony.png").string().c_str()),"export defense shrines");
 for(auto& sheet:sheets)UnloadImage(sheet);
 log<<"Render + readback ("<<frames<<" frames): "<<seconds<<" s\nChecks: "<<checks<<"; failures: "<<failures<<'\n';
 return !failures;
}
