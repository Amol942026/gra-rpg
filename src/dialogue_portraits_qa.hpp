#pragma once

inline bool runDialoguePortraitQA(const char* review){
 using namespace dialogue_portraits;
 const bool exportReview=review&&*review;
 const fs::path out=exportReview?fs::path(review):fs::path("qa-dialogue");
 fs::create_directories(out);
 std::ofstream log(out/"dialogue-tests.txt");bool passed=true;
 const auto check=[&](bool ok,const char* text){log<<(ok?"PASS: ":"FAIL: ")<<text<<'\n';passed&=ok;log.flush();};
 check(IsWindowHidden()&&!audioSystem.available,"portrait QA runs hidden and silent");
 check(ready(),"one padded atlas and the live lip deformation shader load");
 if(!ready())return false;
 constexpr std::string_view phrase="Pamiętaj o łuku, Wędrowcze.";
 check(story_speech::visible("Łódź",story_speech::GlyphTime*1.01f)=="Ł"&&
       story_speech::visible(phrase,story_speech::duration(phrase))==phrase,
       "typewriter shows whole Polish letters and ends on the complete line");
 check(story_speech::visible("A, o",.12f)=="A,"&&
       pose("A, o",.128f,false).x<.02f,"comma pauses both the typewriter and mouth");
 check(pose(phrase,.32f,true).x==0&&pose(phrase,story_speech::duration(phrase),false).x==0,
       "skip text and the end of the line immediately return to the original closed portrait");
 float open=0,rounded=0,spread=0;int closedBetween=0;
 for(int i=1;i<200;++i){
  const float time=i/120.f;
  const Vector4 a=pose(phrase,time,false);
  open=std::max(open,a.x);rounded=std::min(rounded,a.y);spread=std::max(spread,a.y);
  closedBetween+=a.x<.065f&&time>.18f&&time<.96f;
 }
 check(open>.66f&&rounded<-.08f&&spread>.045f&&closedBetween>5,
       "Polish vowels, rounded lips, horizontally spread lips and brief closures all appear");

 const float oldScale=renderScale;
 prepareCanvas(1.f);mouse={-1000,-1000};hovered={};
 const auto grab=[](){
  prepareLiveWorld();renderScene();
  Image buf=LoadImageFromTexture(canvas.texture);if(buf.data)ImageFlipVertical(&buf);
  return buf;
 };
 const auto save=[&](Image frame,Rectangle crop,const fs::path& path){
  if(!frame.data)return false;
  ImageCrop(&frame,crop);
  const bool ok=ExportImage(frame,path.string().c_str());UnloadImage(frame);return ok;
 };
 const auto selectPeak=[](std::string_view text){
  float value=0,at=0;
  for(int i=16;i<180;++i){
   const float clock=i/90.f;const auto mouth=pose(text,clock,false);
   if(mouth.x>value){at=clock;value=mouth.x;}
  }
  return at;
 };
 const auto compare=[&](Image a,Image b,Rectangle frame,Speaker speaker){
  int movement=0,elsewhere=0;
  if(a.data&&b.data){
   const auto region=imageRect(frame);
   const auto seam=LipSeams[int(speaker)];
   for(int y=int(region.y)+2;y<int(region.y+region.height)-2;++y){
    for(int x=int(region.x)+2;x<int(region.x+region.width)-2;++x){
     const auto first=GetImageColor(a,x,y),second=GetImageColor(b,x,y);
     const int diff=std::abs(first.r-second.r)+std::abs(first.g-second.g)+std::abs(first.b-second.b);
     if(diff<=8)continue;
     const float u=(x+.5f-region.x)/region.width,v=(y+.5f-region.y)/region.height;
     if(std::abs(u-seam.x)<seam.z*1.75f&&std::abs(v-seam.y)<.109f)++movement;
     else ++elsewhere;
    }
   }
  }
  for(auto image:{a,b})if(image.data)UnloadImage(image);
  log<<"Changed portrait pixels in and out of the lip region: "<<movement<<", "<<elsewhere<<'\n';
  return movement>(speaker==Speaker::Miron?10:48)&&elsewhere==0;
 };

 game=Game(12593);startIntro();intro.enter(IntroPhase::Dialogue);intro.time=2.6f;
 intro.age=selectPeak(intro.current().text);
 Image speaking=grab();
 if(exportReview)check(save(ImageCopy(speaking),introDialogueBox(),out/"Eldrin-prolog.png"),"export the prologue panel from the game");
 introAction(true,false,0);
 check(intro.textComplete()&&compare(speaking,grab(),storyPortraitFrame(),Speaker::Eldrin),
       "Eldrin's lips move while typing and close on reveal; the rest of the portrait is stable");
 introAction(true,false,0);
 check(intro.line==1&&!intro.current().mage&&!intro.textComplete(),"advance switches to the Wanderer's speaking turn");
 intro.age=selectPeak(intro.current().text);
 speaking=grab();
 if(exportReview)check(save(ImageCopy(speaking),introDialogueBox(),out/"Wedrowiec-prolog.png"),"export the Wanderer's prologue turn");
 intro.revealed=true;
 check(compare(speaking,grab(),storyPortraitFrame(),Speaker::Wanderer),"the Wanderer speaks with his own face and mouth placement");

 intro={};game.enterMageTower();game.player={12,12};game.messageTime=0;
 check(talkToMage(),"opening a normal tower conversation reaches the portrait renderer");
 if(exportReview&&towerStory.active()){
  const auto folder=out/"dialog-klatki";fs::create_directories(folder);
  double start=GetTime();bool written=true;
  for(int i=0;i<78&&written;++i){
   towerStory.age=i/26.f;
   written=save(grab(),introDialogueBox(),folder/TextFormat("%03d.png",i));
  }
  log<<"Render dialog-klatki seconds: "<<GetTime()-start<<'\n';
  check(written,"export the playable tower conversation with moving mouth and typewriter text");
 }

 towerStory={};game.towerFloor=MerchantFloor;game.player=MerchantPosition+V{-1,0};
 check(nearestTowerInteraction()&&towerPanelOpen&&merchantGreetingAge==0,"opening Miron's shop starts its greeting in the existing trade panel");
 merchantGreetingAge=selectPeak(mironGreeting(game));
 speaking=grab();
 if(exportReview)check(save(ImageCopy(speaking),{98,110,1244,102},out/"Miron-powitanie.png"),"export Miron from the actual shop");
 merchantGreetingAge=story_speech::duration(mironGreeting(game));
 check(compare(speaking,grab(),merchantPortraitFrame(),Speaker::Miron),"Miron's greeting moves the lips and leaves the rest of the portrait fixed");
 closeTowerPanel();clearStoryMenus();intro={};towerStory={};game=Game{};
 prepareCanvas(oldScale);
 return passed;
}
