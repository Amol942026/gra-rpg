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
// Q keeps backpack and gear available for assigning weapons. Blocking
// panels own the pointer even where the HUD remains visible behind them.
bool inventoryInputAllowed(){return !centeredPanelOpen()&&!game.storyBlocked()&&quickPickerSlot<0;}
bool gameplayInputAllowed(){return inventoryInputAllowed()&&!weaponWheelOpen;}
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
const Enemy* combatTarget(WorldHover hit){
 return hit.kind==HoverKind::Enemy?game.findEnemy(hit.index):nullptr;
}
V combatAim(const Enemy* target){
 return target?target->pos-game.player:toWorld({mouse.x,mouse.y+35})-game.player;
}
V combatAimFromPointer(){return combatAim(combatTarget(pickWorld(mouse)));}
void aimWorldBow(){
 const Enemy* target=combatTarget(pickWorld(mouse));
 game.aimBow(combatAim(target),target);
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
bool gameplayShiftDown(){return IsKeyDown(KEY_LEFT_SHIFT)||IsKeyDown(KEY_RIGHT_SHIFT);}
// E has priority over new clicks, but the live world and any pending
// button releases still need their normal update. A dry fountain or a
// spent shrine consumes E without cancelling a strike already in progress.
bool interactInReach(bool alternate){
 if(game.openNearestChest())return true;
 if(const int k=game.nearbyShrine();k>=0){game.useShrine(k);return true;}
 if(game.useNearestFountain())return true;
 return game.inRidge()&&game.useRidgeMirror(game.reachableRidgeMirror(),alternate);
}
// Keyboard interaction has no explicit target. Only a pointer click on
// the actual gate should offer directions when the hero is far away.
bool useNearbyFieldExit(){
 if(game.inRidge())return game.pickRidgeShard()||game.useRidgePortal();
 if(game.inMarsh())return game.useMarshPortal();
 if(game.inVolcano())return game.portalReachable(VolcanoPortal)&&game.useVolcanoPortal();
 return game.inDesert()&&game.portalReachable(DesertPortal)&&game.useDesertPortal();
}
bool activatePortal(){
    if(game.location==WorldLocation::Forest){game.say("Ten portal jest wygaszony.");return true;}
    const bool ok=game.inRidge()?game.useRidgePortal():game.inMarsh()?game.useMarshPortal():
                  game.inVolcano()?game.useVolcanoPortal():game.useDesertPortal();
    if(ok){dragging={};nearbyPage=0;hovered={};}
    return ok;
}
bool clickWorldOrInventory(double now=GetTime()) {
    if(!gameplayInputAllowed()||dragging.place!=Place::None){inventoryClicks.clear();return false;}
    if(!worldPointerAllowed(mouse)){
        const auto target=nearbyUnderPointer().target;
        if(target.kind!=HoverKind::None){inventoryClicks.clear();return openNearbyTarget(target);}
    }
    // Use the same visible silhouette for a ground item, interaction and aim.
    WorldHover hit;
    Slot slot=hoverSlot(&hit);Item* value=game.get(slot);
    if(slot.place!=Place::None){
        if(value&&!value->empty()){
            bool quick=slot.place==Place::Equip||slot.place==Place::Corpse||slot.place==Place::Chest||(slot.place==Place::Bag&&(gearSlot(value->kind)>=0||isAmmo(value->kind)));
            if(quick){if(inventoryClicks.press(slot,*value,now,mouse.x,mouse.y))return game.quickTransfer(slot);}
            else inventoryClicks.clear();
            beginDrag(slot);
        }else inventoryClicks.clear();
        return false;
    }
    inventoryClicks.clear();
    if(!worldPointerAllowed(mouse))return false;
    if(hit.kind==HoverKind::Mage)return talkToMage();
    if(hit.kind==HoverKind::Shrine)return game.useShrine(hit.index);
    if(hit.kind==HoverKind::Fountain)return game.useFountain(hit.index);
    if(hit.kind==HoverKind::Chest)return game.openChest(hit.index);
    if(hit.kind==HoverKind::TowerObject||hit.kind==HoverKind::TowerStair)return useTowerTarget(hit);
    if(hit.kind==HoverKind::Prop&&game.props[hit.index].type==RidgeMirror)return game.useRidgeMirror(game.ridgeMirrorAt(game.props[hit.index].pos,.01f),gameplayShiftDown());
    if(hit.kind==HoverKind::Prop&&game.props[hit.index].type==13)return activatePortal();
    const Enemy* target=combatTarget(hit);
    const V aim=combatAim(target);
    return archetype(game.equipment[0].kind)==Kind::Bow?game.beginBow(aim,target):game.beginMeleeHold(aim);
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
        if(hit.kind==HoverKind::Prop&&game.props[hit.index].type==RidgeMirror)return game.useRidgeMirror(game.ridgeMirrorAt(game.props[hit.index].pos,.01f),true);
    if(hit.kind==HoverKind::Prop&&game.props[hit.index].type==13)return activatePortal();
        if(hit.kind==HoverKind::Corpse)return game.openCorpse(hit.index);
        if(hit.kind==HoverKind::Forage)return game.use({Place::Forage,hit.index});
        if(hit.kind==HoverKind::Ground)return game.use({Place::Ground,hit.index});
        return game.holdShield(combatAim(combatTarget(hit)));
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
    if(overMinimap(mouse)){
        inventoryClicks.clear();
#ifndef EMBERFALL_PLAYER_BUILD
        if(!game.developerSession||game.inTower()){waypointClicks.site=nullptr;return;}
        const auto* site=hoveredFieldSite(game.location,mouse);
        if(waypointClicks.press(site,mouse,now)&&jumpToDeveloperSite(game,*site)){nearbyPage=0;hovered={};minimapPan={};}
#endif
        return;
    }
    waypointClicks.site=nullptr;
    if(clickDeveloperSummonHud())return;
    if(bagScroll.last()&&inside(bagScroll.track(false)))return;
    for(int i=0;i<QuickPickerSlotCount;i++)if(inside(quickPickerTile(i))){
        inventoryClicks.clear();game.cancelBow();quickPickerSlot=i;return;
    }
    if((game.openedCorpse>=0||game.openedChest>=0)&&inside(corpseCloseRect())){game.closeCorpse();return;}
    if((game.findCorpse(game.openedCorpse)||game.findChest(game.openedChest))&&inside(takeAllLootRect())){
        inventoryClicks.clear();game.cancelBow();game.takeAllLoot();syncCorpsePage();return;
    }
    for(int i=0;i<5;i++)if(inside(actionRect(i))){activateMouseAction(i,movement);return;}
    if(inside(lootPageRect())){changeLootPage(mouse.x<lootPageMid()?-1:1);return;}
    clickWorldOrInventory(now);
}
