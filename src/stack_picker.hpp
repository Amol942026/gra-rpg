#pragma once

// Keep the real slot and ground ID until confirmation, including a pile
// selected in the nearby strip. A bag can change its displayed row.
namespace stack_picker {
struct Pending {
 Slot from{},to{};
 V point{};
 Item value{};
 int limit=0,amount=0;
 bool held=false;
 float grab=0;
 bool pickup()const{return from.place==Place::Ground;}
} pending;
bool active(){return pending.limit>0;}
void cancel(){pending={};}
bool confirm(){
 if(!active())return false;
 const auto move=pending;
 cancel();
 const auto* live=game.get(move.from);
 if(!live||live->kind!=move.value.kind||live->tier!=move.value.tier||live->count!=move.value.count||
    move.amount<=0||move.amount>move.limit)return false;
 const bool ok=move.pickup()?game.takeGroundStack(move.from,move.to,move.amount):
                              game.drop(move.from,move.point,move.amount,move.to);
 if(ok)invalidatePausedWorld();
 return ok;
}
// Return true when this gesture belongs to the stack picker, including
// failed placements. A rejection must never fall back to a two-way swap.
bool request(Slot from,Slot to,V point={}){
 const auto* value=game.get(from);
 if(!value||value->empty()||!stackable(value->kind))return false;
 const bool take=from.place==Place::Ground&&(to.place==Place::Bag||to.place==Place::Equip);
 const bool put=(from.place==Place::Bag||from.place==Place::Equip)&&(to.place==Place::Ground||to.place==Place::None);
 if(!put&&!take)return false;
 if(!game.reachable(from)||game.dead()||game.storyBlocked()||game.allocationRequired)return true;
 int limit=value->count;
 if(take){
  limit=std::min(limit,game.stackRoom(*value));
  if(!limit){game.say("Brak miejsca w plecaku.");return true;}
 }else{
  if(to.place==Place::Ground){
   auto* pile=game.get(to);
   if(!pile||!game.reachable(to))return true;
   for(const auto& g:game.ground)if(g.id==to.index)point=g.pos;
   if(pile->kind==value->kind&&(material(value->kind)||pile->tier==value->tier)){
    limit=std::min(limit,99-pile->count);
    if(limit<=0){game.say("Ten stos jest już pełny.");return true;}
   }else to={};
  }
  if(!game.canDropAt(point)){game.say("Odłóż przedmiot bliżej postaci, na wolne pole.");return true;}
 }
 pending={from,to,point,*value,limit,limit};
 dragging={};inventoryClicks.clear();
 if(value->count==1)confirm();
 else{
  playClock.cancel();game.cancelBow();game.cancelMeleeHold();bagScroll.held=false;
  invalidatePausedWorld();game.sound(Cue::Ui,game.player);
 }
 return true;
}
constexpr Rectangle minusBox{488,456,38,34},plusBox{914,456,38,34},rail{535,455,370,36};
constexpr Rectangle back{488,518,218,43},accept{734,518,218,43};
constexpr float startX=rail.x+19,span=rail.width-38;
float centerX(){return startX+span*(pending.amount-1)/std::max(1,pending.limit-1);}
void change(int diff){pending.amount=std::clamp(pending.amount+diff,1,pending.limit);}
void pointer(bool press,bool down,bool release){
 auto& p=pending;
 if(press){
  if(inside(accept)){confirm();return;}
  if(inside(back)){cancel();return;}
  if(inside(minusBox))change(-1);
  if(inside(plusBox))change(1);
  if(inside(rail)){
   p.held=true;
   const float offset=mouse.x-centerX();
   p.grab=std::abs(offset)<17?offset:0;
  }
 }
 if(!p.held)return;
 const float f=std::clamp((mouse.x-p.grab-startX)/span,0.f,1.f);
 p.amount=1+int(std::lround((p.limit-1)*f));
 if(release||!down)p.held=false;
}
void input(){
 if(!IsWindowFocused()){pending.held=false;return;}
 if(IsKeyPressed(KEY_ESCAPE)||IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)){cancel();return;}
 if(IsKeyPressed(KEY_ENTER)||IsKeyPressed(KEY_KP_ENTER)){confirm();return;}
 if(IsKeyPressed(KEY_LEFT)||IsKeyPressedRepeat(KEY_LEFT))change(-1);
 if(IsKeyPressed(KEY_RIGHT)||IsKeyPressedRepeat(KEY_RIGHT))change(1);
 if(IsKeyPressed(KEY_HOME))pending.amount=1;
 if(IsKeyPressed(KEY_END))pending.amount=pending.limit;
 change(int(GetMouseWheelMove()));
 pointer(IsMouseButtonPressed(MOUSE_BUTTON_LEFT),IsMouseButtonDown(MOUSE_BUTTON_LEFT),IsMouseButtonReleased(MOUSE_BUTTON_LEFT));
}
void draw(){
 const auto& p=pending;
 shadeScreen(rgb(4,10,14,174));
 panel({454,300,532,296},rgb(19,30,33));
 line(487,300,953,300,Gold);
 center(p.pickup()?"PODNIEŚ PRZEDMIOTY":"ODŁÓŻ NA ZIEMIĘ",720,325,23,Text,true);
 icon(p.value,720,379,1.30f,1,false);
 center(itemName(p.value),720,418,17,Text);
 center(TextFormat("%d / %d",p.amount,p.value.count),720,441,17,Gold);
 const bool hot=p.held||inside(rail);
 const Color brass=p.held?rgb(255,224,151):hot?Gold:rgb(188,151,87);
 const float x=centerX(),y=473;
 rect(startX,y-3,span,6,rgb(53,66,61));rect(startX,y-2,span,4,rgb(8,17,18));
 rect(startX,y-1,x-startX,2,rgb(170,134,74));
 for(float end:{startX,startX+span})diamond(end,y,3,3,rgb(160,131,78));
 auto bevel=[&](float a,float b,Color c){
  poly({{x-a,y},{x-a+5,y-b},{x+a-5,y-b},{x+a,y},{x+a-5,y+b},{x-a+5,y+b}},c);
 };
 bevel(19,8,rgb(9,17,17));bevel(18,7,brass);
 bevel(17,6,p.held?rgb(47,93,85):hot?rgb(39,70,65):rgb(28,50,48));
 line(x-11,y-5,x+11,y-5,rgb(84,107,99));
 for(float xx:{x-9,x+9})rect(xx,y-3,1,6,brass);
 diamond(x,y,6,4,brass);diamond(x,y,3,2,p.held?rgb(255,243,203):Panel);
 auto button=[](Rectangle r,const char* label,bool primary=false){
  panel(r,inside(r)?rgb(56,66,59):Card);
  uiFrameBorder(r,1,primary||inside(r)?Gold:Line);
  center(label,r.x+r.width*.5f,r.y+(r.height-17)*.5f,17,primary||inside(r)?Gold:Text);
 };
 button(minusBox,"-");button(plusBox,"+");button(back,"ANULUJ");
 button(accept,p.pickup()?"PODNIEŚ":"ODŁÓŻ",true);
}
}
