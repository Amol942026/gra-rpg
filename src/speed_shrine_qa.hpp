#pragma once
#include "ground_support_qa.hpp"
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
 check(treasure_art::hinges.id&&treasure_art::hingeOutline.id,"loaded the lid strip and its hover outlines");
 const auto strip=output/"frames";
 fs::create_directories(strip);
 auto sample=[&](Rectangle clip,Image& sheet,int column,int row,const char* sequence,int n){
  auto frame=capture();
  if(column>=0)ImageDraw(&sheet,frame,clip,{column*clip.width,row*clip.height,clip.width,clip.height},WHITE);
  if(sequence){
   auto part=ImageFromImage(frame,clip);
   if(!ExportImage(part,(strip/TextFormat("%s-%03d.png",sequence,n)).string().c_str()))check(false,"export sequence");
   UnloadImage(part);
  }
  UnloadImage(frame);
 };
 Image chests=GenImageColor(6*128,TreasureCount*120,BLACK);
 Image gifts=GenImageColor(5*180,Game::ShrineCount*208,BLACK);
 for(auto realm:FieldRealms){
  const int index=regionIndex(realm);
  log<<"Field "<<index<<'\n';
  game=Game(19334);game.activateField(realm);intro={};towerStory={};clearStoryMenus();clearTransientUi();
  welcome=paused=developerActive=developerMenuOpen=false;mouse={};game.messageTime=0;
  game.enemies.clear();
  bool first=true;
  for(auto& c:game.chests)if(c.location==realm){
   log<<"Chest "<<c.id<<'\n';
   game.closeCorpse();game.sounds.clear();
   for(V offset:{V{1.4f,-1.4f},V{-1.4f,1.4f},V{1.6f,0},V{-1.6f,0}}){
    if(game.walkable(c.pos+offset)){game.player=c.pos+offset;break;}
   }
   const auto at=screen(c.pos);
   const Rectangle clip={std::round(at.x)-64,std::round(at.y)-82,128,120};
   mouse={at.x,at.y-15};
   const auto hit=pickWorld(mouse);
   check(hit.kind==HoverKind::Chest&&hit.index==c.id,"closed chest can be selected in the world");
   const bool opened=c.id%3==0?clickWorldOrInventory():c.id%3==1?rightClickWorldOrInventory():game.openNearestChest();
   check(opened&&game.openedChest==c.id&&c.lidTimeLeft==ChestOpenTime,"open from world or keyboard");
   check(game.sounds.size()==1&&game.sounds[0].cue==Cue::ChestOpen&&
       distance(c.pos,{game.sounds[0].x,game.sounds[0].y})<.001f,"one hinge event at the chest");
   mouse={};game.messageTime=0;
   int column=0;
   const int keys[]={0,14,21,28,38,49};
   const std::string name="chest"+std::to_string(index);
   for(int f=0;f<=49;f++){
    if(f)game.update(1.f/60,{},false);
    if(f>=7&&f<=46&&treasure_art::lidFrame(c)!=f-7)check(false,"hinge skipped a pose");
    const bool key=column<6&&f==keys[column];
    if(first||key)sample(clip,chests,key?column++:-1,c.id,first?name.c_str():nullptr,f);
   }
   check(column==6&&c.lidTimeLeft==0&&treasure_art::frame(c)==1&&treasure_art::contains(c,at,{at.x,at.y-15}),
         "lid reaches its stop and open chest has a selectable body");
   first=false;
  }
  game.closeCorpse();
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
   // Sample only the transient animation clock. Keep all three HUD checks at t=0.
   auto& remaining=game.shrines[k][index].pulseLeft;
   check(remaining==Game::ShrinePulseDuration,"shrine burst started");
   const Rectangle area={std::round(p.x)-90,std::round(p.y)-169,180,208};
   const int moments[]={0,10,24,44,74};
   int column=0;
   for(int f=0;f<90;f+=2){
    remaining=Game::ShrinePulseDuration-f/60.f;
    const bool key=column<5&&f==moments[column];
    if(!index)sample(area,gifts,key?column++:-1,k,desc.id,f/2);
    else if(f==24){
     auto shot=capture();
     check(ExportImage(shot,(output/(std::string(desc.id)+"-"+std::to_string(index)+".png")).string().c_str()),"export field blessing");
     UnloadImage(shot);
    }
   }
   remaining=0;
   auto spent=capture();
   if(!index)check(ExportImage(spent,(output/shots[k]).string().c_str()),"export spent state and HUD");
   UnloadImage(spent);
   if(k==Game::AttackGift){
    check(game.attackSeconds==60&&game.speedSeconds==60&&shrine_art::overTimer({60,shrine_art::timerArea(1).y+14}),"both gifts have live HUD rows");
    check(game.displayedAttack()==int(std::lround(1.3f*game.damage())),"equipped sword attack is boosted in HUD");
   }
   if(k==Game::DefenseGift){
    check(game.defenseSeconds==60&&game.attackSeconds==60&&game.speedSeconds==60&&shrine_art::overTimer({60,shrine_art::timerArea(2).y+14}),"all three gifts have live HUD rows");
    check(statValueText(game.defense())=="3,9"&&statValueText(attributeValue(int(Attribute::Defense),5))=="10,4","armor HUD and point preview preserve fractional defense");
    check(!shrine_art::overTimer({60,shrine_art::timerArea(3).y+14}),"no extra row blocks world interaction");
   }
   if(!index&&k==Game::DefenseGift){
    game.player=s->pos-V{1.15f,1.15f};
    auto behind=capture();
    check(ExportImage(behind,(output/"za-kapliczka.png").string().c_str()),"export hero behind shrine");
    UnloadImage(behind);
   }
  }
 }
 reviewFoundations(output,log,check,capture);
 check(ExportImage(chests,(output/"skrzynie.png").string().c_str()),"export all lids");
 check(ExportImage(gifts,(output/"dary.png").string().c_str()),"export blessing stages");
 UnloadImage(chests);UnloadImage(gifts);
 check(ExportImage(sheets[Game::SpeedGift],(output/"kapliczki.png").string().c_str()),"export speed shrines");
 check(ExportImage(sheets[Game::AttackGift],(output/"kapliczki-ataku.png").string().c_str()),"export attack shrines");
 check(ExportImage(sheets[Game::DefenseGift],(output/"kapliczki-obrony.png").string().c_str()),"export defense shrines");
 for(auto& sheet:sheets)UnloadImage(sheet);
 log<<"Render + readback ("<<frames<<" frames): "<<seconds<<" s\nChecks: "<<checks<<"; failures: "<<failures<<'\n';
 return !failures;
}
