#pragma once
inline Vector2 wheelCenter(){return {WorldW*.5f,cameraRow()-6};}
// The wheel owns its radial gestures. The surrounding HUD still owns its slots.
inline InventoryClicks wheelClicks;
bool wheelField(Vector2 p){
 if(!CheckCollisionPointRec(p,{0,0,float(WorldW),float(WorldH)})||overMinimap(p)||developerSummonHudHit(p)||
    shrine_art::overTimer(p)||CheckCollisionPointRec(p,journalRect()))return false;
 if(p.x<322&&p.y<150)return false;
 if(p.y>WorldH-108&&p.x>=actionBarLeft()&&p.x<=actionRect(4).x+65)return false;
 return !(p.x>WorldW-84&&p.y>WorldH-38);
}
int weaponWheelHit(Vector2 point){
 float dx=point.x-wheelCenter().x,dy=point.y-wheelCenter().y,r=std::hypot(dx,dy);if(r<76||(r>218&&!wheelField(point)))return -1;
 float angle=std::atan2(dy,dx)+PI/2+PI/8;if(angle<0)angle+=2*PI;return int(angle/(PI/4))%WeaponWheelSize;
}
void closeWeaponWheel(){wheelClicks.clear();weaponWheelOpen=false;dragging={};game.cancelBow();}
void openWeaponWheel(bool leftDown=false){
 if(welcome||help||paused||audioOpen||statsOpen||skillsOpen||spellBookOpen||game.allocationRequired||game.dead())return;
 // Q consumes this input frame. Only carry a drag into the wheel while LMB is still held.
 if(!leftDown)dragging={};
 wheelClicks.clear();game.cancelBow();weaponWheelOpen=true;audioSystem.play(Cue::Ui);
}
// Compare with the actual icon centres so a double click fills the closest
// hole and never displaces a binding, including a temporarily missing weapon.
int nearestWeaponSpace(Vector2 p){
 int result=-1;float best=0;
 for(int i=0;i<WeaponWheelSize;++i)if(game.weaponWheel[i].kind==Kind::None){
  const float a=(-90+45*i)*DEG2RAD;
  const float dx=p.x-wheelCenter().x-147*std::cos(a),dy=p.y-wheelCenter().y-147*std::sin(a);
  const float d=dx*dx+dy*dy;
  if(result<0||d<best){best=d;result=i;}
 }
 return result;
}
void clickWeaponWheel(double now=GetTime()){
 if(bagScroll.last()&&inside(bagScroll.track(false)))return;
 int sector=weaponWheelHit(mouse);
 if(sector>=0){wheelClicks.clear();if(game.weaponWheel[sector].kind==Kind::None){return;}
  if(game.selectWeapon(sector))closeWeaponWheel();return;}
 const Slot slot=hoverSlot();
 if(slot.place!=Place::Bag&&slot.place!=Place::Equip){wheelClicks.clear();return;}
 const Item* held=game.get(slot);
 if(held&&!held->empty()&&gearSlot(held->kind)==0){
  if(wheelClicks.press(slot,*held,now,mouse.x,mouse.y)){
   for(const auto& ref:game.weaponWheel)if(ref.kind==held->kind&&ref.tier==held->tier)return;
   int index=nearestWeaponSpace(mouse);
   if(index>=0)game.bindWeapon(slot,index);
   else game.say("Brak wolnego miejsca w kole broni.");
   return;
  }
 }else wheelClicks.clear();
 beginDrag(slot);
}
bool weaponWheelInput(){
 if(weaponWheelOpen){
  if(!IsWindowFocused()||game.dead()||game.allocationRequired){closeWeaponWheel();if(!IsWindowFocused())paused=true;return true;}
  if(IsKeyPressed(KEY_Q)||IsKeyPressed(KEY_ESCAPE)){closeWeaponWheel();return true;}
  wheelClicks.moved(mouse.x,mouse.y);
  if(bagScroll.pointer(false,GetMouseWheelMove(),IsMouseButtonPressed(MOUSE_BUTTON_LEFT),
                       IsMouseButtonDown(MOUSE_BUTTON_LEFT),IsMouseButtonReleased(MOUSE_BUTTON_LEFT))){wheelClicks.clear();return true;}
  if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)&&dragging.place==Place::None){
   clickWeaponWheel();
   if(!weaponWheelOpen)return true;
  }
  if(IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)){
   wheelClicks.clear();
   int index=weaponWheelHit(mouse);
   if(index>=0&&std::hypot(mouse.x-wheelCenter().x,mouse.y-wheelCenter().y)<=218)game.clearWeaponBinding(index);
  }
  if(IsMouseButtonReleased(MOUSE_BUTTON_LEFT))finishDrag();return true;
 }
 if(IsKeyPressed(KEY_Q)){openWeaponWheel(IsMouseButtonDown(MOUSE_BUTTON_LEFT));return weaponWheelOpen;}
 return false;
}
void drawWeaponWheel(){
 if(!weaponWheelOpen)return;
 rect(0,0,WorldW,WorldH,rgb(5,14,17,185));center("KOŁO WYBORU BRONI",wheelCenter().x,extraHeight()*.5f+107,30,Text,true);
 center("Przeciągnij broń na pole koła lub kliknij ją dwukrotnie",wheelCenter().x,extraHeight()*.5f+151,17,Muted);
 int hot=weaponWheelHit(mouse);Item* dragged=game.get(dragging);bool assigning=dragging.place!=Place::None;
 for(int i=0;i<WeaponWheelSize;i++){
  const auto& ref=game.weaponWheel[i];Slot source=game.weaponSource(i);bool available=source.place!=Place::None,active=source.place==Place::Equip;
  Color color=i==hot?Gold:active?Green:Line;
  if(assigning&&i==hot)color=dragged&&gearSlot(dragged->kind)==0&&(dragging.place==Place::Bag||dragging.place==Place::Equip)?Green:rgb(205,99,80);
  wheel_art::draw(wheelCenter(),i*45.f,i==hot?rgb(50,63,54):active?rgb(30,53,45):rgb(19,32,35),color);
  float angle=(-90+i*45)*DEG2RAD;Vector2 p{wheelCenter().x+std::cos(angle)*147,wheelCenter().y+std::sin(angle)*147};
  if(ref.kind!=Kind::None){icon(item(ref.kind,ref.tier),p.x,p.y-8,.82f,available?1.f:.28f);center(available?itemShortName(ref.kind):"BRAK",p.x,p.y+23,14,available?rarity(item(ref.kind,ref.tier)):Muted);}
  else{line(p.x-6,p.y-8,p.x+6,p.y-8,Muted);line(p.x,p.y-14,p.x,p.y-2,Muted);center("dodaj",p.x,p.y+16,14,Muted);}
 }
 wheel_art::draw(wheelCenter(),0,Panel,Gold,true);
 icon(game.equipment[0],wheelCenter().x,wheelCenter().y-18,.85f);center("W RĘKU",wheelCenter().x,wheelCenter().y+17,14,Gold);
 center("LPM: wybierz broń · PPM: usuń skrót",wheelCenter().x,extraHeight()*.5f+674,17,Gold);
 if(game.messageTime>0&&game.message=="Brak wolnego miejsca w kole broni.")
  center(game.message,wheelCenter().x,extraHeight()*.5f+746,16,Gold);
 center("Q / ESC: zamknij",wheelCenter().x,extraHeight()*.5f+708,15,Muted);

}
Vector2 bowGuidePoint(float distance){
 const auto p=screen(game.player+game.bowAim*distance);
 return {p.x,p.y-Arrow::flightHeight(distance,game.bowRisePerTile)};
}
void drawBowHud(){
 if(archetype(game.equipment[0].kind)!=Kind::Bow||!gameplayInputAllowed())return;
 const auto ammo=game.activeAmmo();
 icon(item(ammo.kind),349,57,.64f,ammo.empty()?.45f:1.f);
 txt(TextFormat("%s  %d",ammoType(ammo.kind).label,ammo.count),370,49,15,ammo.empty()?rgb(236,132,105):Gold);
 const auto plan=game.bowShot(true);
 const float range=plan.range;
 if(game.bowDrawing){bar(511,54,118,8,game.bowCharge(),1,Gold);txt(TextFormat("%.0f%%  ·  ZASIĘG %.1f",game.bowCharge()*100,range),641,49,14,Gold);}
 if(!worldPointerAllowed(mouse)||dragging.place!=Place::None||game.dead())return;
 float charge=game.bowDrawing?game.bowCharge():0;
 Color color=!ammo.empty()?(game.piercingArrowArmed?rgb(126,215,232):Gold):rgb(236,132,105);clip(0,116,WorldW,WorldH-222);
 if(game.bowDrawing){
  const float path=game.bowGuideLength(plan);
  const int dots=std::max(2,int(path*3));
  for(int i=1;i<=dots;i++)DrawCircleV(bowGuidePoint(path*i/dots),i==dots?4:1.6f,Fade(color,i==dots?.9f:.5f));
  const auto end=bowGuidePoint(path);DrawCircleLines(int(end.x),int(end.y),8,color);
 }
 float radius=14-5*charge;DrawCircleLines(int(mouse.x),int(mouse.y),radius,Fade(color,.65f));
 for(float sign:{-1.f,1.f}){line(mouse.x+sign*(radius+4),mouse.y,mouse.x+sign*(radius+10),mouse.y,color,1.6f);line(mouse.x,mouse.y+sign*(radius+4),mouse.x,mouse.y+sign*(radius+10),color,1.6f);}
 DrawCircleV(mouse,1.6f,Text);if(game.bowDrawing)DrawRing(mouse,radius+2,radius+4,-90,-90+360*charge,48,color);EndScissorMode();
}
