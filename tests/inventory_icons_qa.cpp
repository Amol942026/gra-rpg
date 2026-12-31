// Real player HUD/icon/cinematic handlers, hidden window and closed audio.
#define main emberfallApplicationMain
#include "../src/main.cpp"
#include <cstdint>
#include <iostream>
#include <set>
#undef main
int main(int argc,char** argv){
 if(argc!=4||std::string(argv[1])!="--no-audio"||std::string(argv[3])!="--background-test")return 3;
 fs::current_path(fs::absolute(argv[0]).parent_path());fs::path root=argv[2];if(fs::exists(root))return 4;fs::create_directories(root);
 std::ofstream report(root/"checks.txt");int checks=0,failures=0;
 auto check=[&](bool ok,const char* text){checks++;failures+=!ok;report<<(ok?"PASS ":"FAIL ")<<text<<'\n';report.flush();};
 SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN);sync_present::useOpenGL();InitWindow(1440,900,"Emberfall inventory icons silent QA");if(!IsWindowReady())return 5;
 audioSystem.init(false,false);makeArt();fallen_art::init();desert_art::make();sand_prison::make();initHoverArt();makeSkillArt();makeTowerRoomArt();tower_stairs::make();tower_furniture::make();dialogue_portraits::load();prepareCanvas(1);
 check(!IsAudioDeviceReady()&&!audioSystem.available,"actual player renderer keeps the audio device closed");
 check(IsWindowHidden(),"graphics window stays hidden");
 check(inventory_icons::atlas.id&&inventory_icons::atlas.width==inventory_icons::Width&&inventory_icons::atlas.height==inventory_icons::Height,"complete icon atlas is preloaded at startup");
 check(inventory_icons::lootAtlas.id&&inventory_icons::lootAtlas.width==1024&&inventory_icons::lootAtlas.height==384,"23 remaining item illustrations preload in their separate atlas");
 check(inventory_icons::gearAtlas.id&&inventory_icons::gearAtlas.texture.width==inventory_icons::GearWidth
     &&inventory_icons::gearAtlas.texture.height==inventory_icons::GearHeight,"shields and both helmet styles are preloaded from their worn art");
 const auto arrowsId=inventory_icons::ammoAtlas.id;
 check(arrowsId&&inventory_icons::ammoAtlas.width==512&&inventory_icons::ammoAtlas.height==512&&inventory_icons::ammoAtlas.mipmaps>1,"four illustrated ammunition cells preload with mipmaps");
 auto textureId=inventory_icons::atlas.id,lootId=inventory_icons::lootAtlas.id;inventory_icons::load();check(textureId==inventory_icons::atlas.id&&lootId==inventory_icons::lootAtlas.id&&arrowsId==inventory_icons::ammoAtlas.id,"reusing graphics never reloads or duplicates either icon texture");
 Image source=LoadImage("assets/sprites/equipment-icons.png");Color* pixels=LoadImageColors(source);std::vector<Kind> kinds;std::set<int> cells;
 Image protective=LoadImageFromTexture(inventory_icons::gearAtlas.texture);ImageFlipVertical(&protective);
 Color* protectivePixels=LoadImageColors(protective);
 Image weapons=LoadImageFromTexture(inventory_icons::weaponAtlas.texture);ImageFlipVertical(&weapons);
 Color* weaponPixels=LoadImageColors(weapons);
 if(!pixels||!protectivePixels||!weaponPixels)return 6;
 std::array<std::set<std::vector<unsigned char>>,ItemKindCount> masks;
 int weaponCount=0;
 const double started=GetTime();
 std::set<uint64_t> protectiveHashes;
 for(int k=1;k<ItemKindCount;k++){
  const Kind kind=Kind(k);
  const int cell=inventory_icons::cell(kind);
  if(gearSlot(kind)<0){check(cell==-1,"new remaining items never change the equipment cell ordering");continue;}
  kinds.push_back(kind);cells.insert(cell);
  const int procedural=inventory_icons::gearCell(kind);
  const int weapon=inventory_icons::weaponCell(kind);
  const int size=weapon>=0?inventory_icons::WeaponCell:inventory_icons::Cell;
  const int index=weapon>=0?weapon:procedural>=0?procedural:cell;
  const int width=weapon>=0?weapons.width:procedural>=0?protective.width:source.width;
  const int originX=index%(width/size)*size,originY=index/(width/size)*size;
  auto art=weapon>=0?weaponPixels:procedural>=0?protectivePixels:pixels;
  std::vector<unsigned char> mask;
  const int pad=weapon>=0?2:4;
  if(regionalGear(kind)){
   const auto tip=itemTooltipText(item(kind),{Place::Bag,0});
   float available=tooltipBounds(tip).width-34;
   check(tip.label.find(RegionNames[regionalRealm(kind)])!=std::string::npos&&textWidth(tip.label,14)<=available&&
         textWidth(tip.description,14)<=available&&textWidth(tip.name,14)<=available,"tooltip fits and identifies origin");
  }
  int solid=0,edge=0,left=size,right=-1,top=size,bottom=-1;
  uint64_t fingerprint=14695981039346656037ull;
  for(int y=0;y<size;y++)for(int x=0;x<size;x++){
   Color c=art[(originY+y)*width+originX+x];
   if(c.a>30){solid++;left=std::min(left,x);right=std::max(right,x);top=std::min(top,y);bottom=std::max(bottom,y);}
   if(weapon>=0)mask.push_back(c.a>140);
   if(x<pad||x>=size-pad||y<pad||y>=size-pad)edge+=c.a>0;
   if(procedural>=0)for(unsigned char channel:{c.r,c.g,c.b,c.a})fingerprint=(fingerprint^channel)*1099511628211ull;
  }
  if(edge||solid<=90)report<<k<<" "<<itemName(item(kind))<<" coverage "<<solid<<" border "<<edge<<'\n';
  check(solid>90&&edge==0,"every equipment cell has a visible padded transparent illustration");
  if(weapon>=0){
   weaponCount++;
   const auto shape=archetype(kind);
   using namespace actor_art::hero_weapon_art;
   const bool intact=shape==Kind::Bow||(shape==Kind::Axe?axeFaces[k].count==8:
     shape==Kind::Spear?spearFaces[k].count==5:bladeFaces[k].count==7);
   const bool distinct=masks[int(shape)].insert(mask).second;
   if(!distinct||!intact)report<<k<<" "<<itemName(item(kind))<<'\n';
   check(distinct&&intact&&std::count(mask.begin(),mask.end(),1)>160,"weapon has a distinct complete shared contour");
  }
  if(procedural>=0){
   check(protectiveHashes.insert(fingerprint).second,"wearable icons have distinct artwork");
   if(archetype(kind)==Kind::Shield){
    const int boxWidth=right-left+1,boxHeight=bottom-top+1;
    const float fill=float(solid)/std::max(1,boxWidth*boxHeight);
    check(std::abs(boxWidth-boxHeight)<=8&&fill>.71f&&fill<.86f,"new shield icon has a round alpha silhouette");
   }
  }
 }
 check(weaponCount==WeaponKindCount&&protectiveHashes.size()==inventory_icons::GearCells,"shared worn artwork is present for each new shield and each fitted helmet");
 check(kinds.size()==EquipmentKindCount&&cells.size()==EquipmentKindCount&&*cells.begin()==0&&*cells.rbegin()==EquipmentKindCount-1,"all equipment kinds map to distinct stable cells");UnloadImageColors(pixels);UnloadImage(source);
 UnloadImageColors(protectivePixels);UnloadImage(protective);
 UnloadImageColors(weaponPixels);UnloadImage(weapons);
 // Same native-scale coverage and clipping rules as the full graphics QA.
 const auto sample=LoadRenderTexture(64*16,64*((ItemKindCount+15)/16));
 BeginTextureMode(sample);ClearBackground(BLANK);
 for(int k=1;k<ItemKindCount;++k)icon(item(Kind(k),1),32+(k%16)*64,32+(k/16)*64);
 EndTextureMode();Image native=LoadImageFromTexture(sample.texture);ImageFlipVertical(&native);
 auto rgba=LoadImageColors(native);
 for(int k=1;k<ItemKindCount;++k){
  int visible=0,clipped=0;
  for(int y=0;y<64;y++)for(int x=0;x<64;x++)if(rgba[(k/16*64+y)*native.width+k%16*64+x].a>230){
   visible++;clipped+=x<2||x>=62||y<2||y>=62;
  }
  if(visible<=25||clipped)report<<k<<" "<<itemName(item(Kind(k)))<<" opaque "<<visible<<" clipped "<<clipped<<'\n';
  check(visible>25&&!clipped,"item has clear pixels inside its native HUD tile");
 }
 // Compare native opacity masks, ignoring all colour and brightness differences.
 for(int i=1;i<=SpecialAmmoCount;i++){
  const int a=int(AmmoTypes[i].kind);
  for(int j=0;j<i;j++){
   const int b=int(AmmoTypes[j].kind);int difference=0;
   for(int y=0;y<64;y++)for(int x=0;x<64;x++){
    auto solid=[&](int k){return rgba[(k/16*64+y)*native.width+k%16*64+x].a>=128;};
    difference+=solid(a)!=solid(b);
   }
   report<<"Ammunition silhouettes "<<a<<" / "<<b<<" differ by "<<difference<<" px\n";
   check(difference>50,"each ammunition kind has a distinct shape at native size");
  }
 }
 UnloadImageColors(rgba);UnloadImage(native);UnloadRenderTexture(sample);
 constexpr int unit=72;
 auto catalogue=LoadRenderTexture(unit*SetWidth,unit*RegionalGearCount/SetWidth);
 BeginTextureMode(catalogue);ClearBackground(Ink);
 for(int i=0;i<RegionalGearCount;i++){
  const auto k=Kind(FirstRegionalGear+i);
  int x=i%SetWidth*unit,y=i/SetWidth*unit;
  DrawRectangle(x+1,y+1,unit-2,unit-2,regionalRealm(k)%2?Panel:Card);
  check(inventory_icons::draw(item(k),x+unit/2,y+unit/2,1.43f,1),"regional gear uses a baked icon in the HUD");
 }
 EndTextureMode();saveTexture(catalogue,(root/"regional.png").string());UnloadRenderTexture(catalogue);
 // Every set with each of its five weapon families, including both choices
 // for the two slots shared by cloaks/armor and rings/amulets.
 auto worn=LoadRenderTexture(5*172,15*136);
 BeginTextureMode(worn);ClearBackground(Ink);
 for(int set=0;set<RegionalGearCount/SetWidth;set++)for(int variant=0;variant<5;variant++){
  auto piece=[&](int n){return item(Kind(FirstRegionalGear+set*SetWidth+n));};
  const std::array<Item,6> look{piece(variant),piece(5),piece(6),piece(variant%2?8:7),piece(9),piece(variant%2?10:11)};
  AnimationState pose{};pose.direction=variant==1?Direction::SW:variant==3?Direction::NW:Direction::SE;
  actor_art::draw(0,86+variant*172,119+set*136,1.15f,pose,0,true,true,piece(variant).kind,false,BLANK,nullptr,-1,-1,-1,3,false,&look);
 }
 EndTextureMode();saveTexture(worn,(root/"regional-worn.png").string());UnloadRenderTexture(worn);
 report<<"Regional render and export: "<<GetTime()-started<<" s\n";
 Image loot=LoadImage("assets/sprites/loot-icons.png");pixels=LoadImageColors(loot);std::set<int> lootCells;int otherItems=0;
 for(int k=1;k<FirstSpecialArrow;k++)if(gearSlot(Kind(k))<0){
  int cell=inventory_icons::lootCell(Kind(k));lootCells.insert(cell);int solid=0,edge=0;
  for(int y=0;y<128;y++)for(int x=0;x<128;x++){Color c=pixels[(cell/8*128+y)*loot.width+cell%8*128+x];solid+=c.a>30;if(x<4||x>=124||y<4||y>=124)edge+=c.a>0;}
  check(solid>90&&edge==0,"every remaining item has a distinct visible padded illustration");kinds.push_back(Kind(k));otherItems++;
 }
 check(otherItems==23&&lootCells.size()==23&&*lootCells.begin()==0&&*lootCells.rbegin()==22,"all 23 remaining item kinds have independent stable cells");
 check(inventory_icons::lootCell(Kind::None)==-1&&inventory_icons::lootCell(Kind::Sword)==-1&&inventory_icons::lootCell(Kind(-1))==-1,"empty, equipment and invalid kinds cannot alias remaining-item cells");
 UnloadImageColors(pixels);UnloadImage(loot);
 for(int i=1;i<=SpecialAmmoCount;i++){
  const Kind kind=AmmoTypes[i].kind;
  check(inventory_icons::lootCell(kind)==-1,"special arrows do not alias any legacy loot icon");
  kinds.push_back(kind);otherItems++;
 }
 const double ammoStart=GetTime();
 game=Game{};mouse={-1,-1};
 auto quiver=LoadRenderTexture(264,56);BeginTextureMode(quiver);ClearBackground(Ink);
 for(int n=0;n<=SpecialAmmoCount;n++){
  const auto& ammo=AmmoTypes[n];game.bag[n]=item(ammo.kind,0,n?ammo.bundle:20);
  slotDraw({Place::Bag,n},{float(8+64*n),6,56,44});
 }
 EndTextureMode();saveTexture(quiver,(root/"quiver.png").string());UnloadRenderTexture(quiver);
 report<<"Ammo HUD render and export: "<<GetTime()-ammoStart<<" s\n";
 RenderTexture2D preview=LoadRenderTexture(1440,int((kinds.size()+11)/12)*80);BeginTextureMode(preview);ClearBackground(Ink);
 for(size_t i=0;i<kinds.size();i++){
  float x=60+float(i%12)*120,y=35+float(i/12)*80;icon(item(kinds[i]),x,y,1.15f);txt(storyPrefix(itemName(item(kinds[i])),19),x-53,y+29,11,Text);icon(item(kinds[i]),x+36,y+16,.55f,.45f);
 }
 EndTextureMode();saveTexture(preview,(root/"icons-player-renderer.png").string().c_str());UnloadRenderTexture(preview);
 game=Game{};intro={};towerStory={};clearStoryMenus();game.enemies.clear();game.props.clear();game.messageTime=0;mouse={0,0};
 for(size_t page=0;page<(kinds.size()+BagSize-1)/BagSize;page++){
  std::fill(game.bag.begin(),game.bag.end(),Item{});for(int slot=0;slot<BagSize&&page*BagSize+slot<kinds.size();slot++){Kind kind=kinds[page*BagSize+slot];game.bag[slot]=item(kind,0,stackable(kind)?37:1);}
  renderScene();saveTexture(canvas,(root/("inventory-page-"+std::to_string(page)+".png")).string().c_str());
 }
 auto count=[](Cue cue){return std::count_if(game.sounds.begin(),game.sounds.end(),[&](auto event){return event.cue==cue;});};
 startIntro();intro.enter(IntroPhase::Arriving);intro.arrivalPending=true;game.sounds.clear();applyIntroArrival();applyIntroArrival();
 check(count(Cue::TeleportArrival)==1&&distance(game.player,ForestArrival)==0,"actual prologue arrival queues one destination burst, even if the handler is called twice");
 intro={};game.dawnQuest=DawnQuest::Returning;towerStory.beginReturn(1);towerStory.arrivalPending=true;game.sounds.clear();towerAction(false,false,.01f);towerAction(false,false,.01f);
 check(game.inTower()&&count(Cue::TeleportArrival)==1,"actual return cinematic queues one arrival after clearing the old scene");
 check(!IsAudioDeviceReady(),"scene transition checks never initialize hardware audio");
 inventory_icons::unload();check(!inventory_icons::atlas.id&&!inventory_icons::lootAtlas.id&&!inventory_icons::ammoAtlas.id&&!inventory_icons::gearAtlas.id,"all item atlases are released at shutdown");
 audioSystem.shutdown();sync_present::shutdown();hero_portrait::unload();dialogue_portraits::unload();unloadSkillArt();CloseWindow();
 std::ofstream summary(root/"summary.json");summary<<"{\"status\":\""<<(failures?"FAIL":"PASS")<<"\",\"checks\":"<<checks<<",\"failures\":"<<failures<<",\"equipment_icons\":"<<EquipmentKindCount<<",\"other_item_icons\":"<<otherItems<<",\"window_hidden\":true,\"audio_device_opened\":false,\"audio_played\":false}";
 std::cout<<"Native inventory and arrival QA: "<<checks<<" checks, "<<failures<<" failures\n";return failures?2:0;
}
