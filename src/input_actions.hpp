#pragma once
const FieldSite* hoveredFieldSite(WorldLocation realm,Vector2 pointer);
struct WaypointClicks {
 const FieldSite* site=nullptr;
 Vector2 first{};double time=0;
 void moved(Vector2 p){if(site&&std::hypot(p.x-first.x,p.y-first.y)>InventoryClicks::Slop)site=nullptr;}
 bool press(const FieldSite* next,Vector2 p,double now){
  moved(p);
  const bool pair=next&&site==next&&now>=time&&now-time<=InventoryClicks::Interval;
  site=pair?nullptr:next;first=p;time=now;
  return pair;
 }
} waypointClicks;

// The sword tile indicates the world-click attack; UI clicks never swing it.
bool gameplayInputAllowed(){return !developerMenuOpen&&!towerPanelOpen&&!intro.active()&&!towerStory.active()&&!game.storyBlocked()&&!weaponWheelOpen&&!welcome&&!help&&!paused&&!audioOpen&&!statsOpen&&!skillsOpen&&!spellBookOpen&&quickPickerSlot<0&&!game.allocationRequired&&!game.dead();}
bool helpAction(bool toggle,bool dismiss){
    if(game.dead())return false;
    if(toggle){game.cancelBow();help=!help;dragging={};return true;}
    if(!help)return false;
    if(dismiss)help=false;
    return true;
}
void activateMouseAction(int index,V movement) {
    if(index==1)openSpellBook();
    if(index==4)game.startRoll(movement);
}
V combatAimFromPointer(){
 WorldHover hit=pickWorld(mouse);if(hit.kind==HoverKind::Enemy)if(Enemy* enemy=game.findEnemy(hit.index))return enemy->pos-game.player;
 return toWorld({mouse.x,mouse.y+35})-game.player;
}
void aimWorldBow(){
 const WorldHover hit=pickWorld(mouse);
 const Enemy* target=hit.kind==HoverKind::Enemy?game.findEnemy(hit.index):nullptr;
 game.aimBow(target?target->pos-game.player:toWorld({mouse.x,mouse.y+35})-game.player,target);
}
bool releaseWorldBow(){
 if(!game.bowDrawing||game.bowReleaseQueued)return false;
 if(!gameplayInputAllowed()||!worldPointerAllowed(mouse)||dragging.place!=Place::None){game.cancelBow();return false;}
 aimWorldBow();return game.releaseBow(true);
}
bool releaseWorldAttack(){
 if(game.bowDrawing)return releaseWorldBow();
 if(!gameplayInputAllowed()||!worldPointerAllowed(mouse)||dragging.place!=Place::None){game.cancelMeleeHold();return false;}
 if(!game.holdingMelee())return false;
 return game.releaseMeleeHold(combatAimFromPointer());
}
bool openNearbyTarget(WorldHover hit){
 if(hit.kind==HoverKind::Chest)return game.openChest(hit.index);
 if(hit.kind==HoverKind::Corpse)return game.openCorpse(hit.index);
 return false;
}
bool clickWorldOrInventory(double now=GetTime()) {
    if(!gameplayInputAllowed()||dragging.place!=Place::None){inventoryClicks.clear();return false;}
    if(!worldPointerAllowed(mouse)){
        const auto target=nearbyUnderPointer().target;
        if(target.kind!=HoverKind::None){inventoryClicks.clear();return openNearbyTarget(target);}
    }
    Slot slot=hoverSlot();Item* value=game.get(slot);
    if(slot.place!=Place::None){
        if(value&&!value->empty()){
            bool quick=slot.place==Place::Corpse||slot.place==Place::Chest||(slot.place==Place::Bag&&(gearSlot(value->kind)>=0||isAmmo(value->kind)));
            if(quick){if(inventoryClicks.press(slot,*value,now,mouse.x,mouse.y))return game.quickTransfer(slot);}
            else inventoryClicks.clear();
            beginDrag(slot);
        }else inventoryClicks.clear();
        return false;
    }
    inventoryClicks.clear();
    if(!worldPointerAllowed(mouse))return false;
    WorldHover hit=pickWorld(mouse);if(hit.kind==HoverKind::Mage)return talkToMage();
    if(hit.kind==HoverKind::Shrine)return game.useShrine(hit.index);
    if(hit.kind==HoverKind::Fountain)return game.useFountain(hit.index);
    if(hit.kind==HoverKind::Chest)return game.openChest(hit.index);
    if(hit.kind==HoverKind::TowerObject||hit.kind==HoverKind::TowerStair)return useTowerTarget(hit);
        if(hit.kind==HoverKind::Prop&&game.props[hit.index].type==RidgeMirror)return game.useRidgeMirror(game.ridgeMirrorAt(game.props[hit.index].pos,.01f),IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)||IsKeyDown(KEY_LEFT_SHIFT));
        if(hit.kind==HoverKind::Prop&&game.props[hit.index].type==13){bool ok=game.inRidge()?game.useRidgePortal():game.inMarsh()?game.useMarshPortal():game.inVolcano()?game.useVolcanoPortal():game.useDesertPortal();if(ok){dragging={};nearbyPage=0;hovered={};}return ok;}
    V aim=combatAimFromPointer();
    return archetype(game.equipment[0].kind)==Kind::Bow?game.beginBow(aim):game.beginMeleeHold(aim);
}
bool rightClickWorldOrInventory(){
    waypointClicks.site=nullptr;
    inventoryClicks.clear();
    if(!gameplayInputAllowed()||dragging.place!=Place::None)return false;
    game.cancelBow();
    if(worldPointerAllowed(mouse)){
        WorldHover hit=pickWorld(mouse);
        if(hit.kind==HoverKind::Shrine)return game.useShrine(hit.index);
        if(hit.kind==HoverKind::Fountain)return game.useFountain(hit.index);
    if(hit.kind==HoverKind::Chest)return game.openChest(hit.index);
        if(hit.kind==HoverKind::Mage)return talkToMage();
        if(hit.kind==HoverKind::TowerObject||hit.kind==HoverKind::TowerStair)return useTowerTarget(hit);
        if(hit.kind==HoverKind::Prop&&game.props[hit.index].type==RidgeMirror)return game.useRidgeMirror(game.ridgeMirrorAt(game.props[hit.index].pos,.01f),IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)||IsKeyDown(KEY_LEFT_SHIFT));
        if(hit.kind==HoverKind::Prop&&game.props[hit.index].type==13){bool ok=game.inRidge()?game.useRidgePortal():game.inMarsh()?game.useMarshPortal():game.inVolcano()?game.useVolcanoPortal():game.useDesertPortal();if(ok){dragging={};nearbyPage=0;hovered={};}return ok;}
        if(hit.kind==HoverKind::Corpse)return game.openCorpse(hit.index);
        if(hit.kind==HoverKind::Forage)return game.use({Place::Forage,hit.index});
        if(hit.kind==HoverKind::Ground)return game.use({Place::Ground,hit.index});
        return game.holdShield(combatAimFromPointer());
    }
    const auto target=nearbyUnderPointer().target;
    return target.kind==HoverKind::None?game.use(hoverSlot()):openNearbyTarget(target);
}
// Capture RMB only on a world press. Holding a click from the inventory never starts a guard.
void updateShieldInput(bool down,bool focused){
    if(!game.shieldHeld)return;
    if(!down||!focused||!gameplayInputAllowed()||dragging.place!=Place::None){
        game.shieldHeld=false;
        return;
    }
    if(game.guarding()&&worldPointerAllowed(mouse))game.aimMelee(combatAimFromPointer());
}
bool castGameplaySpell(){return gameplayInputAllowed()&&dragging.place==Place::None&&castSelectedSpell();}
bool activateGameplaySkill(Skill skill){
 if(!gameplayInputAllowed()||dragging.place!=Place::None)return false;
 if(game.rootBound()&&skill!=Skill::Healing){game.say("Więzy topieli blokują ataki.");game.sound(Cue::Reject,game.player);return false;}
 bool used=skill==Skill::PiercingArrow?game.preparePiercingArrow():skill==Skill::Healing?game.heal():
           game.useMeleeSkill(skill,worldPointerAllowed(mouse)?combatAimFromPointer():game.facing);
 if(!used){game.say(game.sandTrapped()&&skill!=Skill::Healing?"Piaskowe więzienie blokuje ataki.":game.skillRank(skill)<=0?"Najpierw naucz się tej umiejętności (U).":!game.skillWeaponMatches(skill)?"Ta umiejętność wymaga odpowiedniej broni.":skill==Skill::Healing&&game.hp>=game.maxHp()?"Zdrowie jest już pełne.":"Za mało many, brak strzał lub odnowienie umiejętności.");game.sound(Cue::Reject,game.player);}
 return used;
}
bool activateSkillSlot(Skill skill){
 if(!gameplayInputAllowed()||dragging.place!=Place::None)return false;
 const int slot=int(skill);
 if(slot>=SkillSlotCount)return false;
 if(game.skillAssigned[slot])return activateGameplaySkill(game.skillForSlot(slot));
 game.say("Brak przypisania. Kliknij kafelek, aby wybrać umiejętność.");return false;
}
bool activatePotionSlot(int slot){
 if(!gameplayInputAllowed())return false;
 const Kind kind=game.potionAssigned[slot];
 if(kind!=Kind::None)return game.potion(kind);
 game.say("Brak przypisania. Kliknij kafelek, aby wybrać miksturę.");return false;
}
struct PotionBinding {int key;const char* label;};
constexpr PotionBinding potionBindings[]={{KEY_R,"R"},{KEY_F,"F"}};
static_assert(std::size(potionBindings)==DefaultPotions.size());
template<class Pressed> void gameplayShortcuts(Pressed pressed){
 if(!gameplayInputAllowed()||dragging.place!=Place::None)return;
 selectSpellShortcut(pressed);
 for(int i=0;i<int(std::size(potionBindings));i++)
  if(pressed(potionBindings[i].key))activatePotionSlot(i);
}
constexpr int QuickPickerSlotCount=SkillSlotCount+int(DefaultPotions.size());
Rectangle quickPickerTile(int slot){
 return slot<SkillSlotCount?skillActionRect(slot):actionRect(slot-SkillSlotCount+2);
}
void leftClickGameplay(V movement,double now=GetTime()){
    if(!gameplayInputAllowed()||dragging.place!=Place::None){inventoryClicks.clear();waypointClicks.site=nullptr;return;}
#ifndef EMBERFALL_PLAYER_BUILD
    if(game.developerSession&&inside(minimapRect())){
        inventoryClicks.clear();
        const auto* site=hoveredFieldSite(game.location,mouse);
        if(waypointClicks.press(site,mouse,now)&&jumpToDeveloperSite(game,*site)){nearbyPage=0;hovered={};}
        return;
    }
#endif
    waypointClicks.site=nullptr;
    if(clickDeveloperSummonHud())return;
    if(clickBagPage())return;
    for(int i=0;i<QuickPickerSlotCount;i++)if(inside(quickPickerTile(i))){
        inventoryClicks.clear();game.cancelBow();quickPickerSlot=i;return;
    }
    if((game.openedCorpse>=0||game.openedChest>=0)&&inside(corpseCloseRect())){game.closeCorpse();return;}
    if((game.findCorpse(game.openedCorpse)||game.findChest(game.openedChest))&&inside(takeAllLootRect())){
        inventoryClicks.clear();game.cancelBow();game.takeAllLoot();syncCorpsePage();return;
    }
    for(int i=0;i<5;i++)if(inside(actionRect(i))){activateMouseAction(i,movement);return;}
    if(mouse.y>=668&&mouse.y<696&&mouse.x>=extraWidth()+1286&&mouse.x<extraWidth()+1404){if(game.findCorpse(game.openedCorpse)){syncCorpsePage();corpsePage=std::clamp(corpsePage+(mouse.x<extraWidth()+1344?-1:1),0,corpsePages()-1);}else nearbyPage+=mouse.x<extraWidth()+1344?-1:1;return;}
    clickWorldOrInventory(now);
}
