#pragma once
bool runCriticalHealingQA(){
 fs::create_directories("qa-v30");std::ofstream report("qa-v30/combat-tests.txt");int checks=0,failures=0;
 auto check=[&](bool ok,const char* label){checks++;failures+=!ok;report<<(ok?"PASS: ":"FAIL: ")<<label<<'\n';report.flush();};
 auto reset=[](){game=Game{};game.props.clear();game.enemies.clear();game.forage.clear();game.ground.clear();game.player={15,15};game.messageTime=0;intro={};towerStory={};developerActive=developerMenuOpen=towerPanelOpen=welcome=help=paused=audioOpen=statsOpen=skillsOpen=spellBookOpen=weaponWheelOpen=false;statDraft={};skillDraft={};draftForLevel=skillDraftLevel=-1;dragging={};mouse={0,0};};
 auto point=[](Rectangle box){mouse={box.x+box.width/2,box.y+box.height/2};};
 auto seed=[](bool wanted){for(unsigned s=0;s<1000;s++){std::mt19937 rng(s);if((std::uniform_int_distribution<int>(1,100)(rng)<=CriticalChancePercent)==wanted){game.combatRng.seed(s);return;}}};
 auto shot=[](const char* name){std::string path=std::string("qa-v30/")+name+".png";renderScene();saveTexture(canvas,path.c_str());};
 reset();refreshDisplayLayout();check(!audioSystem.available,"diagnostic opens no audio device");
 {
  const auto& slime=enemyInfo(0);
  game.takeMonsterDamage(game.incomingDamage(slime.attack,slime.attackType),game.player);
  check(game.displayedHp()==92&&game.effects.back().text=="-8","hit notice matches the change on the health bar after armor");
  shot("health-after-hit");
  game.hp=.05f;game.effects.clear();
  check(game.displayedHp()==1&&!game.dead(),"HUD reserves zero for death");
  shot("health-last-point");
  reset();
 }
 {
  const auto aim=[](){mouse=screen(game.player+V{2.3f,.32f});mouse.y-=35;};
  aim();check(!rightClickWorldOrInventory()&&!game.guarding(),"no RMB guard with shield in backpack");
  game.quickTransfer({Place::Bag,2});game.hp=45;point(bagRect(0));
  check(rightClickWorldOrInventory()&&game.hp>45&&!game.guarding(),"RMB still consumes items over the backpack");
  game.effects.clear();game.messageTime=0;
  aim();updateShieldInput(true,true);
  check(!game.guarding(),"dragging an inventory press onto the world does not start guarding");
  check(rightClickWorldOrInventory()&&game.guarding(),"RMB on the field raises an equipped shield");
  for(int n=0;n<12;n++){updateShieldInput(true,true);game.update(1.f/60,{},false);}
  const float hp=game.hp;
  game.takeMonsterDamage(50,game.player);
  point(equipRect(2));auto slot=hoverSlot();auto shield=game.get(slot);
  check(game.hp==hp&&slot.place==Place::Equip&&shield&&
        itemTooltipText(*shield,slot).stat.find("Wytrzymałość 9/10")!=std::string::npos,"real equipment hover reports the remaining blocks");
  shot("shield-equipped");
  updateShieldInput(false,true);game.takeMonsterDamage(1,game.player);
  check(!game.guarding()&&game.hp==hp-1&&game.equipment[2].shieldWear==1,"releasing RMB immediately drops guard");
  aim();rightClickWorldOrInventory();updateShieldInput(true,false);
  check(!game.guarding(),"losing focus clears a held shield");
  game.transfer({Place::Equip,2},{Place::Bag,2});point(bagRect(2));slot=hoverSlot();shield=game.get(slot);
  check(slot.place==Place::Bag&&shield&&itemTooltipText(*shield,slot).stat.find("9/10")!=std::string::npos,
        "backpack tooltip retains the used shield's wear");
  shot("shield-bag");
  for(auto weapon:{Kind::Sword,Kind::Spear,Kind::Bow}){
   reset();game.equipment[0]=item(weapon);game.equipment[2]=item(Kind::ObsidianRoundshield);
   aim();rightClickWorldOrInventory();
   for(int n=0;n<18;n++)game.update(1.f/60,{},false);
   check(game.guarding()&&game.animation.shieldRaise==1,"full guard pose with equipped weapon");
   shot(weapon==Kind::Sword?"shield-sword":weapon==Kind::Spear?"shield-spear":"shield-bow");
  }
  reset();game.quickTransfer({Place::Bag,2});game.messageTime=0;
  auto enemy=game.makeEnemy(801,6,game.player+V{1.13f,.14f});enemy.attack=.42f;
  game.enemies.push_back(enemy);
  const auto* review=std::getenv("EMBERFALL_SHIELD_REVIEW");
  if(review)fs::create_directories(fs::path(review)/"frames");
  int frames=0;double seconds=0;bool exported=true;
  for(int n=0;n<96;n++){
   mouse=screen(game.enemies[0].pos);mouse.y-=38;
   if(n==10)check(rightClickWorldOrInventory()&&game.guarding(),"RMB guard while pointing at an enemy");
   updateShieldInput(n<77,true);game.update(1.f/60,{},false);
   if(!review||n%2)continue;
   const auto start=std::chrono::steady_clock::now();
   mouse={-100,-100};renderScene();
   Image frame=LoadImageFromTexture(canvas.texture);
   if(!frame.data){exported=false;break;}
   ImageFlipVertical(&frame);
   seconds+=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
   const auto p=screen(game.player);
   ImageCrop(&frame,{(p.x-92)*renderScale,(p.y-152)*renderScale,240*renderScale,192*renderScale});
   exported&=ExportImage(frame,(fs::path(review)/"frames"/TextFormat("%03d.png",frames++)).string().c_str());
   UnloadImage(frame);
  }
  if(review){
   report<<"ShieldRenderSeconds "<<seconds<<" Frames "<<frames<<'\n';
   check(exported&&frames==48,"guard gameplay frames rendered and exported");
  }
  check(game.hp==100&&game.equipment[2].shieldWear==1&&!game.guarding(),"one real bandit strike deflected without damage");
  reset();
 }
 game.xp=experienceForLevel(1)-1;Enemy victim{900,0,game.player,game.player,1,1};game.hit(victim,10);syncAdvancement();check(statsOpen&&game.attributePoints==5&&game.skillPoints==1,"real advancement opens mandatory attributes and awards a skill point");
 for(int i=0;i<5;i++){point(statAdjust(0,true));clickProgression();}point(statsConfirm());clickProgression();check(skillsOpen&&game.skillAllocationPending(),"attributes confirmation opens skills while retaining pause");point(skillCard(2));clickProgression();check(skillDraft==SkillRanks{0,0,1}&&game.skillRank(Skill::Healing)==0,"healing card selects draft without learning before confirmation");
 for(float scale:{.8f,1.f,1.2f}){
  prepareCanvas(scale);mouse={0,0};shot(TextFormat("healing-menu-%d",int(scale*100)));check(skillCard(2).y+skillCard(2).height<skillsConfirm().y,"all three skill cards fit above confirmation");
  for(int i=0;i<SkillSlotCount;i++)for(int j=0;j<5;j++)check(!CheckCollisionRecs(skillActionRect(i),actionRect(j)),"skill controls do not overlap ordinary action controls");
 }
 point(skillsConfirm());clickProgression();check(!skillsOpen&&!game.allocationRequired&&game.skillRank(Skill::Healing)==1&&game.skillPoints==0,"confirm learns healing through actual allocation UI and resumes game");game.effects.clear();
 for(bool bow:{false,true}){
  game.healingCd=0;game.hp=40;game.mana=100;game.selectWeapon(bow?1:0);check(activateSkillSlot(Skill::Healing)&&game.hp==70&&game.mana==80&&game.healingPulse>0&&!game.bowDrawing,"HUD healing restores thirty HP for twenty mana with sword and bow");
  for(int i=0;i<12;i++)game.update(.035f,{},false);mouse={0,0};shot(bow?"healing-bow":"healing-sword");
 }
 game.healingCd=0;game.hp=game.maxHp();float mana=game.mana;check(!activateGameplaySkill(Skill::Healing)&&game.mana==mana,"HUD refuses full-health healing without mana loss");
 openSkills();point(skillAdjust(2,true));clickProgression();check(skillDraftRemaining()==0&&skillDraft==SkillRanks{},"learned healing sheet cannot spend unearned points");confirmSkills();
 game.skillPoints=1;game.allocationRequired=true;openSkills();point(skillCard(0));clickProgression();point(skillCard(2));clickProgression();check(skillDraft==SkillRanks{1,0,0},"clicking already learned healing preserves a pending choice of another skill");confirmSkills();
 reset();game.skillRanks={1,1,1};game.enemies.push_back({810,3,{16,14},{16,14},5000,5000});game.enemies.push_back({811,0,{16,16},{16,16},5000,5000});seed(true);check(game.attack({1,0})&&game.effects.size()==2&&game.effects[0].critical&&game.effects[1].critical,"sword critical marks damage above both large guardian and small slime");
 for(float scale:{.8f,1.f,1.2f}){prepareCanvas(scale);mouse={0,0};size_t atlases=typography.atlasCount();shot(TextFormat("critical-sword-%d",int(scale*100)));check(typography.atlasCount()==atlases,"critical rendering reuses font atlases without first-hit GPU upload");}
 reset();game.skillRanks={1,1,1};game.enemies.push_back({812,1,{16,15},{16,15},5000,5000});seed(false);game.attack({1,0});check(game.effects.size()==1&&!game.effects[0].critical,"normal damage has no critical label");shot("normal-damage");
 reset();game.skillRanks={1,1,1};game.enemies.push_back({813,2,{16,15},{16,15},5000,5000});seed(true);game.aimMelee({1,0});check(activateGameplaySkill(Skill::StrongCut)&&game.effects.size()==1&&game.effects[0].critical&&game.strongSwingActive(),"strong-cut HUD route produces enhanced animation and critical feedback");shot("critical-strong-cut");
 reset();game.skillRanks={1,1,1};game.selectWeapon(1);for(int i=0;i<3;i++){V p=game.player+V{3.f+i*1.3f,0};game.enemies.push_back({820+i,1,p,p,5000,5000});}seed(true);activateSkillSlot(Skill::PiercingArrow);mouse=screen(game.enemies[0].pos);mouse.y-=18;leftClickGameplay({});game.bowDrawTime=BowDrawDuration;
 check(releaseWorldBow()&&game.arrows[0].critical&&game.arrows[0].piercing&&game.mana==80,"real bow mouse release retains critical and piercing metadata and twenty-mana cost");game.updateArrows(.35f);shot("critical-piercing");game.updateArrows(.5f);check(game.effects.size()==3&&game.effects[0].critical&&game.effects[1].critical&&game.effects[2].critical,"single critical piercing arrow labels all three actual impacts");
 reset();game.learnedSpells=spellBit(Spell::Fireball);game.chooseSpell(Spell::Fireball);game.enemies.push_back({830,0,{18,15},{18,15},5000,5000});seed(true);mouse=screen(game.enemies[0].pos);mouse.y-=18;check(castGameplaySpell()&&game.fireballs[0].critical,"C spell handler keeps critical through cast");game.updateFireballs(.6f);mouse={0,0};shot("critical-fireball");check(!game.effects.empty()&&game.effects[0].critical,"fireball impact shows critical feedback");
 reset();game.skillRanks={1,1,1};game.enterMageTower();game.dawnQuest=DawnQuest::AtTower;game.hp=20;check(activateGameplaySkill(Skill::Healing)&&game.hp==50&&game.mana==80,"healing works through gameplay handler in safe tower");game.update(.05f,{},false);shot("healing-tower");
 // A cached portrait must not depend on what was on the canvas beforehand.
 // The last pair also moves the HUD by one logical unit at the same scale.
 reset();
 for(const auto& [w,h]:{std::pair{1152,720},std::pair{1440,900},std::pair{1800,1125},std::pair{2400,1350},std::pair{2401,1350}}){
  prepareDisplay(w,h);
  report<<"Portrait "<<w<<" x "<<h<<'\n';
  const auto builds=hero_portrait::builds;
  auto capture=[](Color background){
   BeginTextureMode(canvas);ClearBackground(background);EndTextureMode();
   hero_portrait::prepare();
   return hero_portrait::ready?LoadImageFromTexture(hero_portrait::art.texture):Image{};
  };
  Image a=capture(BLACK);
  hero_portrait::prepare();
  check(hero_portrait::builds==builds+1,"resize refreshes portrait once and identical frames reuse it");
  hero_portrait::ready=false;
  Image b=capture(WHITE);
  check(a.data&&b.data&&a.width==b.width&&a.height==b.height&&a.format==b.format&&
        !std::memcmp(a.data,b.data,GetPixelDataSize(a.width,a.height,a.format)),
        "portrait edges are identical over black and white previous frames");
  if(w==2400||w==2401)check(a.width==(w==2400?91:92)&&a.height==99,"150 percent HUD rounds both portrait edges independently");
  if(a.data)UnloadImage(a);
  if(b.data)UnloadImage(b);
 }
 report<<"Checks: "<<checks<<"; failures: "<<failures<<'\n';reset();refreshDisplayLayout();return failures==0;
}
