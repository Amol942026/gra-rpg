#define main emberfallApplicationMain
#include "../src/main.cpp"
#undef main
#include <iostream>
int main(int argc,char** argv){
 if(argc!=4||std::string(argv[1])!="--no-audio"||std::string(argv[3])!="--background-test")return 3;
 fs::current_path(fs::absolute(argv[0]).parent_path());fs::path root=argv[2];if(fs::exists(root))return 4;fs::create_directories(root);
 SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN|FLAG_WINDOW_ALWAYS_RUN);sync_present::useOpenGL();InitWindow(W,H,"Hidden Emberfall dialogue QA");if(!IsWindowReady())return 5;
 audioSystem.init(false,false);makeArt();fallen_art::init();desert_art::make();sand_prison::make();initHoverArt();makeSkillArt();makeTowerRoomArt();tower_stairs::make();tower_furniture::make();dialogue_portraits::load();prepareCanvas(1);
 int checks=0,failures=0,totalLines=0,shots=0;double renderSeconds=0;std::ofstream report(root/"checks.txt"),transcript(root/"dialogues.txt");
 auto check=[&](bool ok,const std::string& name){checks++;failures+=!ok;report<<(ok?"PASS ":"FAIL ")<<name<<'\n';report.flush();};
 auto shot=[&](const std::string& name){
  auto path=root/(name+".png");const auto start=GetTime();renderScene();saveTexture(canvas,path.string());
  renderSeconds+=GetTime()-start;shots++;check(fs::exists(path)&&fs::file_size(path)>0,name+" rendered");
 };
 auto reset=[&](int parts,bool missingDesert=false,bool missingVolcano=false){
  game=Game{};game.bossDead=parts>=1;game.collectedFragments=parts;game.dawnQuest=DawnQuest::AtTower;game.enterMageTower();game.player=MagePosition+V{1,1};game.desertBossDead=parts>=2||missingDesert;game.volcanoBossDead=parts>=3||missingVolcano;
  if(missingDesert){Enemy e{DesertBossId,DesertBossType,DesertBossHome,DesertBossHome,0,100};e.alive=false;e.loot[4]=item(Kind::DawnShard);game.desertState.enemies.push_back(e);}
  if(missingVolcano){Enemy e{VolcanoBossId,VolcanoBossType,VolcanoBossHome,VolcanoBossHome,0,100};e.alive=false;e.loot[4]=item(Kind::DawnShard);game.volcanoState.enemies.push_back(e);}
  intro={};towerStory={};clearTransientUi();welcome=paused=help=false;game.messageTime=0;mouse={0,0};
 };
 enum Scenario {Return=1,Visited=2,Steps=4,Gate=8,OwlFree=16,MissingDesert=32,MissingVolcano=64,MissingMarsh=128,Oasis=256};
 struct Case{const char* name;StoryDialogueView view;int parts,flags=0;};
 const Case cases[]={
  {"intro",storyDialogue(IntroDialogue),0},
  {"forest-return",storyDialogue(TowerReturnDialogue),1,Return},
  {"desert-route",storyDialogue(TowerTalkDialogue),1},
  {"desert-guide",storyDialogue(DesertRevisitTalk),1,Visited},
  {"desert-return",storyDialogue(DesertReturnDialogue),2,Return},
  {"desert-revisit",storyDialogue(DesertCompletedTalk),2,Oasis},
  {"volcano-route",storyDialogue(VolcanoTalkDialogue),2},
  {"volcano-guide",storyDialogue(VolcanoRevisitTalk),2,Visited},
  {"volcano-return",storyDialogue(VolcanoReturnDialogue),3,Return},
  {"after-three",storyDialogue(VolcanoCompletedTalk),3},
  {"marsh-guide",storyDialogue(MarshRevisitTalk),3,Visited},
  {"marsh-return",storyDialogue(MarshReturnDialogue),4,Return},
  {"ridge-route",storyDialogue(MarshCompletedTalk),4},
  {"ridge-stairs",storyDialogue(RidgeStairsTalk),4,Visited},
  {"ridge-gate",storyDialogue(RidgeGateTalk),4,Steps},
  {"ridge-owl",storyDialogue(RidgeOwlTalk),4,Gate},
  {"ridge-shard-pending",storyDialogue(RidgeShardPendingTalk),4,OwlFree},
  {"ridge-return",storyDialogue(RidgeReturnDialogue),5,Return},
  {"epilogue",storyDialogue(RidgeCompletedTalk),5},
  {"desert-shard-pending",storyDialogue(DesertShardPendingTalk),1,MissingDesert},
  {"volcano-shard-pending",storyDialogue(VolcanoShardPendingTalk),2,MissingVolcano},
  {"marsh-shard-pending",storyDialogue(MarshShardPendingTalk),3,MissingMarsh},
  {"volcano-return-skipped-desert",storyDialogue(VolcanoReturnMissingDesertDialogue),3,Return|MissingDesert},
  {"skipped-desert-revisit",storyDialogue(VolcanoMissingDesertTalk),3,MissingDesert},
  {"desert-and-volcano",storyDialogue(DesertAndVolcanoPendingTalk),1,MissingDesert|MissingVolcano},
  {"desert-after-varkhor",storyDialogue(DesertReturnAfterVarkhorDialogue),2,Return|MissingVolcano},
  {"desert-and-marsh",storyDialogue(DesertAndMarshPendingTalk),3,MissingDesert|MissingMarsh},
  {"marsh-return-skipped-desert",storyDialogue(MarshReturnMissingDesertDialogue),4,Return|MissingDesert},
  {"marsh-skipped-desert",storyDialogue(MarshMissingDesertTalk),4,MissingDesert}
 };
 check(IsWindowHidden()&&!audioSystem.available,"all actual renderer diagnostics remain hidden with no audio device");
 check(dialogue_portraits::ready(),"dialogue portraits loaded");
 for(const auto& c:cases){
  const int flags=c.flags;
  reset(c.parts,flags&MissingDesert,flags&MissingVolcano);transcript<<"\n=== "<<c.name<<" ===\n";
  if(flags&MissingMarsh){
   Enemy e{45000,BellKeeper,marsh::Guardian,marsh::Guardian,0,100};e.alive=false;
   e.loot[QuestLootSlot]=item(Kind::DawnShard);game.marshBossDead=true;game.marshState.enemies.push_back(e);
  }
  if(flags&Oasis)game.desertBossDead=false;
  if(flags&Visited){
   if(c.parts==1)game.desertCreated=true;
   if(c.parts==2)game.volcanoCreated=true;
   if(c.parts==3)game.marshCreated=true;
  }
  if(c.parts==4){
   game.ridgeCreated=(flags&(Visited|Steps|Gate|OwlFree))!=0;
   game.ridgeLight.steps=(flags&(Steps|Gate|OwlFree))!=0;
   game.ridgeLight.gate=(flags&(Gate|OwlFree))!=0;game.owlFreed=flags&OwlFree;
  }
  if(c.parts==0){game=Game{};intro.begin();intro.enter(IntroPhase::Dialogue);}
  else if(flags&Return){
   game.towerReturnPending=true;startTowerReturn();towerStory.enter(TowerPhase::Dialogue);
  }else check(talkToMage(),std::string(c.name)+" starts via the NPC");
  const auto selected=c.parts==0?storyDialogue(IntroDialogue):towerStory.dialogue();
  check(selected.lines==c.view.lines&&selected.size==c.view.size,std::string(c.name)+" selects the intended current-game dialogue");
  if(selected.lines!=c.view.lines)continue;
  for(size_t index=0;index<c.view.size;index++){
   const auto& line=c.view.lines[index];totalLines++;auto rows=storyRows(line.text,StoryTextWidth,21);
   const float bottom=718+(rows.size()-1)*27.f+21;
   bool fits=!rows.empty()&&bottom<=std::min(811.f,introNextButton().y)-3;
   for(const auto& row:rows)fits&=textWidth(row,21)<=StoryTextWidth;
   if(towerStory.finale()){
    std::istringstream caption(line.text);std::string row;int count=0;
    fits=true;
    while(std::getline(caption,row)){
     fits&=textWidth(row,dawn_finale::TextSize)<=dawn_finale::CaptionWidth;
     ++count;
    }
    fits&=count>=1&&count<=2;
    towerStory.age=towerStory.readingTime()-.1f;
    towerStory.time+=towerStory.age;
   }
   check(fits,std::string(c.name)+" line "+std::to_string(index)+" fits the actual portrait and controls");
   check(storyPrefix(line.text,storyGlyphCount(line.text))==line.text,std::string(c.name)+" preserves all UTF-8 characters");
   check(story_speech::visible(line.text,story_speech::duration(line.text))==line.text,std::string(c.name)+" reveals the entire spoken line");
   transcript<<(line.mage?"Eldrin: ":"Wędrowiec: ")<<line.text<<"\n";
   if(c.parts==0){intro.line=index;intro.revealed=true;}else {towerStory.line=index;towerStory.revealed=true;}
   shot(std::string(c.name)+"-"+std::to_string(index));
  }
  if(c.parts>0&&!(flags&Return)){
   check(textWidth(dawnQuestHint(game),11)<=journalRect().width-2*JournalPadding,std::string(c.name)+" journal hint fits the gameplay panel");
   towerStory.nextLine();
   check(towerStory.phase==TowerPhase::Choice,std::string(c.name)+" reaches the choice panel");
   if(!towerStory.offerRidge){
    auto rows=storyRows(mageTravelDescription(game,towerStory.offerVolcano),680,20);
    const float top=towerStory.offerMarsh?306:321,bottom=towerStory.offerMarsh?marshTravelButton().y:towerStory.offerVolcano?402:443;
    check(top+(rows.size()-1)*30+20<bottom,std::string(c.name)+" travel hint clears the controls");
   }
   check(game.spellLessonsUnlocked(),std::string(c.name)+" lessons remain available in the travel panel");
   shot(std::string(c.name)+"-choice");
  }
 }
 for(int parts:{1,2,3,4,5}){
  reset(parts);check(talkToMage(),"actual friendly-NPC callback starts the conversation");
  if(parts==3)check(towerStory.dialogue().lines==VolcanoCompletedTalk.data()&&towerStory.current().mage,"repeat NPC greeting after Varkhor does not replay the hero's victory announcement");
  float age=towerStory.age;towerAction(true,false,.05f,false);check(towerStory.age==age&&towerStory.line==0,"unfocused dialogue ignores input and pauses its clock");
  for(int frame=0;frame<100&&towerStory.phase==TowerPhase::Dialogue;frame++)towerAction(true,false,.2f,true);
  check(towerStory.phase==TowerPhase::Choice,"real dialogue advances to travel choices");
  auto rows=storyRows(mageTravelDescription(game,towerStory.offerVolcano),680,20);check(rows.size()<=3,"contextual travel description fits above fragment count and buttons");
  shot("travel-choice-"+std::to_string(parts));V before=game.player;Rectangle stay=desertStayButton();mouse={stay.x+10,stay.y+10};
  check(clickMageTravelChoice()&&!towerStory.active()&&distance(before,game.player)==0,"stay choice returns to tower control without teleporting");
 }
 reset(3);talkToMage();for(int frame=0;frame<100&&towerStory.phase==TowerPhase::Dialogue;frame++)towerAction(true,false,.2f,true);
 Rectangle button=desertTravelButton();mouse={button.x+20,button.y+20};check(clickMageTravelChoice(),"real travel choice starts the selected route");
 for(int frame=0;frame<180;frame++)towerAction(false,false,1.f/60,true);
 check(game.inDesert()&&!towerStory.active(),"travel after repeat dialogue still reaches the selected realm");
 for(int parts:{1,2,3,4,5}){
  reset(parts);
  check(textWidth(towerConstellationHint(game),18)<760,"the telescope caption fits at this stage");
  for(int page=0;page<3;page++){
   check(storyRows(towerChronicleText(page,game),743,19).size()<=6,"chronicle page fits its actual text area at each milestone");
  }
 }
 const WorldLocation regions[]={WorldLocation::Forest,WorldLocation::Desert,WorldLocation::Volcano,WorldLocation::Swamp,WorldLocation::Ridge};
 for(int i=0;i<6;i++){
  reset(i==5?5:std::max(1,i));game.fieldLocation=regions[std::min(i,4)];
  game.towerFloor=2;game.player=MerchantPosition;
  const auto& objects=towerFurnishings(game.towerFloor);
  for(int j=0;j<int(objects.size());j++)if(objects[j].type==MerchantObjectType)towerPanelObject=j;
  towerPanelOpen=true;openMerchantSelection();
  const auto greeting=mironGreeting(game);merchantGreetingAge=story_speech::duration(greeting);
  check(textWidth(greeting,18)<=605&&story_speech::visible(greeting,merchantGreetingAge)==greeting,"Miron's full greeting fits before the gold counter");
  transcript<<"\n=== shop-"<<i<<" ===\nMiron: "<<greeting<<"\n";shot("miron-"+std::to_string(i));
  closeTowerPanel();
 }
 reset(3);for(int floor=0;floor<TowerFloorCount;floor++){
  game.towerFloor=floor;const auto& objects=towerFurnishings(floor);
  for(int index=0;index<int(objects.size());index++)if(objects[index].type==6||objects[index].type==10||objects[index].type==12){
   towerPanelOpen=true;towerPanelObject=index;for(int page=0;page<3;page++){towerPage=page;shot("lore-"+std::to_string(floor)+"-"+std::to_string(objects[index].type)+"-"+std::to_string(page));}towerPanelOpen=false;
  }
 }
 for(float scale:{.8f,1.5f}){
  SetWindowSize(int(W*scale),int(H*scale));prepareCanvas(scale);reset(3);towerStory.beginTalk(true,3,true);towerStory.revealed=true;shot("repeat-scale-"+std::to_string(int(scale*100)));check(IsWindowHidden(),"resizing the diagnostic never restores or focuses its window");
 }
 constexpr size_t conversations=sizeof(cases)/sizeof(cases[0]);
 check(conversations==29&&totalLines==117,"all current dialogue variants and their lines were rendered");
 check(IsWindowHidden()&&!audioSystem.available,"dialogue capture finished hidden and silent");
 std::ofstream summary(root/"summary.json");summary<<"{\"status\":\""<<(failures?"FAIL":"PASS")<<"\",\"checks\":"<<checks<<",\"failures\":"<<failures<<",\"conversations\":"<<conversations<<",\"rendered_lines\":"<<totalLines<<",\"shop_greetings\":6,\"shots\":"<<shots<<",\"render_readback_export_seconds\":"<<renderSeconds<<",\"hidden\":true,\"audio_opened\":false,\"source\":\"current-game\",\"native_articy_modified\":false}";
 std::cout<<"Dialogue QA: "<<checks<<" checks, "<<failures<<" failures\n";audioSystem.shutdown();CloseWindow();return failures?2:0;
}
