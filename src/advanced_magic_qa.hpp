#pragma once
// Run with the progression suite in the hidden, silent QA session only.
bool runAdvancedMagicQA(const fs::path& output){
 fs::create_directories(output);
 std::ofstream log(output/"spell-tests.txt");
 int checks=0,failures=0,frames=0;
 double seconds=0;
 auto check=[&](bool ok,const char* label){
  checks++;failures+=!ok;log<<(ok?"PASS: ":"FAIL: ")<<label<<'\n';log.flush();
 };
 auto point=[](Rectangle r){mouse={r.x+r.width*.5f,r.y+r.height*.5f};};
 auto capture=[&](const char* file){
  const double start=GetTime();
  renderScene();
  auto image=LoadImageFromTexture(canvas.texture);
  seconds+=GetTime()-start;frames++;
  ImageFlipVertical(&image);
  if(file)check(ExportImage(image,(output/file).string().c_str()),file);
  return image;
 };
 auto save=[&](const char* file){UnloadImage(capture(file));};
 auto reset=[]{
  game=Game(19334);intro={};towerStory={};clearStoryMenus();clearTransientUi();
  welcome=paused=developerActive=developerMenuOpen=spellLessonOpen=false;mouse={};
  game.messageTime=0;
 };
 prepareCanvas(1);reset();
 check(spell_art::atlas.id&&spell_art::advanced.id&&spell_art::field.id&&spell_art::field.mipmaps>1&&
       spell_art::storm.id&&spell_art::storm.mipmaps>1&&
       spell_art::burst.id&&spell_art::burst.mipmaps>1,"spell textures and VFX mip maps loaded");
 openSpellBook();
 for(int i=3;i<6;i++){
  point(spellConfirm(i));clickProgression();
  check(spellBookOpen&&!game.learnedSpells,"ordinary spell book cannot grant a lesson");
 }
 point(spellBookClose());clickProgression();
 game.bossDead=true;game.collectedFragments=1;game.enterMageTower();game.dawnQuest=DawnQuest::AtTower;
 game.player=MagePosition+V{-1.4f,0};game.gold=22000;
 check(talkToMage(),"first guardian defeated, talk to Eldrin");
 for(int n=0;n<200&&towerStory.phase!=TowerPhase::Choice;n++)towerAction(true,false,.1f);
 point(mageLessonButton());
 check(clickMageTravelChoice()&&spellBookOpen&&spellLessonOpen,"Eldrin offers paid lessons");
 mouse={};save("eldrin.png");
 for(int i=0;i<int(Spells.size());i++){
  const auto gold=game.goldBalance();
  point(spellChoice(i));clickProgression();
  check(game.goldBalance()==gold,"click outside the lesson button does not spend gold");
  point(spellConfirm(i));clickProgression();
  check(game.knowsSpell(Spell(i+1))&&game.goldBalance()==gold-Spells[i].price,"real button grants one paid lesson");
 }
 const auto learned=game.learnedSpells;
 check(learned==AllSpells,"all spells learned");
 point(spellBookClose());clickProgression();
 auto field=[&]{
  reset();game.learnedSpells=learned;game.player={15,15};
  game.props.clear();game.enemies.clear();game.ground.clear();game.mana=game.maxMana();
 };
 auto select=[&](Spell spell){
  openSpellBook();point(spellChoice(int(spell)-1));clickProgression();
  check(!spellBookOpen&&game.selectedSpell==spell,"K selection");
 };
 field();openSpellBook();save("ksiega.png");
 point(spellBookClose());clickProgression();
 Image sample=GenImageColor(750,242,BLACK);
 auto tile=[&](const char* file,Vector2 p,int x,int width){
  auto image=capture(file);
  Rectangle from={std::round(p.x)-width*.5f,std::round(p.y)-(x==0?157:151),float(width),242};
  ImageDraw(&sample,image,from,{float(x),0,float(width),242},WHITE);
  UnloadImage(image);
 };
 select(Spell::FireRain);
 const V target=game.player+V{2.8f,-2.8f};
 const auto p=screen(target);
 mouse={WorldW+10.f,420};
 check(!castGameplaySpell()&&game.mana==game.maxMana(),"no rain on HUD");
 mouse=p;save("cel.png");
 check(castGameplaySpell()&&distance(game.rain.center,target)<.06f,"C places rain on pointed ground");
 mouse={};
 for(int wave=0;wave<RainWaves;wave++){
  const float age=float(rainHitTime(wave));
  const auto main=advanced_magic_art::strike(wave,0,age);
  check(main.dt==0&&std::abs(main.p.x-p.x)<3&&std::abs(main.p.y-p.y)<3,"central meteor lands on target at damage time");
  int early=0,late=0;
  for(int i=1;i<advanced_magic_art::RainSites;i++){
   const float dt=advanced_magic_art::strike(wave,i,age).dt;
   early+=dt>0&&dt<.12f;late+=dt<0&&dt>-.12f;
  }
  check(early==3&&late==3,"satellite impacts bracket the main strike within the same wave");
 }
 auto last=storm_motion::at(storm_motion::Meteor,0);
 bool falling=true;
 for(int i=1;i<=128;i++){
  const auto key=storm_motion::at(storm_motion::Meteor,i/128.f);
  falling&=key.up<last.up&&key.up>=0;
  last=key;
 }
 check(falling&&last.up==0&&last.x==0,"meteor tip reaches ground without drifting or reversing");
 for(auto clip:{storm_motion::BurstCore,storm_motion::FlameCurl,storm_motion::HeatRing,storm_motion::AshCloud}){
  const auto peak=storm_motion::at(clip,.28f),end=storm_motion::at(clip,1);
  check(peak.alpha>.30f&&peak.size>50&&end.alpha==0,"impact layer expands and fades fully");
 }
 game.advanceAdvancedMagic(.464f);
 tile("deszcz.png",p,0,390);
 game.advanceAdvancedMagic(.127f);save("uderzenie.png");
 for(int i=0;i<2;i++){
  field();const auto spell=i?Spell::Fury:Spell::StoneSkin;
  select(spell);mouse={};
  check(castGameplaySpell()&&game.enchantmentTime(spell)==15,"C casts enchantment without a target");
  for(int n=0;n<29;n++)game.update(1.f/60,{},false);
  check(game.enchantmentTime(spell)<14.6&&game.enchantmentTime(spell)>14.5&&shrine_art::overTimer({60,shrine_art::timerArea(0).y+14}),"active HUD timer follows game clock");
  tile(i?"furia.png":"skora.png",screen(game.player),390+i*180,180);
 }
 check(ExportImage(sample,(output/"czary.png").string().c_str()),"export spell effects");
 UnloadImage(sample);
 select(Spell::StoneSkin);mouse={};
 check(castGameplaySpell()&&shrine_art::overTimer({60,shrine_art::timerArea(1).y+14}),"both enchantments stay visible");
 save("obie-premie.png");
 openSpellBook();save("odnowienia.png");
 point(spellBookClose());clickProgression();
 for(int n=0;n<36;n++)game.update(1.f/60,{},false);
 const auto victim=game.player+V{1.15f,-1.15f};
 game.enemies.push_back({81,0,victim,victim,500,500});
 game.hit(game.enemies.back(),25);
 check(game.combatImpacts.back().fury&&game.enemies.back().hp==470,"Fury strike is visible and gains 20 percent damage");
 game.combatImpacts.back().life-=.075f;save("pazury.png");
 // One strip of actual gameplay with a shared clock, no labels or extra HUD.
 constexpr int Count=90;
 std::vector<Image> film(Count);
 for(auto& image:film)image=GenImageColor(750,242,BLACK);
 for(int col=0;col<3;col++){
  field();select(Spell(int(Spell::FireRain)+col));
  mouse=col==0?p:Vector2{};
  check(castGameplaySpell(),"start cast for native gameplay preview");
  mouse={};
  const auto pos=col==0?p:screen(game.player);
  const int width=col==0?390:180,x=col==0?0:390+(col-1)*180;
  const Rectangle clip={std::round(pos.x)-width*.5f,std::round(pos.y)-(col==0?153:151),float(width),242};
  for(auto& panel:film){
   game.update(1.f/30,{},false);
   auto frame=capture(nullptr);
   ImageDraw(&panel,frame,clip,{float(x),0,float(width),242},WHITE);
   UnloadImage(frame);
  }
  check(col==0?!game.rain.waveDamage:game.enchantmentTime(game.selectedSpell)>11.99,"preview advances on active gameplay time");
 }
 fs::create_directories(output/"frames");
 bool complete=true;
 for(int n=0;n<Count;n++){
  const auto path=output/"frames"/TextFormat("cast-%03d.png",n);
  complete&=ExportImage(film[n],path.string().c_str());
  UnloadImage(film[n]);
 }
 check(complete,"all preview frames exported");
 field();game.activateField(WorldLocation::Desert);game.player=DesertArrival;
 game.enemies.clear();game.props.clear();
 check(game.chooseSpell(Spell::FireRain)&&game.spell({2.8f,-2.8f}),"cast rain on bright terrain");
 game.mana=game.maxMana();
 check(game.chooseSpell(Spell::Fury)&&game.spell(),"activate fury during rain");
 game.advanceAdvancedMagic(.59f);save("piasek.png");
 game.advanceAdvancedMagic(14.42f);
 check(!game.rain.waveDamage&&game.enchantmentTime(Spell::Fury)==0,"both effects finish on gameplay time");
 reset();
 log<<"Render + readback ("<<frames<<" frames): "<<seconds<<" s\nChecks: "<<checks<<"; failures: "<<failures<<'\n';
 return !failures;
}
