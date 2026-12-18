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
 for(auto [code,name]:{std::pair{KEY_Q,"weapon wheel"},{KEY_K,"book"},{KEY_U,"skills"},{KEY_P,"stats"},{KEY_F2,"audio"}}){
  reset();press(code);
  check(!gameplayInputAllowed()&&!paused,std::string("open ")+name);
  const float before=game.time;press(KEY_ESCAPE);
  check(!paused&&gameplayInputAllowed()&&game.time==before,std::string("Escape dismisses only ")+name);
  press(KEY_ESCAPE);check(paused&&game.time==before,std::string("next Escape pauses after ")+name);
 }
 reset();press(KEY_P);press(KEY_F2);press(KEY_ESCAPE);
 check(!audioOpen&&statsOpen&&!paused,"closing audio returns to the previous panel");
 reset();game.enterMageTower();game.dawnQuest=DawnQuest::AtTower;
 game.towerFloor=MerchantFloor;game.player=MerchantPosition;
 press(KEY_E);check(towerPanelOpen,"merchant opens with E");press(KEY_ESCAPE);
 check(!towerPanelOpen&&!paused&&gameplayInputAllowed(),"merchant closes without a second menu");
 reset();game.allocationRequired=true;game.attributePoints=5;syncAdvancement();press(KEY_ESCAPE);
 check(game.allocationRequired&&paused,"required point assignment cannot be bypassed with Escape");
 reset();game.activateField(WorldLocation::Ridge);game.enemies.clear();
 const V mirror=ridge::Mirrors[1];game.player=mirror+V{1.4f,0};game.messageTime=0;
 mouse=screen(mirror);
 const auto hit=pickWorld(mouse);
 check(hit.kind==HoverKind::Prop&&game.props[hit.index].type==RidgeMirror,"pointer is on the fork mirror");
 for(int shift:{0,int(KEY_LEFT_SHIFT),int(KEY_RIGHT_SHIFT)})for(bool click:{false,true}){
  game.ridgeLight={};press(click?0:KEY_E,shift,click?MOUSE_BUTTON_LEFT:-1);
  check(game.ridgeLight.fork==(shift?2:1),std::string("fork mirror ")+(click?"click ":"E ")+"modifier "+std::to_string(shift));
 }
 game.ridgeLight={};press(0,0,MOUSE_BUTTON_RIGHT);
 check(game.ridgeLight.fork==2,"RMB sends the beam to the vault");
 reset();press(KEY_Q);mouse={wheelCenter().x+110,wheelCenter().y-110};
 focus(window,1);button(window,0,1,0);button(window,1,1,0);input(.016f);
 check(!weaponWheelOpen&&game.equipment[0].kind==Kind::Bow&&game.weaponWheel[1].kind==Kind::Bow,
       "a selection closing the wheel cannot erase the selected shortcut on the same frame");
 button(window,0,0,0);button(window,1,0,0);PollInputEvents();
 reset();
}
