#define main emberfallApplicationMain
#include "../src/main.cpp"
#include <iostream>
#undef main
using MenuKeyCallback=void (*)(GLFWwindow*,int,int,int,int);
using MenuCharCallback=void (*)(GLFWwindow*,unsigned int);
extern "C" MenuCharCallback glfwSetCharCallback(GLFWwindow*,MenuCharCallback);
using MenuFocusCallback=void (*)(GLFWwindow*,int);
extern "C" MenuKeyCallback glfwSetKeyCallback(GLFWwindow*,MenuKeyCallback);
extern "C" MenuFocusCallback glfwSetWindowFocusCallback(GLFWwindow*,MenuFocusCallback);
#include "forest_menu_checks.hpp"
#include <cstring>
#include "graphics_quality_qa.hpp"
#include "display_layout_qa.hpp"
#include "panel_input_qa.hpp"
#include "charmer_qa.hpp"
#include "developer_items_qa.hpp"
int main(int argc,char** argv){
 if((argc!=3&&argc!=4)||std::string(argv[1])!="--no-audio"||(argc==4&&std::string(argv[3])!="--background-test"))return 3;
 fs::current_path(fs::absolute(argv[0]).parent_path());fs::path output=fs::absolute(argv[2]);if(fs::exists(output))return 4;fs::create_directories(output);
 menuSaveRoot=output/fs::u8path(u8"zapisy-żółć");
 SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN|FLAG_WINDOW_RESIZABLE);sync_present::useOpenGL();InitWindow(W,H,"Emberfall menu QA --no-audio");if(!IsWindowReady())return 5;SetExitKey(KEY_NULL);
 audioSystem.init(false,false);makeArt();fallen_art::init();desert_art::make();sand_prison::make();initHoverArt();makeSkillArt();makeTowerRoomArt();tower_stairs::make();tower_furniture::make();prepareCanvas(1);
 dialogue_portraits::load();
 int checks=0,failures=0;std::ofstream report(output/"checks.txt");auto check=[&](bool ok,const std::string& label){checks++;if(!ok)failures++;report<<(ok?"PASS ":"FAIL ")<<label<<'\n';report.flush();};
 check(dialogue_portraits::ready(),"difficulty selection can lead into a prologue with loaded dialogue portraits");
 auto shot=[&](const std::string& name){renderScene();Image im=LoadImageFromTexture(canvas.texture);ImageFlipVertical(&im);check(ExportImage(im,(output/(name+".png")).string().c_str()),"screenshot "+name);Color* colors=LoadImageColors(im);int visible=0,transparent=0;for(int n=0;n<im.width*im.height;n++){visible+=colors[n].r>50||colors[n].g>50||colors[n].b>50;transparent+=colors[n].a!=255;}check(visible>im.width*im.height/500,"nonempty rendered menu "+name);check(transparent==0,"opaque final menu without double blending "+name);check(!native_world::drawingWorld,"menu restores render blending "+name);UnloadImageColors(colors);UnloadImage(im);};
 auto click=[&](int row){Rectangle r=menuRowRect(row);mouse={r.x+r.width*.5f,r.y+r.height*.5f};gameMenuEvent(false,0,false,true);};
 auto key=[&](int vertical=0,bool accept=false,bool escape=false,int horizontal=0){gameMenuEvent(escape,vertical,accept,false,horizontal);};
 auto start=[&]{game=Game{};intro={};towerStory={};clearTransientUi();welcome=true;paused=false;menuPageTo(MenuPage::Home);mouse={0,0};};
 check(!audioSystem.available,"no audio device opened");start();check(!PlayerBuild&&menuRowCount()==6,"the single game build includes developer mode");
 {
  auto pointTo=[](Rectangle button){mouse={button.x+button.width*.5f,button.y+button.height*.5f};return moveMenuPointer();};
  check(!pointTo(menuRowRect(0)),"the title menu is unchanged by the pause hover cue");
  welcome=false;openPauseMenu();
  for(int row=0;row<menuRowCount();row++){
   check(pointTo(menuRowRect(row))&&menuSelection==row,"entering each pause button requests one tick");
   mouse.x+=5;check(!moveMenuPointer(),"motion inside a button does not repeat the tick");
  }
  mouse={0,0};check(!moveMenuPointer()&&pointTo(menuBackButton()),"leaving a button rearms its hover tick");
  menuPageTo(MenuPage::Options);
  check(pointTo(menuScreenChoice(false))&&pointTo(menuScreenChoice(true))&&!pointTo(menuScreenChoice(true)),
        "distinct fullscreen controls receive separate hover events");
  start();startIntro();
  introAction(false,true,0);
  auto sounds=[](Cue c){return std::count_if(game.sounds.begin(),game.sounds.end(),[c](auto e){return e.cue==c;});};
  for(int frame=0;frame<110;frame++)introAction(false,false,1.f/60);
  check(intro.phase==IntroPhase::Departing&&sounds(Cue::TeleportCast)==1&&!sounds(Cue::TeleportArrival),"forest portal begins during the prologue flash");
  for(int frame=0;frame<90;frame++)introAction(false,false,1.f/60);
  check(sounds(Cue::TeleportCast)==1&&sounds(Cue::TeleportArrival)==1,"prologue plays one cast and one arrival");
  for(auto realm:{WorldLocation::Desert,WorldLocation::Volcano,WorldLocation::Swamp,WorldLocation::Ridge}){
   start();welcome=false;game.enterMageTower();game.dawnQuest=DawnQuest::AtTower;
   game.player=MagePosition;game.collectedFragments=4;game.desertBossDead=true;
   check(talkToMage(),"travel starts from Eldrin's real dialogue");
   towerStory.enter(TowerPhase::Choice);game.sounds.clear();
   auto r=realm==WorldLocation::Desert?desertTravelButton():realm==WorldLocation::Volcano?volcanoTravelButton():
          realm==WorldLocation::Swamp?marshTravelButton():ridgeTravelButton();
   mouse={r.x+10,r.y+10};
   check(clickMageTravelChoice()&&!clickMageTravelChoice()&&sounds(Cue::TeleportCast)==1&&game.sounds.size()==1,
         "each travel choice starts one portal and ignores repeated clicks");
   game.sounds.clear();
   for(int frame=0;frame<90;frame++)towerAction(false,false,1.f/60);
   check(game.location==realm&&sounds(Cue::TeleportArrival)==1&&!sounds(Cue::TeleportCast),"arrival plays once in the selected realm");
  }
  start();
 }
 // Inject through the existing raylib callbacks, then call production input().
 // This verifies event routing as well as the shared action dispatcher below.
 GLFWwindow* window=glfwGetCurrentContext();auto nativeKey=glfwSetKeyCallback(window,nullptr);glfwSetKeyCallback(window,nativeKey);auto nativeFocus=glfwSetWindowFocusCallback(window,nullptr);glfwSetWindowFocusCallback(window,nativeFocus);
 check(nativeKey&&nativeFocus,"native raylib keyboard and focus callbacks available");
 if(nativeKey&&nativeFocus){auto release=[&](int code){nativeKey(window,code,0,0,0);BeginDrawing();ClearBackground(BLACK);EndDrawing();nativeFocus(window,1);};
  nativeFocus(window,1);nativeKey(window,KEY_ENTER,0,1,0);input(.016f);check(welcome&&!intro.active()&&menuPage==MenuPage::Difficulty&&menuSelection==1,"real Enter opens difficulty and highlights Normal");release(KEY_ENTER);
  nativeKey(window,KEY_ENTER,0,1,0);input(.016f);check(menuPage==MenuPage::Name&&!intro.active()&&welcome,"second Enter opens the name form");release(KEY_ENTER);
  auto onChar=glfwSetCharCallback(window,nullptr);glfwSetCharCallback(window,onChar);
  check(onChar!=nullptr,"native Unicode input is installed");
  if(onChar){
   for(char32_t cp:std::u32string_view(U"Łukasz"))onChar(window,cp);
   input(.016f);check(naming::value=="Łukasz","real UTF-8 input including Polish letters");
  }
  nativeKey(window,KEY_ENTER,0,1,0);input(.016f);check(intro.active()&&!welcome&&game.difficulty==Difficulty::Normal&&game.heroName=="Łukasz","third Enter confirms a valid name and starts the prologue");release(KEY_ENTER);
  nativeKey(window,KEY_ESCAPE,0,1,0);input(.016f);check(paused&&intro.active(),"real input Escape opens pause during prologue");release(KEY_ESCAPE);
  float frozen=intro.time;nativeKey(window,KEY_DOWN,0,1,0);input(.016f);check(paused&&menuSelection==1&&intro.time==frozen,"real Down navigates without advancing story");release(KEY_DOWN);
  nativeKey(window,KEY_ESCAPE,0,1,0);input(.016f);check(!paused&&intro.time==frozen,"real Escape resumes without advancing same frame");release(KEY_ESCAPE);
  checkGameplayPanels(window,nativeKey,nativeFocus,check);
 }start();
 auto initial=saves::encode({game,intro,towerStory,{}});for(int i=0;i<20;i++)input(.016f);check(welcome&&!intro.active()&&saves::encode({game,intro,towerStory,{}})==initial,"startup menu freezes gameplay before prologue");
 for(float factor:{.8f,1.f,1.2f}){prepareCanvas(factor);mouse={0,0};shot("main-"+std::to_string(int(factor*100)));for(int row=0;row<menuRowCount();row++){Rectangle r=menuRowRect(row);check(r.x>=0&&r.y>=0&&r.x+r.width<=W&&r.y+r.height<=H,"home hit target inside canvas");check(textWidth(std::array<const char*,6>{"Nowa gra","Wczytaj grę","Opcje","Twórcy","Wyjdź z gry","Tryb deweloperski"}[row],22)<r.width-50,"full Polish home label fits");}}
 prepareCanvas(1);key(-1);check(menuSelection==5,"keyboard wraps upward");key(1);check(menuSelection==0,"keyboard wraps downward");key(1);key(0,true);check(menuPage==MenuPage::Load&&welcome,"keyboard opens load at startup");check(!menuSaves[0].exists,"empty save slot metadata");click(0);check(welcome&&menuPage==MenuPage::Load&&!menuNotice.empty(),"empty load preserves startup and gives feedback");shot("load-empty");key(0,false,true);check(menuPage==MenuPage::Home,"Escape returns from submenu");key(0,false,true);check(welcome,"Escape cannot bypass startup menu");
 click(2);check(menuPage==MenuPage::Options,"mouse opens options");float m=audioSystem.musicVolume,e=audioSystem.effectsVolume;bool mute=audioSystem.muted,mm=audioSystem.musicMuted,em=audioSystem.effectsMuted;
 menuSelection=0;key(0,false,false,1);check(audioSystem.musicVolume>m,"keyboard volume adjustment");Rectangle slider=menuOption(0);mouse={800,slider.y+25};gameMenuEvent(false,0,false,true);check(std::abs(audioSystem.musicVolume-.5f)<.001f,"mouse music slider");
 mouse={730,menuOption(1).y+25};dragMenuVolume(true);
 check(audioSystem.musicVolume==.25f&&audioSystem.effectsVolume==e,"drag across the second slider retains music only");
 mouse.x=980;dragMenuVolume(true);
 check(audioSystem.musicVolume==1.f&&audioSystem.effectsVolume==e,"captured slider clamps outside its track");
 dragMenuVolume(false);mouse.x=800;dragMenuVolume(true);
 check(audioSystem.musicVolume==1.f&&audioSystem.effectsVolume==e,"a held mouse without a captured slider does nothing");
 gameMenuEvent(false,0,false,true);key(0,false,true);
 check(audioDragging<0&&menuPage==MenuPage::Home,"leaving Options releases the captured effects slider");
 click(2);
 mouse={410,menuOption(0).y+25};gameMenuEvent(false,0,false,true);check(audioSystem.musicMuted!=mm,"mouse toggles music separately");mouse={410,menuOption(1).y+25};gameMenuEvent(false,0,false,true);check(audioSystem.effectsMuted!=em,"mouse toggles effects separately");click(3);check(audioSystem.muted!=mute,"master mute works");auto windowChoice=menuScreenChoice(false),fullChoice=menuScreenChoice(true);
 check(!fullScreen()&&!CheckCollisionRecs(windowChoice,fullChoice),"hidden test stays windowed and both screen choices are separate");
 mouse={windowChoice.x+windowChoice.width/2,windowChoice.y+windowChoice.height/2};gameMenuEvent(false,0,false,true);
 check(!fullScreen()&&menuPage==MenuPage::Options&&menuSelection==2,"clicking current windowed mode preserves mode and menu");
 check(textWidth("Pełny ekran",17)<fullChoice.width&&textWidth("Okno",17)<windowChoice.width,"both screen mode labels fit");
 click(4);check(welcome&&menuPage==MenuPage::Controls,"mouse opens Controls from welcome Options");
 for(float factor:{.8f,1.f,1.2f}){
  prepareCanvas(factor);shot("controls-"+std::to_string(int(factor*100)));
  for(auto& binding:expeditionControls)check(textWidth(binding.action,14)<244,"movement or combat binding fits its column");
  for(auto& binding:interfaceControls)check(textWidth(binding.action,14)<244,"inventory or interface binding fits its column");
 }
 key(0,false,true);check(welcome&&menuPage==MenuPage::Options&&menuSelection==4,"Controls Escape returns to Options");
 audioSystem.musicVolume=m;audioSystem.effectsVolume=e;audioSystem.muted=mute;audioSystem.musicMuted=mm;audioSystem.effectsMuted=em;prepareCanvas(1);mouse={0,0};shot("options");key(0,false,true);click(3);check(menuPage==MenuPage::Credits,"credits opens");shot("credits");key(0,false,true);click(4);check(menuPage==MenuPage::Exit&&!exitRequested,"exit requires confirmation");shot("exit-startup");click(1);check(menuPage==MenuPage::Home&&!exitRequested,"cancel exit preserves menu");
 game.gold=123;click(0);
 check(welcome&&!intro.active()&&menuPage==MenuPage::Difficulty&&menuRowCount()==4&&game.gold==123,"selection does not reset a run before confirmation");
 for(float factor:{.8f,1.f,1.2f}){
  prepareCanvas(factor);shot("difficulty-"+std::to_string(int(factor*100)));
  for(int row=0;row<3;row++){
   auto button=menuRowRect(row);
   check(button.x>0&&button.y+button.height<menuRowRect(row+1).y&&button.x+button.width<=W,"difficulty buttons and Back do not overlap");
  }
 }
 prepareCanvas(1);key(0,false,true);
 check(welcome&&menuPage==MenuPage::Home&&game.gold==123,"Escape cancels without starting");
 click(0);click(3);check(menuPage==MenuPage::Home&&game.gold==123,"mouse back cancels without changes");
 click(0);key(-1);key(0,true);
 check(menuPage==MenuPage::Name&&!intro.active(),"Easy also requires a name");
 key(0,true);naming::append("Żó");naming::append("1");naming::append("?");
 check(naming::value=="Żó"&&!naming::error.empty(),"only letters go into the field");
 key(0,true);check(!intro.active(),"two letters not enough");naming::eraseLast();naming::append("aneta");key(0,true);
 check(intro.active()&&game.heroName=="Żaneta"&&game.difficulty==Difficulty::Easy&&game.gold==0,"keyboard selects Easy");
 start();click(0);click(2);naming::append("Łucjan");click(1);
 check(menuPage==MenuPage::Difficulty&&menuSelection==2,"name back preserves difficulty");
 click(2);click(0);
 check(intro.active()&&game.heroName=="Łucjan"&&!welcome&&!paused&&game.difficulty==Difficulty::Hard&&game.gold==0,"mouse starts a clean Hard prologue");intro.phase=IntroPhase::Dialogue;intro.line=4;intro.age=.5f;intro.time=9;
 key(0,false,true);check(paused&&intro.phase==IntroPhase::Dialogue&&intro.line==4,"Escape pauses prologue instead of skipping");auto age=intro.age;for(int i=0;i<20;i++)input(.05f);check(intro.age==age,"dialogue clock frozen under menu");shot("pause-prologue");click(0);check(menuPage==MenuPage::Save,"pause has functioning save action");click(0);check(menuSaves[0].valid&&menuSaves[0].heroName=="Łucjan"&&menuSaves[0].difficulty==Difficulty::Hard&&menuPage==MenuPage::Save,"first slot stores Hard from prologue");shot("save-prologue");
 click(0);check(menuPage==MenuPage::Overwrite,"overwrite needs confirmation");click(1);check(menuPage==MenuPage::Save,"overwrite cancelled");click(0);game.gold=47;click(0);check(menuSaves[0].valid&&menuStore().load(0).game.gold==47,"confirmed overwrite saved state");
 key(0,false,true);click(1);click(0);check(menuPage==MenuPage::ReplaceSession,"in-game load confirms session replacement");click(1);check(game.gold==47&&menuPage==MenuPage::Load,"load cancel leaves active game untouched");intro.line=8;game=Game(123,Difficulty::Easy);game.gold=999;click(0);click(0);check(paused&&!welcome&&intro.line==4&&game.gold==47&&game.difficulty==Difficulty::Hard&&game.heroName=="Łucjan","load restores dialogue and game atomically");key(0,false,true);check(!paused&&intro.active(),"Escape resumes restored prologue");
 intro={};towerStory={};game=Game{};game.player={20,23};game.gold=878;game.chests[0].opened=true;game.chests[0].loot[1]={};game.hit(game.enemies[0],9999);openPauseMenu();click(0);click(1);check(menuSaves[1].valid,"forest saved in second slot");key(0,false,true);shot("pause-forest");
 game.activateField(WorldLocation::Desert);game.player=DesertArrival;game.chests[2].opened=true;game.collectedFragments=1;game.dawnQuest=DawnQuest::AtTower;game.gold=2121;openPauseMenu();click(0);click(2);check(menuSaves[2].valid&&menuStore().load(2).game.inDesert(),"desert saved in third slot");key(0,false,true);shot("pause-desert");
 welcome=true;paused=false;intro={};towerStory={};menuPageTo(MenuPage::Home);click(1);shot("load-populated");click(1);check(!welcome&&paused&&!game.inDesert()&&game.gold==878&&game.player.x==20&&!game.enemies[0].alive&&game.chests[0].loot[1].empty(),"startup load restores actual inventory, enemy, position, chest and gold");
 check(!gameplayInputAllowed(),"world input blocked by pause");V position=game.player;float clock=game.time;for(int i=0;i<40;i++)input(.016f);check(game.player.x==position.x&&game.player.y==position.y&&game.time==clock,"simulation frozen in pause");
 click(2);menuSelection=4;key(0,true);check(paused&&!welcome&&menuPage==MenuPage::Controls,"keyboard opens Controls from pause Options");
 for(float factor:{.8f,1.2f}){prepareCanvas(factor);shot("pause-controls-"+std::to_string(int(factor*100)));}
 click(0);check(paused&&menuPage==MenuPage::Options&&menuSelection==4,"Controls Back preserves paused Options");click(6);
 check(paused&&menuPage==MenuPage::Home,"Options Done returns to pause menu");
 for(float factor:{.8f,1.2f}){prepareCanvas(factor);shot("pause-"+std::to_string(int(factor*100)));click(2);shot("options-"+std::to_string(int(factor*100)));key(0,false,true);}
 prepareCanvas(1);menuSelection=4;key(0,true);check(!paused,"keyboard resume action");
 game.allocationRequired=true;game.attributePoints=5;game.skillPoints=1;game.skillRanks={};openPauseMenu();click(0);menuSlot=1;menuSave();key(0,false,true);game.allocationRequired=false;game.attributePoints=0;click(1);click(1);click(0);check(game.allocationRequired&&game.attributePoints==5&&game.skillPoints==1&&game.skillRanks[0]==0,"unconfirmed level points preserved without unlocking skills");
 game.allocationRequired=false;game.enterMageTower();game.towerFloor=3;game.towerRuneMask=7;towerStory.beginTalk(true,1);towerStory.phase=TowerPhase::Choice;openPauseMenu();click(0);menuSlot=2;menuSave();key(0,false,true);towerStory={};click(1);click(2);click(0);check(game.inTower()&&game.towerFloor==3&&game.towerRuneMask==7&&towerStory.phase==TowerPhase::Choice,"tower floor, runes and travel dialogue roundtrip");shot("pause-tower");
 game.hp=0;openPauseMenu();shot("pause-death");key(0,false,true);check(!paused&&game.dead(),"resume preserves death rather than reviving");
 openPauseMenu();menuPageTo(MenuPage::Load);menuSlot=0;
 auto primary=menuStore().path(0),recovery=fs::path(primary.wstring()+L".bak");{std::ofstream out(primary,std::ios::binary|std::ios::trunc);out<<"broken";}{std::ofstream out(recovery,std::ios::binary|std::ios::trunc);out<<"also broken";}
 auto live=saves::encode({game,intro,towerStory,{}});menuLoad();check(saves::encode({game,intro,towerStory,{}})==live&&!menuNotice.empty(),"failed load leaves live session byte-for-byte unchanged");menuPageTo(MenuPage::Home);
 click(3);check(menuPage==MenuPage::Exit&&menuRowCount()==3&&menuSelection==2&&!exitRequested,"pause exit shows both destinations and selects Cancel");
 for(float factor:{.8f,1.f,1.2f}){
  prepareCanvas(factor);shot("exit-ingame-"+std::to_string(int(factor*100)));
  const char* labels[]={"Wróć do menu głównego","Zamknij grę","Anuluj · ESC"};
  for(int row=0;row<3;row++)check(textWidth(labels[row],22)<menuRowRect(row).width-44,"each Polish exit label fits at current scale");
 }
 prepareCanvas(1);key(0,true);
 check(paused&&!welcome&&menuPage==MenuPage::Home&&!exitRequested&&saves::encode({game,intro,towerStory,{}})==live,"default Enter cancels exit without changing the session");
 click(3);key(0,false,true);check(paused&&menuPage==MenuPage::Home&&!exitRequested,"Escape cancels exit and stays paused");
 const auto savedPath=menuStore().path(1);const auto slotBefore=saves::readBytes(savedPath);
 click(3);click(0);
 check(welcome&&!paused&&!exitRequested&&menuPage==MenuPage::Home&&!intro.active()&&!towerStory.active()&&game.hp==100&&game.gold==0&&!gameplayInputAllowed(),"return to main menu ends the expedition without closing the application");
 check(saves::readBytes(savedPath)==slotBefore,"return to title leaves the last saved slot byte for byte");
 shot("exit-back-at-title");
 click(1);click(1);check(paused&&!welcome&&game.allocationRequired,"saved expedition is still loadable from the returned title");
 click(3);key(-1);key(0,true);
 check(exitRequested&&!welcome,"keyboard selects Close game and sets the application loop exit condition");exitRequested=false;
 click(3);click(1);check(exitRequested,"mouse Close game also sets the actual application loop condition");exitRequested=false;
 check(IsWindowHidden(),"the menu diagnostic never restores the game window");
 check(!audioSystem.available&&audioSystem.playedEffects==0,"no playback during entire diagnostic");check(!fs::exists(menuSaveRoot/"slot-4.efs"),"only three slots used");
 graphicsQualityChecks(output,check,click,key,shot,start);
 displayLayoutChecks(output,check,start);
 charmerChecks(check,start);
 developerItemChecks(check,start);
 forestMenuChecks(output,check);
 dialogue_portraits::unload();
 menu_scene::unload();
 report<<"Checks: "<<checks<<"\nFailures: "<<failures<<"\nAudio device opened: no\nIntegrated developer mode: yes\n";report.close();
 audioSystem.shutdown();world_shadows::unload();actor_art::finishShadowFrame();fallen_art::unload();unloadHoverArt();unloadSkillArt();unloadTowerRoomArt();tower_stairs::unload();tower_furniture::unload();desert_art::unload();sand_prison::unload();treasure_art::unload();actor_art::unloadCreatureBatch();hero_paint::unload();creature_paint::unload();for(auto& t:propArt)UnloadRenderTexture(t);UnloadRenderTexture(terrain);UnloadTexture(minimapTerrain);if(canvas.id)UnloadRenderTexture(canvas);if(worldCanvas.id)UnloadRenderTexture(worldCanvas);typography.clear();CloseWindow();std::cout<<"Menu QA: "<<checks<<" checks, "<<failures<<" failures\n";return failures?2:0;
}
