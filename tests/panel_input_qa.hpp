#pragma once
// Use the hidden test window's existing callbacks, without OS input or focus.
template<class Check>void checkGameplayPanels(GLFWwindow* window,MenuKeyCallback key,MenuFocusCallback focus,Check check){
 const auto button=glfwSetMouseButtonCallback(window,nullptr);
 glfwSetMouseButtonCallback(window,button);
 check(button!=nullptr,"mouse callback for gameplay panels");
 if(!button)return;
 auto reset=[](){
  game=Game(7342);intro={};towerStory={};clearTransientUi();
  welcome=paused=developerActive=developerMenuOpen=false;mouse={500,410};
 };
 auto press=[&](int code,int mod=0,int click=-1){
  focus(window,1);
  if(mod)key(window,mod,0,1,0);
  if(code)key(window,code,0,1,0);
  if(click>=0)button(window,click,1,0);
  input(.016f);
  if(click>=0)button(window,click,0,0);
  if(code)key(window,code,0,0,0);
  if(mod)key(window,mod,0,0,0);
  PollInputEvents();
 };
 for(auto [code,name]:{std::pair{KEY_Q,"weapon wheel"},{KEY_K,"book"},{KEY_U,"skills"},{KEY_P,"stats"},{KEY_O,"expedition journal"},{KEY_F2,"audio"}}){
  reset();press(code);
  check(!gameplayInputAllowed()&&!paused,std::string("open ")+name);
  check(inventoryInputAllowed()==(code==KEY_Q),std::string("inventory hover follows ")+name);
  const float before=game.time;press(KEY_ESCAPE);
  check(!paused&&gameplayInputAllowed()&&game.time==before,std::string("Escape dismisses only ")+name);
  press(KEY_ESCAPE);check(paused&&game.time==before,std::string("next Escape pauses after ")+name);
 }
 {
  namespace j=journal_ui;
  reset();press(KEY_O);
  const auto saved=saves::encode({game,intro,towerStory,{}});
  check(j::active&&!j::limit()&&j::book.current==0&&j::book.parts==0,"a new expedition starts with the forest chapter and an empty side list");
  auto point=[&](Rectangle r){mouse={r.x+15+panelOrigin().x,r.y+15+panelOrigin().y};};
  point(j::rowRect(2));press(0,0,MOUSE_BUTTON_LEFT);
  check(j::book.selected==2,"journal row click selects the chapter in panel coordinates");
  press(KEY_UP);press(KEY_SPACE);press(KEY_C);press(KEY_E);
  check(j::book.selected==1&&saved==saves::encode({game,intro,towerStory,{}}),"quest inspection cannot attack, roll or advance the campaign");
  press(KEY_O);check(gameplayInputAllowed(),"O also dismisses the journal");
  reset();game.collectedFragments=4;game.dawnQuest=DawnQuest::AtTower;game.enterMageTower();
  mouse={journalRect().x+23,journalRect().y+38};press(0,0,MOUSE_BUTTON_LEFT);
  check(j::active&&j::book.parts==4&&j::book.current==4&&j::limit()>0,"HUD journal opens on returning to Eldrin");
  mouse={j::list.x+40,j::list.y+10};
  j::event(false,0,-1,false,false);
  check(j::offset==j::step,"wheel moves by one journal row");
  auto t=j::thumb();mouse={t.x+8,t.y+1};j::event(false,0,0,true,true);
  mouse={t.x+125,j::rail.y+j::rail.height};j::event(false,0,0,false,false);
  check(j::offset==j::limit()&&!j::drag,"dragging outside the rail reaches and releases the last row");
  point(j::rowRect(int(j::book.rows.size())-1));press(0,0,MOUSE_BUTTON_LEFT);
  check(j::book.rows[j::book.selected].chapter==0,"the earliest finished stage can be inspected");
  point(j::dismiss);press(0,0,MOUSE_BUTTON_LEFT);check(!j::active&&gameplayInputAllowed(),"close button returns to the game");
  reset();game.fieldLocation=game.location=WorldLocation::Desert;game.collectedFragments=2;
  game.enemies={{42,DesertBossType,{20,20},{20,20},0,100}};
  game.enemies[0].alive=false;game.enemies[0].loot[0]=item(Kind::DawnShard,2);
  j::Journal log;log.read(game);
  check(log.parts==1&&log.current==1&&log.objective==dawnQuestHint(game),"a shard still on its guardian is not a finished task");
  game.enemies[0].loot[0]={};log.read(game);
  check(log.parts==2&&log.current==2,"taking the shard advances the objective");
  reset();game.collectedFragments=4;game.location=game.fieldLocation=WorldLocation::Ridge;
  for(int phase=0;phase<4;phase++){
   game.ridgeLight.steps=phase>=1;game.ridgeLight.gate=phase>=2;game.owlFreed=phase==3;
   log.read(game);
   check(log.current==4&&log.objective==dawnQuestHint(game),"journal tracks each mirror, the owl and the final shard");
  }
  reset();game.collectedFragments=5;game.enterMageTower();log.read(game);
  check(log.completed()&&log.current==-1&&log.parts==5,"epilogue has no invented sixth task");
 }
 reset();press(KEY_P);press(KEY_F2);press(KEY_ESCAPE);
 check(!audioOpen&&statsOpen&&!paused,"closing audio returns to the previous panel");
 check(!inventoryInputAllowed(),"the backpack stays inactive until the last panel closes");
 press(KEY_ESCAPE);check(inventoryInputAllowed(),"closing the last panel restores inventory hover");
 reset();game.enterMageTower();game.dawnQuest=DawnQuest::AtTower;
 game.towerFloor=MerchantFloor;game.player=MerchantPosition;
 press(KEY_E);check(towerPanelOpen,"merchant opens with E");
 check(!inventoryInputAllowed(),"the shop has its own tooltips without hints from the backpack behind it");
 const auto offer=merchantOfferRect(0);
 const Vector2 shopPoint{offer.x+40,offer.y+20};
 for(int interruption:{0,1,2}){
  mouse=shopPoint;press(0,0,MOUSE_BUTTON_LEFT);
  check(merchantClicks.time>=0,"one shop click starts a pending selection");
  if(interruption==0){mouse.x+=40;press(0);}
  if(interruption==1)press(0,0,MOUSE_BUTTON_RIGHT);
  if(interruption==2){press(KEY_F2);press(KEY_ESCAPE);}
  check(merchantClicks.time<0&&towerPanelOpen,"an interrupted shop click cannot buy or sell on return");
 }
#ifndef EMBERFALL_PLAYER_BUILD
 for(int close:{KEY_ESCAPE,KEY_F3}){
  mouse=shopPoint;press(0,0,MOUSE_BUTTON_LEFT);
  check(merchantClicks.time>=0,"an offer is pending before F3");
  press(KEY_F3);press(close);
  check(!developerMenuOpen&&towerPanelOpen&&merchantClicks.time<0,"the developer menu interrupts a shop double-click");
 }
#endif
 game.bag.assign(BagSize,item(Kind::Sword));game.gold=0;
 game.bag[0]=item(Kind::Gold,0,2*itemBuyPrice(game.merchantOfferItem(0)));
 executeMerchantTrade(1);
 check(!merchantNotice.empty()&&selectedMerchantStatus()==TradeResult::NoSpace,"one potion cannot fit yet");
 const auto more=merchantPlusRect();mouse={more.x+5,more.y+5};press(0,0,MOUSE_BUTTON_LEFT);
 check(merchantNotice.empty()&&selectedMerchantStatus()==TradeResult::Success,
       "a changed quantity clears a stale error when paying frees the slot");
 press(KEY_ESCAPE);
 check(!towerPanelOpen&&!paused&&gameplayInputAllowed(),"merchant closes without a second menu");
 reset();game.allocationRequired=true;game.attributePoints=5;game.skillPoints=1;syncAdvancement();
 adjustStat(1,true,2);press(KEY_ESCAPE);
 check(game.allocationRequired&&paused,"required point assignment cannot be bypassed with Escape");
 press(KEY_ESCAPE);
 check(!paused&&statsOpen&&statDraft[1]==2&&game.attributePoints==5,"resume keeps proposed stats without spending points");
#ifndef EMBERFALL_PLAYER_BUILD
 const auto row=statRow(0);mouse={row.x+20,row.y+20};press(KEY_F3);
 check(developerMenuOpen&&hoveredAttribute()<0,"developer locations cover the underlying attribute tooltip");
 press(KEY_ESCAPE);
 check(!developerMenuOpen&&hoveredAttribute()==0&&statDraft[1]==2,"closing F3 restores attribute hover and the unspent draft");
#endif
 adjustStat(0,true,3);press(KEY_ENTER);
 auto pickSkill=[&](int row,bool plus){
  const auto box=skillAdjust(row,plus);
  mouse={box.x+box.width*.5f,box.y+box.height*.5f};
  press(0,0,MOUSE_BUTTON_LEFT);
 };
 pickSkill(1,false);
 check(skillDraft[1]==1,"hidden refund control is part of the unselected card");
 pickSkill(0,true);
 check(skillDraft[0]==1&&skillDraft[1]==0,"hidden add control does not prevent switching a single point");
 press(KEY_F5);press(KEY_ESCAPE);press(KEY_ESCAPE);
 check(!paused&&skillsOpen&&skillDraft[0]==1&&game.skillPoints==1,"save menu preserves the pending skill");
 focus(window,0);input(.016f);press(KEY_ESCAPE);
 check(!paused&&skillsOpen&&skillDraft[0]==1,"losing focus preserves the pending skill");
 press(KEY_ENTER);
 check(!game.allocationRequired&&game.attributes[1]==2&&game.attributes[0]==3&&game.skillRanks[0]==1,
       "resume commits both selections exactly once");
 reset();game.hp=1;press(KEY_F5);
 check(paused&&menuPage==MenuPage::Save,"saving with one HP is allowed");
 press(KEY_ESCAPE);press(KEY_ESCAPE);
 game.takeMonsterDamage(1000,game.player,.2f,{1.f,0});
 press(KEY_F5);
 check(game.dead()&&paused&&menuPage==MenuPage::Home&&menuSelection==1&&!menuNotice.empty(),
       "F5 after defeat offers the load row and preserves the save slots");
 press(KEY_UP);check(menuSelection==4,"up skips the unavailable save action");
 press(KEY_DOWN);check(menuSelection==1,"down skips the unavailable save action");
 const auto saveButton=menuHomeButton(0);
 mouse={saveButton.x+10,saveButton.y+10};press(0,0,MOUSE_BUTTON_LEFT);
 check(menuPage==MenuPage::Home&&menuSelection==1,"clicking the disabled save row cannot replace progress");
 press(KEY_ENTER);check(menuPage==MenuPage::Load,"the last expedition is accessible after defeat");
 press(KEY_ESCAPE);press(KEY_ESCAPE);
 check(!paused&&game.dead(),"returning from load preserves the defeat screen");
 reset();game.activateField(WorldLocation::Ridge);game.enemies.clear();
 const V mirror=ridge::Mirrors[1];game.player=mirror+V{1.4f,0};game.messageTime=0;
 mouse=screen(mirror);
 const auto hit=pickWorld(mouse);
 check(hit.kind==HoverKind::Prop&&game.props[hit.index].type==RidgeMirror,"pointer is on the fork mirror");
 for(int shift:{0,int(KEY_LEFT_SHIFT),int(KEY_RIGHT_SHIFT)})for(bool click:{false,true}){
  game.ridgeLight={};press(click?0:KEY_E,shift,click?MOUSE_BUTTON_LEFT:-1);
  check(game.ridgeMelt[shift?2:1]>0&&!game.ridgeLight.vault&&!game.ridgeLight.gate,"only the selected ice starts melting");
  game.advanceSolarIce(ridge::MeltDuration);
  check(game.ridgeLight.vault==bool(shift)&&game.ridgeLight.gate==!shift,"the selected passage opens after the thaw");
  check(game.ridgeLight.fork==(shift?2:1),std::string("fork mirror ")+(click?"click ":"E ")+"modifier "+std::to_string(shift));
 }
 game.ridgeLight={};press(0,0,MOUSE_BUTTON_RIGHT);
 check(game.ridgeLight.fork==2&&game.ridgeMelt[2]>0,"RMB sends the beam to the vault");
 game.advanceSolarIce(ridge::MeltDuration);
 game.ridgeLight={};
 focus(window,1);button(window,0,1,0);button(window,1,1,0);input(.016f);
 check(game.ridgeMelt[2]>0&&!game.ridgeMelt[1],"simultaneous clicks start exactly one thaw");
 game.advanceSolarIce(ridge::MeltDuration);
 check(game.ridgeLight.vault&&!game.ridgeLight.gate,"simultaneous mouse clicks cannot open both mirror paths");
 button(window,0,0,0);button(window,1,0,0);PollInputEvents();
 reset();game.enterMageTower();game.dawnQuest=DawnQuest::AtTower;game.towerFloor=3;
 const V rune=towerFurnishings(3)[0].pos;game.player=rune+V{1.3f,0};
 const auto base=screen(rune);bool found=false;
 for(int y=4;y<110&&!found;y+=3){
  mouse={base.x,base.y-y};const auto target=pickWorld(mouse);
  found=target.kind==HoverKind::TowerObject&&target.index==0;
 }
 check(found&&game.towerObjectReachable(0),"visible reachable rune on the seals floor");
 press(KEY_E,0,MOUSE_BUTTON_LEFT);
 check(game.towerRuneMask==1,"keyboard and click activate the rune only once");
 press(KEY_E,0,MOUSE_BUTTON_RIGHT);
 check(game.towerRuneMask==0,"a later input can switch the rune off");
 reset();press(KEY_Q);mouse={wheelCenter().x+110,wheelCenter().y-110};
 focus(window,1);button(window,0,1,0);button(window,1,1,0);input(.016f);
 check(!weaponWheelOpen&&game.equipment[0].kind==Kind::Bow&&game.weaponWheel[1].kind==Kind::Bow,
       "a selection closing the wheel cannot erase the selected shortcut on the same frame");
 button(window,0,0,0);button(window,1,0,0);PollInputEvents();
 reset();
}
