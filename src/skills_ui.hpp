#pragma once
Rectangle skillCard(int index){return {250.f+(index%2)*478,237.f+(index/2)*133,462,123};}
Rectangle skillAdjust(int index,bool add){Rectangle card=skillCard(index);return {card.x+card.width-(add?82.f:154.f),card.y+84,64,28};}
Rectangle skillsConfirm(){return {492,677,456,46};}
int skillDraftRemaining(){return game.skillPoints-std::accumulate(skillDraft.begin(),skillDraft.end(),0);}
void openSkills(){
 invalidatePausedWorld();
 if(game.dead())return;
 if(game.allocationRequired&&game.attributePoints>0){openStats();return;}
 game.cancelBow();weaponWheelOpen=statsOpen=spellBookOpen=false;skillsOpen=true;skillDraft={};skillDraftLevel=game.level;dragging={};
}
bool canAdjustSkill(int index,bool add){
 if(!game.skillAllocationPending()||index<0||index>=SkillCount)return false;
 if(!add)return skillDraft[index]>0;
 return skillDraftRemaining()>0&&(index!=int(Skill::Healing)||game.skillRank(Skill::Healing)+skillDraft[index]<1);
}
bool adjustSkill(int index,bool add){
 if(!canAdjustSkill(index,add))return false;
 skillDraft[index]+=add?1:-1;
 audioSystem.play(Cue::Ui);return true;
}
bool confirmSkills(){
 if(game.skillAllocationPending()&&!game.trainSkills(skillDraft))return false;
 if(game.allocationRequired)return false;
 skillsOpen=false;skillDraft={};skillDraftLevel=-1;audioSystem.play(Cue::Ui);return true;
}
bool clickSkills(){
 for(int i=0;i<SkillCount;i++){
  // Hidden controls leave the whole card available for selection.
  for(bool add:{false,true})if(inside(skillAdjust(i,add))&&adjustSkill(i,add))return true;
  if(inside(skillCard(i))){
   if(i==int(Skill::Healing)&&game.skillRank(Skill::Healing)>=1)return true;
   if(game.skillPoints==1&&skillDraftRemaining()==0&&skillDraft[i]==0)skillDraft={};
   adjustSkill(i,true);return true;
  }
 }
 if(inside(skillsConfirm()))confirmSkills();return true;
}
constexpr int SkillCell=256,SkillColumns=3,SkillRows=2;
static_assert(SkillColumns*SkillRows==SkillCount);
Texture2D skillIconArt{},rollArt{};
Rectangle skillSource(Skill skill){
 const int i=int(skill);
 return {float(i%SkillColumns*SkillCell),float(i/SkillColumns*SkillCell),SkillCell,SkillCell};
}
// Fill the same hit area that the player clicks. The caption sits on the art.
void actionIllustration(Texture2D art,Rectangle src,Rectangle slot,float opacity=1){
 const Rectangle area{slot.x+1,slot.y+1,slot.width-2,slot.height-2};
 const float inset=src.width*.012f; // keep adjacent cells out of the mip footprint
 src.x+=inset;src.y+=inset;src.width-=2*inset;src.height-=2*inset;
 DrawTexturePro(art,src,area,{},0,Fade(WHITE,opacity));
 DrawRectangleGradientV(int(area.x),int(area.y+area.height-26),int(area.width),16,
                        Fade(Ink,0),Fade(Ink,.83f));
 DrawRectangleGradientV(int(area.x),int(area.y+area.height-10),int(area.width),10,
                        Fade(Ink,.83f),Fade(Ink,.97f));
}
// A logical pixel can be narrower than a screen pixel at 80% UI scale.
void skillIcon(Skill skill,float x,float y,float size=1,float alpha=1){
 if(skillIconArt.id){
  const Rectangle source=skillSource(skill);
  const float side=std::round(60*size);
  const Rectangle area{std::round(x-side*.5f),std::round(y-side*.5f),side,side};
  DrawTexturePro(skillIconArt,source,area,{},0,Fade(WHITE,alpha));
  uiFrameBorder(area,1,Fade(Gold,.5f*alpha));
  if(side>=80)for(float dx:{0.f,side-4})for(float dy:{0.f,side-4})
   rect(area.x+dx,area.y+dy,4,4,Fade(Gold,.76f*alpha));
  return;
 }
 if(skill==Skill::Healing){
  Color c=Fade(rgb(129,235,161),alpha);ellipse(x,y,23*size,23*size,Fade(rgb(38,94,63),alpha));
  ellipseOutline(x,y,23*size,23*size,c);rect(x-5*size,y-16*size,10*size,32*size,c);rect(x-16*size,y-5*size,32*size,10*size,c);
  for(int i=0;i<4;i++)diamond(x+std::cos(i*PI/2+PI/4)*28*size,y+std::sin(i*PI/2+PI/4)*28*size,3*size,4*size,Fade(Gold,alpha));return;
 }
 const Kind weapon=skillProfile(skill).weapon;
 const Color color=weapon==Kind::Bow?Blue:power_fx::colors[int(powerStyle(weapon))];
 icon(item(weapon==Kind::Bow?Kind::Arrow:weapon),x,y,size,alpha);
 if(weapon==Kind::Bow){for(int i=0;i<3;i++)DrawCircleLines(int(x+(-17+i*17)*size),int(y+(9-i*9)*size),7*size,Fade(color,alpha*.65f));}
 else{for(int i=0;i<3;i++)line(x+(-19+i*6)*size,y+(9+i*3)*size,x+(8+i*6)*size,y+(-18+i*3)*size,Fade(color,alpha*.7f),2*size);}
}
void makeSkillArt(){
 if(!rollArt.id){
  inventory_icons::loadAtlas(rollArt,"assets/media/unik-wedrowca/unik.png",256,256);
  if(rollArt.id){
   GenTextureMipmaps(&rollArt);
   SetTextureFilter(rollArt,TEXTURE_FILTER_TRILINEAR);
   SetTextureWrap(rollArt,TEXTURE_WRAP_CLAMP);
  }
 }
 if(skillIconArt.id)return;
 inventory_icons::loadAtlas(skillIconArt,"assets/media/hud-wedrowca/umiejetnosci.png",SkillColumns*SkillCell,SkillRows*SkillCell);
 if(!skillIconArt.id)return;
 GenTextureMipmaps(&skillIconArt);
 SetTextureFilter(skillIconArt,TEXTURE_FILTER_TRILINEAR);
 SetTextureWrap(skillIconArt,TEXTURE_WRAP_CLAMP);
}
void unloadSkillArt(){
 if(skillIconArt.id)UnloadTexture(skillIconArt);
 if(rollArt.id)UnloadTexture(rollArt);
 skillIconArt={};rollArt={};
}
void drawSkillsMenu(){
 shadeScreen(rgb(6,15,18,215));panel({225,100,990,682},Panel);line(250,121,1190,121,Gold);
 center(game.skillAllocationPending()?TextFormat("UMIEJĘTNOŚCI — POZIOM %d",game.level):"UMIEJĘTNOŚCI BOHATERA",720,147,28,Text,true);
 center("1 punkt za każdy zdobyty poziom",720,190,17,Muted);
 center(game.skillAllocationPending()?TextFormat("Punkty do rozdania: %d / %d",skillDraftRemaining(),game.skillPoints):"Zdobywaj poziomy, aby uczyć się i rozwijać umiejętności.",720,213,17,Gold);
 for(int i=0;i<SkillCount;i++){
  Skill skill=static_cast<Skill>(i);Rectangle card=skillCard(i);int rank=game.skillRank(skill)+skillDraft[i];
  const auto& profile=skillProfile(skill);
  const char* key=skill==Skill::Healing?"V":skill==Skill::PiercingArrow?"X":"Z";
  const float x=card.x+116,y=card.y;
  DrawRectangleRec(card,inside(card)?Card:Panel);
  uiFrameBorder(card,1,skillDraft[i]?Green:Line);
  skillIcon(skill,card.x+58,y+61,1.5f);txt(profile.name,x,y+8,21,Text,true);
  txt(TextFormat("%s · %d many%s · %s",profile.weaponName,profile.mana,skill==Skill::PiercingArrow?" + 1 strzała":"",key),x,y+35,14,Gold);
  txt(profile.effect,x,y+57,14,Muted);
  txt(skill==Skill::Healing?(rank?"POZNANE":"NIEZNANE"):TextFormat("RANGA %d",rank),x,y+89,14,skillDraft[i]?Green:rank?Gold:Muted);
  for(bool add:{false,true})if(canAdjustSkill(i,add)){
   Rectangle button=skillAdjust(i,add);panel(button,inside(button)?Card:Panel);
   center(add?"DODAJ":"COFNIJ",button.x+button.width/2,button.y+9,13,Gold);
  }
 }
 if(game.skillAllocationPending())center("Kliknij umiejętność, aby przypisać punkt. COFNIJ anuluje wybór.",720,647,16,Muted);
 bool ready=!game.skillAllocationPending()||skillDraftRemaining()==0;panel(skillsConfirm(),ready&&inside(skillsConfirm())?rgb(53,73,57):Card);
 center(game.skillAllocationPending()?"ZATWIERDŹ I WRÓĆ DO GRY":"WRÓĆ DO GRY",720,690,18,ready?Gold:Muted);
 if(game.skillAllocationPending())center("Gra pozostaje zatrzymana do rozdania punktów umiejętności.",720,749,14,Muted);
}
constexpr const char* skillSlotKeys[]={"Z","X","V"};
constexpr const char* skillSlotCategories[]={"W ZWARCIU","DYSTANSOWE","POMOCNICZE"};
struct PotionPickerChoices {
 std::array<Kind,std::size(PotionTypes)+1> kinds{};
 int count=0;
};
PotionPickerChoices potionPickerChoices(int slot){
 PotionPickerChoices choices;
 for(const auto& type:PotionTypes)if(type.slot==slot)choices.kinds[choices.count++]=type.kind;
 choices.kinds[choices.count++]=Kind::None;
 return choices;
}
Rectangle quickPickerBounds(int slot,int rowCount){
 const float height=78.f+57.f*rowCount;
 return {std::min(quickPickerTile(slot).x,WorldW-362.f),WorldH-108.f-height,350,height};
}
Rectangle quickPickerOption(Rectangle bounds,int row){
 return {bounds.x+12,bounds.y+52.f+57.f*row,bounds.width-24,49};
}
bool quickPickerEvent(bool dismiss,bool click){
 if(quickPickerSlot<0)return false;
 if(dismiss){quickPickerSlot=-1;return true;}
 if(!click)return true;
 const int slot=quickPickerSlot;
 for(int i=0;i<QuickPickerSlotCount;i++)if(inside(quickPickerTile(i))){
  quickPickerSlot=i==slot?-1:i;return true;
 }
 const bool skill=slot<SkillSlotCount;
 const auto potions=potionPickerChoices(slot-SkillSlotCount);
 const int count=skill?2:potions.count;
 const auto bounds=quickPickerBounds(slot,count);
 for(int row=0;row<count;row++)if(inside(quickPickerOption(bounds,row))){
  if(skill){
   if(row==0&&game.skillRank(game.skillForSlot(slot))<=0)return true;
   game.skillAssigned[slot]=row==0;
  }else game.potionAssigned[slot-SkillSlotCount]=potions.kinds[row];
  quickPickerSlot=-1;audioSystem.play(Cue::Ui);return true;
 }
 if(!inside(bounds))quickPickerSlot=-1;
 return true;
}
void drawQuickPicker(){
 if(quickPickerSlot<0)return;
 const int slot=quickPickerSlot;
 const bool isSkill=slot<SkillSlotCount;
 const Skill skill=isSkill?game.skillForSlot(slot):Skill::Healing;
 const int potionSlot=slot-SkillSlotCount;
 const auto potions=potionPickerChoices(potionSlot);
 const int count=isSkill?2:potions.count;
 const auto bounds=quickPickerBounds(slot,count);
 panel(bounds,rgb(14,23,28,252));uiFrameBorder(bounds,1,Fade(Gold,.8f));
 const char* category=isSkill?skillSlotCategories[slot]:potionSlot==0?"MIKSTURY ZDROWIA":"MIKSTURY MANY";
 const char* key=isSkill?skillSlotKeys[slot]:potionBindings[potionSlot].label;
 txt(category,bounds.x+16,bounds.y+13,17,Gold,true);
 txt(key,bounds.x+bounds.width-31,bounds.y+14,17,Gold);
 line(bounds.x+12,bounds.y+42,bounds.x+bounds.width-12,bounds.y+42,Line);
 for(int i=0;i<count;i++){
  const auto row=quickPickerOption(bounds,i);
  const Kind potion=isSkill?Kind::None:potions.kinds[i];
  const bool hasItem=isSkill?i==0:potion!=Kind::None;
  const bool enabled=!isSkill||!hasItem||game.skillRank(skill)>0;
  const bool selected=isSkill?game.skillAssigned[slot]==hasItem:game.potionAssigned[potionSlot]==potion;
  panel(row,enabled&&inside(row)?rgb(45,56,52):Card);
  uiFrameBorder(row,1,selected?Gold:Line);
  if(!hasItem)line(row.x+15,row.y+25,row.x+29,row.y+25,Muted,2);
  else if(isSkill)skillIcon(skill,row.x+22,row.y+25,.53f,enabled?1.f:.42f);
  else icon(item(potion),row.x+22,row.y+25,.62f);
  const std::string title=!hasItem?"Bez przypisania":isSkill?skillName(skill):itemName(item(potion));
  txt(title,row.x+47,row.y+4,17,enabled?Text:Muted);
  const char* detail=!enabled?"Zablokowana · poznaj w menu U":selected?"Przypisane":hasItem?"Przypisz do kafelka":"Wyłącz skrót dla tej kategorii";
  txt(detail,row.x+47,row.y+25,14,enabled&&selected?Gold:Muted);
 }
 txt("ESC — zamknij",bounds.x+15,bounds.y+bounds.height-25,14,Muted);
}
void drawSkillHud(){
 for(int i=0;i<SkillSlotCount;i++){
  Skill skill=game.skillForSlot(i);Rectangle button=skillActionRect(i);const bool assigned=game.skillAssigned[i];
  const auto& profile=skillProfile(skill);
  bool learned=game.skillRank(skill)>0,weapon=game.skillWeaponMatches(skill);
  bool armed=assigned&&skill==Skill::PiercingArrow&&game.piercingArrowArmed;
  const bool highlighted=quickPickerSlot==i||(gameplayInputAllowed()&&inside(button));
  panel(button,armed?rgb(31,62,66):highlighted?Card:Panel);
  uiFrameBorder(button,1,armed?rgb(126,215,232):highlighted?Gold:Line);
  if(assigned){
   const float opacity=learned&&weapon?1.f:.41f;
   if(skillIconArt.id)actionIllustration(skillIconArt,skillSource(skill),button,opacity);
   else skillIcon(skill,button.x+32,button.y+26,.93f,opacity);
   if(!learned){
    float x=button.x+33,y=button.y+23;
    ellipseOutline(x,y-4,5,6,Muted);
    rect(x-8,y-3,16,13,Panel);uiFrameBorder({x-8,y-3,16,13},1,Muted);
    rect(x-1,y,2,5,Muted);
   }
   float cooldown=game.skillCooldown(skill)/profile.cooldown;
   if(cooldown>0)rect(button.x+1,button.y+1,button.width-2,(button.height-2)*std::clamp(cooldown,0.f,1.f),Fade(Ink,.65f));
  }else line(button.x+24,button.y+23,button.x+42,button.y+23,Muted,2);
  const char* caption=assigned?TextFormat("%s · %d MP",skillSlotKeys[i],profile.mana):skillSlotKeys[i];
  center(caption,button.x+32,button.y+47,14,Ink);
  center(caption,button.x+32,button.y+46,14,assigned&&learned&&weapon?Gold:Muted);
  center(assigned?(learned?profile.label:"ZABLOK."):"PUSTY",button.x+32,WorldH-30,14,Muted);
  if(!inside(button)||!gameplayInputAllowed())continue;
  const float x=button.x,y=WorldH-292;
  panel({x,y,378,174},rgb(12,22,25,250));
  txt(assigned?skillName(skill):"Bez przypisania",x+15,y+13,20,Text);
  if(assigned){
   txt(TextFormat("%s · Koszt %d many",profile.weaponName,profile.mana),x+15,y+45,15,Gold);
   txt(!learned?"Naucz się po awansie (U).":!weapon?"Zmień broń, aby użyć umiejętności.":profile.effect,x+15,y+72,14,Muted);
   txt(TextFormat("Ranga %d · Odnowienie %.2g s",game.skillRank(skill),profile.cooldown),x+15,y+98,14,Gold);
   if(armed)txt("Przeszywająca strzała gotowa",x+15,y+146,14,Green);
  }
  txt("LPM — wybierz przypisanie",x+15,y+(assigned?121:45),15,Gold);
 }
}
