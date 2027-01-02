#pragma once
#include "save_game.hpp"

enum class MenuPage {Home,Load,Save,Options,Controls,Credits,Exit,Overwrite,ReplaceSession,Difficulty,Name,Graphics};
MenuPage menuPage=MenuPage::Home;
bool exitRequested=false;
int menuSelection=0,menuSlot=0,menuHoverTarget=-1;
float menuClock=0;
std::string menuNotice;
namespace naming {
 Difficulty difficulty=Difficulty::Normal;
 std::string value,error;
 constexpr Rectangle inputBox{416,419,608,74};
 void append(std::string_view input){
  const int count=heroNameLength(input);
  if(count<0){error="Użyj samych liter, bez spacji, cyfr i znaków specjalnych.";return;}
  if(heroNameLength(value)+count>HeroNameMax){error="Imię może mieć najwyżej 15 liter.";return;}
  menuSelection=0;error.clear();value+=input;
 }
 void eraseLast(){
  menuSelection=0;error.clear();
  if(value.empty())return;
  value.resize(value.size()-((unsigned char)value.back()<128?1:2));
 }
 void readKeys(){
  // AltGr also sets Left Control on the Polish Windows keyboard.
  const bool ctrl=(IsKeyDown(KEY_LEFT_CONTROL)||IsKeyDown(KEY_RIGHT_CONTROL))&&!IsKeyDown(KEY_RIGHT_ALT);
  if(ctrl&&IsKeyPressed(KEY_V)){
   if(auto* pasted=GetClipboardText())append(pasted);
  }
  if(IsKeyPressed(KEY_BACKSPACE)||IsKeyPressedRepeat(KEY_BACKSPACE))eraseLast();
  while(const int cp=GetCharPressed()){
   if(ctrl)continue;
   int size=0;const char* encoded=CodepointToUTF8(cp,&size);
   append(std::string_view(encoded,size));
  }
 }
}
constexpr int ManualSaveSlots=saves::Store::ManualSlots;
constexpr int LegacySaveSlot=saves::Store::LegacySaveSlot;
constexpr int EpilogueSlot=LegacySaveSlot+1;
std::array<ember::saves::Entry,EpilogueSlot+1> menuSaves{};
// Empty in production. Native QA supplies its own isolated save directory.
fs::path menuSaveRoot;
fs::path graphicsSettingsFile;
void loadGraphicsSettings(const fs::path& file){
 graphicsSettingsFile=file;
 graphics::Settings settings;
 try{
  if(fs::is_regular_file(file)&&fs::file_size(file)<128)
   settings=graphics::Settings::decode(saves::readBytes(file));
 }catch(const std::exception&){/* A bad preference must not block startup. */}
 graphicsQuality.select(settings);
}
void applyGraphicsChoice(int row){
 auto settings=graphicsQuality.settings;
 if(row==5){settings.dynamic=!settings.dynamic;nativeWorldRendering=false;}
 else settings.mode=graphics::Mode(row);
 if(row==5){
  graphicsQuality.settings.dynamic=settings.dynamic;
  graphicsQuality.scaleStep=0;graphicsQuality.resetSamples();
 }else graphicsQuality.select(settings);
 invalidatePausedWorld();menuNotice.clear();
 if(graphicsSettingsFile.empty())return;
 try{
  fs::create_directories(graphicsSettingsFile.parent_path());
  saves::atomicWrite(graphicsSettingsFile,settings.encode());
 }catch(const std::exception&){menuNotice="Nie udało się zapisać ustawień grafiki. Wybór działa do zamknięcia gry.";}
}
ember::saves::Store menuStore(){
 return ember::saves::Store{menuSaveRoot.empty()?ember::saves::defaultRoot():menuSaveRoot,game.developerSession};
}
// A separate save namespace keeps the existing manual slots, backups and
// legacy checkpoint untouched. DEV inherits its own root from menuStore().
ember::saves::Store epilogueStore(){
 auto store=menuStore();store.root/="epilogue";return store;
}
bool gameMenuActive(){return welcome||paused;}
bool menuRowEnabled(int row){return menuPage!=MenuPage::Home||welcome||row!=0||!game.dead();}
void menuPageTo(MenuPage page){
 menuPage=page;menuHoverTarget=-1;audioDragging=-1;menuNotice.clear();
 menuSelection=page==MenuPage::Difficulty?int(Difficulty::Normal):page==MenuPage::Exit&&paused?2:0;
 if(!menuRowEnabled(menuSelection)){
  menuSelection=1;
  menuNotice="Wyprawa zakończona. Możesz wczytać wcześniejszy zapis.";
 }
}
void refreshMenuSaves(){
 try{
  auto store=menuStore();
  for(int i=0;i<=LegacySaveSlot;i++)menuSaves[i]=store.inspect(i);
  menuSaves[EpilogueSlot]=epilogueStore().inspect(0);
 }catch(...){menuSaves={};menuNotice="Katalog zapisów jest niedostępny.";}
}
void clearTransientUi(bool keepAdvancement=false){
 stack_picker::cancel();
 journal_ui::close();
 minimapPan={};
 playClock.cancel();
 quickPickerSlot=-1;dragging={};inventoryClicks.clear();audioOpen=spellBookOpen=weaponWheelOpen=help=false;
 audioDragging=-1;towerPanelOpen=false;towerPanelObject=-1;towerPage=nearbyPage=corpsePage=0;corpsePageOwner=-1;hovered={};
 // A pause suspends a mandatory allocation. Only the current session owns its uncommitted choices.
 if(!keepAdvancement){statsOpen=skillsOpen=false;statDraft={};skillDraft={};draftForLevel=skillDraftLevel=-1;}
}
void openPauseMenu(){game.cancelBow();clearTransientUi(game.allocationRequired);paused=true;menuPageTo(MenuPage::Home);}
void openSaveMenu(){
 openPauseMenu();
 if(game.dead())return;
 menuPageTo(MenuPage::Save);refreshMenuSaves();
}
void resumeFromMenu(){paused=false;menuPageTo(MenuPage::Home);}
void menuReturnToTitle(){
 clearTransientUi();invalidatePausedWorld();
 game=Game{};bagScroll={};minimapZoom=1;intro={};towerStory={};spellLessonOpen=false;spellBookNotice.clear();
 developerActive=developerMenuOpen=false;developerError.clear();
 welcome=true;paused=false;menuClock=0;menuPageTo(MenuPage::Home);
}
void completeCampaign(){
 // A DEV screening must never replace a player's completed campaign.
 if(game.developerSession){menuReturnToTitle();return;}
 try{
  // Resume at Eldrin's tower after the ending, never inside the credits.
  epilogueStore().save(0,{game,{},{},{}});
 }catch(const std::exception&){
  openSaveMenu();
  menuNotice="Nie udało się zapisać finału. Zapisz wyprawę przed wyjściem do menu.";
  return;
 }
 menuReturnToTitle();
}
void menuNewGame(Difficulty choice=Difficulty::Normal,const std::string& name=DefaultHeroName){game=Game::newAdventure(std::random_device{}(),choice);game.heroName=name;bagScroll={};clearTransientUi();menuPageTo(MenuPage::Home);startIntro();}
void menuSave(){
 // A defeat has no playable continuation. Protect the file even if an old
 // confirmation is dispatched after the game has already ended.
 if(game.dead()){openPauseMenu();return;}
 try{menuStore().save(menuSlot,{game,intro,towerStory,{}});menuPageTo(MenuPage::Save);refreshMenuSaves();menuNotice="Zapisano wyprawę w slocie "+std::to_string(menuSlot+1)+".";}
 catch(const std::exception&){menuNotice="Nie udało się zapisać. Sprawdź miejsce na dysku i dostęp do folderu zapisów.";}
}
void menuLoad(){
 try{
  bool backup=false;
  auto saved=menuSlot==EpilogueSlot?epilogueStore().load(0,&backup):menuStore().load(menuSlot,&backup);
  saved.game.limitForestForage();saved.game.ensureTowerPosition();
  saved.game.ensureEnemyFooting();
#ifndef EMBERFALL_PLAYER_BUILD
  if(saved.game.developerSession)refreshDeveloperLoadout(saved.game);
#endif
  // Two slots can have the same location, player position and simulation
  // clock, but entirely different surroundings. Loading stays in the menu.
  invalidatePausedWorld();
  clearTransientUi();game=std::move(saved.game);bagScroll={};intro=saved.intro;towerStory=saved.tower;
  // Never replay queued sound events from the frame before saving.
  game.sounds.clear();developerActive=game.developerSession;developerMenuOpen=false;developerError.clear();welcome=false;paused=true;menuPageTo(MenuPage::Home);
  menuNotice=backup?"Odzyskano poprzedni zapis z kopii zapasowej. ESC — kontynuuj.":"Wczytano wyprawę. ESC — kontynuuj.";
 }catch(const std::exception&){menuNotice="Nie udało się wczytać. Bieżąca wyprawa pozostała bez zmian.";}
}
void menuBack(){
 if(menuPage==MenuPage::Home){if(paused)resumeFromMenu();return;}
 if(menuPage==MenuPage::Name){menuPageTo(MenuPage::Difficulty);menuSelection=int(naming::difficulty);return;}
 if(menuPage==MenuPage::Overwrite)menuPageTo(MenuPage::Save);
 else if(menuPage==MenuPage::ReplaceSession)menuPageTo(MenuPage::Load);
 else if(menuPage==MenuPage::Controls){menuPageTo(MenuPage::Options);menuSelection=4;}
 else if(menuPage==MenuPage::Graphics){menuPageTo(MenuPage::Options);menuSelection=5;}
 else menuPageTo(MenuPage::Home);
}
Rectangle menuHomeButton(int i){return welcome?Rectangle{946,309.f+i*75,364,58}:Rectangle{518,285.f+i*78,404,60};}
Rectangle menuBackButton(){return {559,718,322,46};}
int menuSaveSlotCount(){
 return ManualSaveSlots+(menuPage==MenuPage::Load?int(menuSaves[LegacySaveSlot].exists)+int(menuSaves[EpilogueSlot].exists):0);
}
int menuSlotAt(int row){
 return row==LegacySaveSlot&&!menuSaves[LegacySaveSlot].exists?EpilogueSlot:row;
}
Rectangle menuSlotButton(int i){
 if(menuSaveSlotCount()>4)return {380,300.f+i*82,680,77};
 return {380,300.f+i*100,680,88};
}
Rectangle menuDifficultyButton(int i){return {371,311.f+i*125,698,108};}
Rectangle menuOption(int i){return {395,307.f+i*67,650,51};}
Rectangle menuScreenChoice(bool fullscreen){return {fullscreen?852.f:660.f,menuOption(2).y+7,184,37};}
Rectangle menuConfirmButton(int i){return {405.f+i*325,532,305,58};}
Rectangle menuExitButton(int i){return {478,397.f+i*78,484,58};}
void menuHomeAction(int index){
#ifndef EMBERFALL_PLAYER_BUILD
 if(welcome&&index==5){openDeveloperMenu();return;}
#endif
 if(welcome){if(index==0){naming::value.clear();menuPageTo(MenuPage::Difficulty);return;}if(index==1){menuPageTo(MenuPage::Load);refreshMenuSaves();return;}if(index==2)menuPageTo(MenuPage::Options);if(index==3)menuPageTo(MenuPage::Credits);if(index==4)menuPageTo(MenuPage::Exit);}
 else{if(index==0){openSaveMenu();return;}if(index==1){menuPageTo(MenuPage::Load);refreshMenuSaves();return;}if(index==2)menuPageTo(MenuPage::Options);if(index==3)menuPageTo(MenuPage::Exit);}
}
void activateMenuRow(int row){
 if(menuPage==MenuPage::Home){menuHomeAction(row);return;}
 if(menuPage==MenuPage::Difficulty){
  if(row==3)menuBack();
  else if(welcome&&row>=0&&row<3){
   naming::difficulty=Difficulty(row);naming::error.clear();menuPageTo(MenuPage::Name);
  }
  return;
 }
 if(menuPage==MenuPage::Name){
  if(row==1)menuBack();
  else if(!validHeroName(naming::value))naming::error="Wpisz imię złożone z 3–15 liter.";
  else if(welcome)menuNewGame(naming::difficulty,naming::value);
  return;
 }
 if(menuPage==MenuPage::Load||menuPage==MenuPage::Save){
  if(row==menuSaveSlotCount()){menuBack();return;}menuSlot=menuSlotAt(row);
  if(menuPage==MenuPage::Save){if(menuSaves[menuSlot].exists)menuPageTo(MenuPage::Overwrite);else menuSave();}
  else if(!menuSaves[menuSlot].valid)menuNotice=menuSaves[menuSlot].exists?menuSaves[menuSlot].error:"Ten slot jest pusty. Najpierw rozpocznij nową grę.";
  else if(welcome)menuLoad();else menuPageTo(MenuPage::ReplaceSession);
  return;
 }
 if(menuPage==MenuPage::Options){
  if(row==0)audioSystem.toggleMusic();
  if(row==1)audioSystem.toggleEffects();
  if(row==2)setFullScreen(!fullScreen());
  if(row==3)audioSystem.toggleMute();
  if(row==4)menuPageTo(MenuPage::Controls);
  if(row==5){menuPageTo(MenuPage::Graphics);menuSelection=int(graphicsQuality.settings.mode);}
  if(row==6)menuBack();
  return;
 }
 if(menuPage==MenuPage::Graphics){
  if(row==6)menuBack();else applyGraphicsChoice(row);
  return;
 }
 if(menuPage==MenuPage::Credits||menuPage==MenuPage::Controls){menuBack();return;}
 if(menuPage==MenuPage::Exit){
  if(welcome){if(row==0)exitRequested=true;else menuBack();}
  else if(row==0)menuReturnToTitle();
  else if(row==1)exitRequested=true;
  else menuBack();
  return;
 }
 if(row==1){menuBack();return;}
 if(menuPage==MenuPage::Overwrite)menuSave();
 else if(menuPage==MenuPage::ReplaceSession)menuLoad();
}
int menuRowCount(){
#ifndef EMBERFALL_PLAYER_BUILD
 if(welcome&&menuPage==MenuPage::Home)return 6;
#endif
 if(menuPage==MenuPage::Exit&&!welcome)return 3;
 switch(menuPage){case MenuPage::Home:return 5;case MenuPage::Difficulty:return 4;case MenuPage::Load:case MenuPage::Save:return menuSaveSlotCount()+1;case MenuPage::Options:case MenuPage::Graphics:return 7;case MenuPage::Credits:case MenuPage::Controls:return 1;default:return 2;}
}
Rectangle menuRowRect(int i){
 if(menuPage==MenuPage::Home)return !welcome&&i==4?menuBackButton():menuHomeButton(i);
 if(menuPage==MenuPage::Name)return {416.f+316*i,593,292,58};
 if(menuPage==MenuPage::Difficulty)return i==3?menuBackButton():menuDifficultyButton(i);
 if(menuPage==MenuPage::Load||menuPage==MenuPage::Save)return i==menuSaveSlotCount()?menuBackButton():menuSlotButton(i);
 if(menuPage==MenuPage::Options||menuPage==MenuPage::Graphics)return i==6?menuBackButton():menuOption(i);
 if(menuPage==MenuPage::Credits||menuPage==MenuPage::Controls)return menuBackButton();
 return menuPage==MenuPage::Exit&&!welcome?menuExitButton(i):menuConfirmButton(i);
}
// The two audio panels are mutually exclusive. Capture the slider that
// received the press and keep its identity until release or cancellation.
void dragMenuVolume(bool held){
 if(!held){audioDragging=-1;return;}
 if(audioDragging<0||audioDragging>1)return;
 float& value=audioDragging==0?audioSystem.musicVolume:audioSystem.effectsVolume;
 value=std::clamp((mouse.x-660)/280,0.f,1.f);
}
// Shared event dispatcher makes mouse and keyboard use precisely the same actions.
bool gameMenuEvent(bool escape,int vertical,bool accept,bool click,int horizontal=0){
 if(!gameMenuActive()){if(escape){openPauseMenu();return true;}return false;}
 if(escape){menuBack();return true;}
 if(menuPage==MenuPage::Name&&click&&inside(naming::inputBox)){menuSelection=0;return true;}
 if(click)audioDragging=-1;
 int count=menuRowCount();
 if(vertical){
  menuSelection=(menuSelection+vertical+count)%count;
  if(!menuRowEnabled(menuSelection))menuSelection=vertical>0?1:count-1;
 }
 if(menuPage==MenuPage::Options&&horizontal&&menuSelection<2){float& value=menuSelection==0?audioSystem.musicVolume:audioSystem.effectsVolume;value=std::clamp(value+horizontal*.05f,0.f,1.f);}
 if(menuPage==MenuPage::Options&&horizontal&&menuSelection==2)setFullScreen(horizontal>0);
 if(click){for(int i=0;i<count;i++)if(inside(menuRowRect(i))){
   if(!menuRowEnabled(i))return true;
   menuSelection=i;
   if(menuPage==MenuPage::Options&&i==2){
    if(inside(menuScreenChoice(false)))setFullScreen(false);
    if(inside(menuScreenChoice(true)))setFullScreen(true);
    return true;
   }
   if(menuPage==MenuPage::Options&&i<2&&mouse.x>=650&&mouse.x<=950){
    audioDragging=i;dragMenuVolume(true);return true;
   }
   if(menuPage==MenuPage::Options&&i<2&&mouse.x>=650)return true;
   if(menuPage==MenuPage::Home&&!welcome&&i==4)resumeFromMenu();else activateMenuRow(i);return true;}}
 if(accept){if(menuPage==MenuPage::Home&&!welcome&&menuSelection==4)resumeFromMenu();else activateMenuRow(menuSelection);}
 return true;
}
// Keyboard selection persists in the gaps. A hover starts only when the pointer
// actually enters a button, even when that row already has keyboard focus.
bool moveMenuPointer(){
 int target=-1;
 for(int i=0;i<menuRowCount();i++)if(menuRowEnabled(i)&&inside(menuRowRect(i))){
  menuSelection=target=i;
  if(menuPage==MenuPage::Options&&i==2)
   target=inside(menuScreenChoice(false))?menuRowCount():inside(menuScreenChoice(true))?menuRowCount()+1:-1;
  break;
 }
 const bool entered=target>=0&&target!=menuHoverTarget;
 menuHoverTarget=target;
 return paused&&!welcome&&entered;
}
bool menuInput(float dt){
 menuClock+=dt;
 if(!IsWindowFocused()){menuHoverTarget=-1;audioDragging=-1;if(!welcome&&!paused)openPauseMenu();return true;}
 // Escape belongs to the topmost dismissible panel. Required level-up
 // choices, the prologue and conversations can still be paused.
 if(!gameMenuActive()&&IsKeyPressed(KEY_ESCAPE)&&
    (help||audioOpen||towerPanelOpen||spellBookOpen||weaponWheelOpen||
     (!game.allocationRequired&&(statsOpen||skillsOpen))))return false;
 const auto delta=GetMouseDelta();
 if(gameMenuActive()&&audioDragging<0&&(delta.x!=0||delta.y!=0)&&moveMenuPointer())
  audioSystem.play(Cue::PauseHover);
 if(welcome&&menuPage==MenuPage::Name)naming::readKeys();
 bool handled=gameMenuEvent(IsKeyPressed(KEY_ESCAPE),(IsKeyPressed(KEY_DOWN)||IsKeyPressed(KEY_TAB))?1:IsKeyPressed(KEY_UP)?-1:0,IsKeyPressed(KEY_ENTER)||IsKeyPressed(KEY_KP_ENTER),IsMouseButtonPressed(MOUSE_BUTTON_LEFT),IsKeyPressed(KEY_RIGHT)?1:IsKeyPressed(KEY_LEFT)?-1:0);
 if(handled&&menuPage==MenuPage::Options)dragMenuVolume(IsMouseButtonDown(MOUSE_BUTTON_LEFT));
 return handled;
}
void menuButton(Rectangle r,const std::string& label,int row,bool enabled=true){
 if(welcome&&menuPage==MenuPage::Home){
  bool active=menuSelection==row;
  const float x=r.x,y=r.y,w=r.width,h=r.height,cy=y+h*.5f;
  if(active){
   DrawRectangleGradientH(int(x),int(y),int(w),int(h),rgb(113,81,39,201),rgb(62,60,39,81));
   for(float edge:{y,y+h-1})DrawRectangleGradientH(int(x),int(edge),int(w),1,Gold,Fade(Gold,.14f));
   line(x,y,x,cy-7,Gold,2);line(x,cy+7,x,y+h,Gold,2);
   menu_scene::insignia(6,x,cy,rgb(255,230,161));
   menu_scene::insignia(7,x+w-16,cy,Gold);
  }else{
   line(x+6,y+h+7,x+w-6,y+h+7,Fade(Gold,.17f));
  }
  menu_scene::insignia(row,x+32,cy,active?rgb(255,226,159):rgb(188,163,112));
  txt(label,x+64,y+17,23,active?rgb(255,237,196):rgb(226,228,215));
  return;
 }
 bool selected=menuSelection==row;panel(r,selected?rgb(44,52,49):rgb(20,29,32,244));
 uiFrameBorder(r,1,enabled&&selected?Gold:Line);
 if(selected&&enabled){rect(r.x,r.y,3,r.height,Gold);menu_scene::crystal(r.x+22,r.y+r.height*.5f,3,6,Gold);}
 center(label,r.x+r.width*.5f,r.y+r.height*.5f-12,22,enabled?selected?Gold:Text:Muted);
}
void menuHeading(const std::string& title,const std::string& subtitle){
 panel({320,158,800,626},rgb(15,24,29,250));uiFrameBorder({332,170,776,602},1,Fade(Gold,.3f));
 line(365,201,690,201,Fade(Gold,.65f));menu_scene::crystal(720,201,7,11,Gold);line(750,201,1075,201,Fade(Gold,.65f));
 center(title,720,221,32,Text,true);center(subtitle,720,268,16,Muted);
}
struct ControlBinding {const char* key;const char* action;};
constexpr ControlBinding expeditionControls[]={
 {"WSAD","Ruch"},{"Shift","Bieg (przytrzymaj)"},{"Spacja","Unik"},{"LPM","Atak / mocny atak po przytrzymaniu"},
 {"1–6","Wybierz poznany czar"},{"C / K","Rzuć czar / otwórz księgę"},{"Z / X / V","Użyj przypisanej umiejętności"},
 {"R / F","Wypij miksturę zdrowia / many"},{"Q","Koło wyboru broni"},{"E","Interakcja z pobliskim obiektem"},
 {"F5","Otwórz menu zapisu gry"}
};
constexpr ControlBinding interfaceControls[]={
 {"PPM","Otwórz ciało / użyj przedmiotu"},{"Trzymaj PPM","Blok tarczą (oprócz bossów)"},
 {"2× LPM","Zbierz łup / załóż wyposażenie"},
 {"2× LPM","Wybierz strzały w plecaku"},
 {"2× LPM","Kup / sprzedaj w sklepie"},{"LPM + ruch","Przeciągnij przedmiot"},
 {"U / P","Umiejętności / statystyki"},{"O","Dziennik wyprawy"},{"Esc","Pauza / powrót"},{"F1 / F2","Pomoc / głośność"},
 {"M / F11","Wyciszenie / tryb ekranu"},
#ifndef EMBERFALL_PLAYER_BUILD
 {"F3","Tryb deweloperski"},
#endif
};
void drawControlsColumn(float x,const char* heading,const ControlBinding* entries,int count){
 txt(heading,x,310,14,Gold,true);line(x,333,x+337,333,Fade(Gold,.45f));
 for(int i=0;i<count;i++){
  float y=340.f+i*30;
  rect(x,y,82,26,Card);center(entries[i].key,x+41,y+5,13,Gold);
  txt(entries[i].action,x+93,y+5,14,Text);
  line(x,y+28,x+337,y+28,Fade(Line,.65f));
 }
}
void drawDifficultyMenu(){
 menuHeading("POZIOM TRUDNOŚCI","Wybór wpływa na siłę wrogów, szansę na rzadki łup i ofertę Mirona.");
 const char* rewards[]={"Większa szansa na rzadki sprzęt z walk i skrzyń.",
                        "Standardowa szansa na rzadki sprzęt z walk i skrzyń.",
                        "Mniejsza szansa na rzadki sprzęt z walk i skrzyń."};
 for(int i=0;i<3;i++){
  const auto rules=difficultyRules(Difficulty(i));
  const auto r=menuDifficultyButton(i);
  const bool active=menuSelection==i;
  const Color accent=active?Gold:Muted;
  panel(r,active?rgb(44,52,49):Card);
  uiFrameBorder(r,1,active?Gold:Line);
  if(active)rect(r.x,r.y,3,r.height,Gold);
  for(int n=0;n<=i;n++)menu_scene::crystal(r.x+96+(2*n-i)*9,r.y+32,4,7,accent);
  center(rules.name,r.x+96,r.y+51,25,active?Gold:Text,true);
  line(r.x+192,r.y+17,r.x+192,r.y+91,Fade(accent,.48f));
  txt(TextFormat("Życie %d%%    ·    Obrona %d%%    ·    Obrażenia %d%%",
                 rules.healthPercent,rules.defensePercent,rules.damagePercent),r.x+217,r.y+25,19,Text);
  txt(rewards[i],r.x+217,r.y+61,17,active?Text:Muted);
 }
 menuButton(menuBackButton(),"Wstecz · ESC",3);
}
void drawGameMenu(){
 if(!gameMenuActive())return;
 if(welcome){
  shadeScreen(rgb(6,12,21,menuPage==MenuPage::Home?8:95));
  DrawRectangleGradientH(-int(panelOrigin().x),-int(panelOrigin().y),580+int(panelOrigin().x),WorldH,rgb(5,13,23,80),rgb(5,13,23,0));
  if(menuPage==MenuPage::Home){
   menu_scene::title();
  }
 }else shadeScreen(rgb(5,12,19,211));
 if(menuPage==MenuPage::Home){
  Rectangle frame=welcome?Rectangle{906,164,444,608}:Rectangle{464,158,512,626};
  const float cx=frame.x+frame.width/2;
  if(welcome)menu_scene::border(frame);
  else{
   panel(frame,rgb(10,24,29,237));uiFrameBorder({frame.x+10,frame.y+10,frame.width-20,frame.height-20},1,Fade(Gold,.25f));
   menu_scene::crystal(cx,frame.y+38,5,9,Gold);
  }
  center(welcome?"OSTATNIA PIECZĘĆ":"CHWILA ODDECHU",cx,frame.y+62,welcome?26:29,Text,true);
  if(welcome)center("Twoja opowieść zaczyna się tutaj",cx,frame.y+100,16,Muted);
  const char* mainLabels[]={"Nowa gra","Wczytaj grę","Opcje","Twórcy","Wyjdź z gry"};
  const char* pauseLabels[]={"Zapisz grę","Wczytaj grę","Opcje","Wyjdź z gry"};
  for(int i=0;i<(welcome?5:4);i++)menuButton(menuHomeButton(i),welcome?mainLabels[i]:pauseLabels[i],i,menuRowEnabled(i));
#ifndef EMBERFALL_PLAYER_BUILD
  if(welcome)menuButton(menuHomeButton(5),"Tryb deweloperski",5);
#endif
  if(!welcome){
   center(std::string("Poziom trudności · ")+difficultyRules(game.difficulty).name,cx,655,21,Text);
   menuButton(menuBackButton(),"Wróć do gry · ESC",4);
  }
 }else if(menuPage==MenuPage::Difficulty){
  drawDifficultyMenu();
 }else if(menuPage==MenuPage::Name){
  menuHeading("IMIĘ BOHATERA","Pod tym imieniem poznają cię mieszkańcy pięciu krain.");
  const auto r=naming::inputBox;
  dialogue_portraits::draw(dialogue_portraits::Speaker::Wanderer,{673,303,94,94},Gold,{});
  for(int side:{-1,1}){
   line(720+side*72,350,720+side*249,350,Fade(Gold,.32f));
   menu_scene::crystal(720+side*262,350,3,6,Gold);
  }
  panel(r,rgb(9,19,23));uiFrameBorder(r,1,Fade(Gold,.68f));
  const auto& name=naming::value;
  float size=33;
  while(size>21&&textWidth(name,size,true)>r.width-46)size--;
  const float y=r.y+(r.height-size)*.5f;
  if(name.empty())center("Wpisz imię",720,y+3,24,Muted);
  else center(name,720,y,size,Text,true);
  const float x=name.empty()?720-textWidth("Wpisz imię",24)*.5f-6:720+textWidth(name,size,true)*.5f+4;
  if(std::fmod(menuClock,1.1f)<.69f)rect(x,r.y+21,2,32,Gold);
  txt("Od 3 do 15 liter, także polskich",r.x,508,17,Muted);
  txt(TextFormat("%d / 15",heroNameLength(name)),r.x+r.width-58,508,17,Gold);
  if(!naming::error.empty())center(naming::error,720,548,17,rgb(247,157,126));
  menuButton(menuRowRect(0),"Rozpocznij wyprawę",0,validHeroName(name));
  menuButton(menuRowRect(1),"Wstecz · ESC",1);
  center(std::string("Poziom trudności · ")+difficultyRules(naming::difficulty).name,720,691,17,Muted);
 }else if(menuPage==MenuPage::Load||menuPage==MenuPage::Save){
  bool save=menuPage==MenuPage::Save;
  menuHeading(save?"KRONIKA WYPRAWY":"POWRÓT DO KRONIKI",game.developerSession?"Oddzielne zapisy trybu deweloperskiego":
              save?"Wybierz miejsce zapisu wyprawy":"Wybierz zapisaną wyprawę");
  for(int i=0;i<menuSaveSlotCount();i++){auto r=menuSlotButton(i);const int slot=menuSlotAt(i);auto& s=menuSaves[slot];bool active=menuSelection==i;
   panel(r,active?rgb(40,50,47):Card);uiFrameBorder(r,1,active?Gold:Line);
   if(slot==EpilogueSlot)end_credits::gem({r.x+38,r.y+r.height*.5f},44,1);
   else if(slot==LegacySaveSlot)menu_scene::crystal(r.x+37,r.y+40,10,14,Gold);
   else txt("0"+std::to_string(i+1),r.x+20,r.y+22,30,Gold,true);
   std::string where=slot==EpilogueSlot&&s.valid?"Po finale · Wieża Eldrina":s.exists?s.location:"Pusty slot";
   if(s.valid)where=s.heroName+"  ·  "+where;
   float labelSize=22;
   while(labelSize>14&&textWidth(where,labelSize)>r.width-205)labelSize-=.5f;
   txt(where,r.x+87,r.y+15+(22-labelSize)*.5f,labelSize,s.valid||save?Text:Muted);
   if(s.valid){
    const char* mode=difficultyRules(s.difficulty).name;
    txt(mode,r.x+r.width-22-textWidth(mode,17),r.y+19,17,Gold);
   }
   const std::string detail=s.valid?"Poziom "+std::to_string(s.level)+"  ·  "+s.date+(s.backup?"  ·  kopia zapasowa":""):s.exists?"Plik zachowano na dysku":save?"Zapisz tutaj bieżącą wyprawę":"Brak zapisanej wyprawy";
   txt(slot==LegacySaveSlot?"Zapis ze starszej wersji · "+detail:detail,r.x+88,r.y+49,16,Muted);
  }menuButton(menuBackButton(),"Wstecz · ESC",menuSaveSlotCount());
 }else if(menuPage==MenuPage::Options){
  menuHeading("OPCJE","Dźwięk, obraz i sterowanie");
  const char* labels[]={"Muzyka","Efekty dźwiękowe","Tryb ekranu","Wycisz wszystko"};
  for(int i=0;i<4;i++){
   auto r=menuOption(i);panel(r,menuSelection==i?rgb(40,50,47):Card);
   uiFrameBorder(r,1,menuSelection==i?Gold:Line);
   txt(labels[i],r.x+15,r.y+14,19,Text);
   if(i<2){
    float v=i==0?audioSystem.musicVolume:audioSystem.effectsVolume;
    bool enabled=i==0?audioSystem.musicEnabled():audioSystem.effectsEnabled();
    Rectangle toggle{r.x+174,r.y+7,61,37};
    panel(toggle,inside(toggle)?Panel:Card);
    center(enabled?"WŁ.":"WYŁ.",toggle.x+toggle.width/2,toggle.y+10,14,enabled?Green:Text);
    rect(660,r.y+25,280,5,Line);rect(660,r.y+25,280*v,5,Gold);
    DrawCircleV({660+280*v,r.y+27},6,Text);txt(TextFormat("%d%%",int(v*100+.5f)),970,r.y+15,17,Gold);
   }else if(i==2){
    for(bool fullscreen:{false,true}){
     auto choice=menuScreenChoice(fullscreen);bool selected=fullscreen==fullScreen();
     panel(choice,selected?rgb(54,64,55):inside(choice)?Panel:Card);
     uiFrameBorder(choice,1,selected?Gold:Line);
     center(fullscreen?"Pełny ekran":"Okno",choice.x+choice.width/2,choice.y+8,17,selected?Gold:Text);
    }
   }else center(audioSystem.muted?"Włączone":"Wyłączone",874,r.y+16,17,Gold);
  }
  menuButton(menuOption(4),"Sterowanie",4);
  menuButton(menuOption(5),"Grafika",5);
  menuButton(menuBackButton(),"Gotowe · ESC",6);
 }else if(menuPage==MenuPage::Graphics){
  const char* names[]={"Automatyczna","Niska","Średnia","Wysoka","Ultra"};
  const char* hints[]={"Dopasowuje szczegóły do płynności gry","Proste cienie i lżejsze efekty",
    "Więcej szczegółów wody i cieni","Pełne cienie i szczegółowa woda","Pełne efekty i najdokładniejszy ruch roślin"};
  const int width=graphicsQuality.worldWidth(renderScale,graphicsQuality.scaleStep);
  const int percent=width?int(std::lround(100.f*width/(BaseWorldW*renderScale))):100;
  menuHeading("GRAFIKA",TextFormat("Jakość obrazu  ·  %s      Skala świata  ·  %d%%",names[int(graphicsQuality.active)],percent));
  for(int i=0;i<6;i++){
   const auto r=menuOption(i);
   const bool focus=menuSelection==i,chosen=int(graphicsQuality.settings.mode)==i;
   panel(r,focus?rgb(44,52,49):Card);uiFrameBorder(r,1,focus?Gold:Line);
   if(chosen)menu_scene::crystal(r.x+22,r.y+25,5,8,Green);
   if(i<5){
    txt(names[i],r.x+40,r.y+14,19,chosen?Green:focus?Gold:Text);
    txt(hints[i],r.x+232,r.y+16,16,Muted);
   }else{
    txt("Dynamiczna rozdzielczość świata",r.x+40,r.y+14,19,focus?Gold:Text);
    center(graphicsQuality.settings.dynamic?"Włączona":"Wyłączona",937,r.y+14,18,graphicsQuality.settings.dynamic?Green:Text);
   }
  }
  menuButton(menuBackButton(),"Wstecz · ESC",6);
 }else if(menuPage==MenuPage::Controls){
  menuHeading("STEROWANIE","");
  drawControlsColumn(365,"RUCH I WALKA",expeditionControls,int(std::size(expeditionControls)));
  drawControlsColumn(737,"PRZEDMIOTY I MENU",interfaceControls,int(std::size(interfaceControls)));
  menuButton(menuBackButton(),"Wstecz · ESC",0);
 }else if(menuPage==MenuPage::Credits){
  menuHeading("TWÓRCY","Ludzie i narzędzia, dzięki którym płonie żar");
  center("EMBERFALL — ECHA ZAPOMNIANYCH RUIN",720,325,23,Gold,true);
  center("Autorski projekt Amadeusza · realizacja z pomocą Codexa",720,373,20,Text);
  center("Grafika i animacja: Krita · Synfig Studio · Laigter",720,430,19,Text);
  center("Muzyka i dźwięk: LMMS · Csound · Audacity",720,466,19,Text);
  center("Silnik: raylib — Ramon Santamaria i współtwórcy",720,523,18,Muted);
  center("Cinzel — Natanael Gama  ·  Lato — Łukasz Dziedzic",720,558,17,Muted);
  center("Manrope — Mikhail Sharanda i współtwórcy",720,591,17,Muted);
  center("Pełne informacje o licencjach: LICENSES.md oraz assets/licenses",720,650,15,Gold);
  menuButton(menuBackButton(),"Wstecz · ESC",0);
 }else if(menuPage==MenuPage::Exit&&!welcome){
  menuHeading("ŻAR POCZEKA","Wybierz, jak zakończyć wyprawę");
  center("Niezapisany postęp bieżącej wyprawy zostanie utracony.",720,332,19,Text);
  menuButton(menuExitButton(0),"Wróć do menu głównego",0);
  menuButton(menuExitButton(1),"Zamknij grę",1);
  menuButton(menuExitButton(2),"Anuluj · ESC",2);
 }else{
  bool exiting=menuPage==MenuPage::Exit,overwriting=menuPage==MenuPage::Overwrite;
  menuHeading(exiting?"ŻAR POCZEKA":overwriting?"NADPISAĆ KRONIKĘ?":"WCZYTAĆ WYPRAWĘ?",exiting?"Zakończyć grę?":overwriting?"Slot "+std::to_string(menuSlot+1)+" zawiera już zapis":"Powrót do zapisanej wyprawy");
  center(welcome?"Do świata Emberfall możesz wrócić w każdej chwili.":overwriting?"Poprzedni zapis zachowamy jako kopię zapasową.":"Niezapisany postęp bieżącej wyprawy zostanie utracony.",720,399,19,Text);
  menuButton(menuConfirmButton(0),exiting?"Wyjdź z gry":overwriting?"Zapisz grę":"Wczytaj grę",0);
  menuButton(menuConfirmButton(1),"Anuluj · ESC",1);
 }
 if(!menuNotice.empty())center(menuNotice,720,805,16,Gold);
 const float bottom=H+panelOrigin().y;
 rect(-panelOrigin().x,bottom-54,viewWidth(),54,rgb(6,12,21,245));
 line(80,bottom-51,1360,bottom-51,Fade(Gold,.3f));
 txt("PIECZĘĆ POPIOŁU",82,bottom-33,14,Muted);center("↑ ↓ / TAB — wybierz    ·    ENTER / LPM — zatwierdź",720,bottom-33,14,Muted);txt("EMBERFALL",1259,bottom-33,14,Gold,true);
}
