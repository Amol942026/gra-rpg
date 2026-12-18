#pragma once
void treasureTests(){
 {
  Game g(19334);
  for(auto realm:FieldRealms){
   g.activateField(realm);g.enemies.clear();
   for(auto& c:g.chests)if(c.location==realm){
    g.sounds.clear();g.player=c.pos+V{1.5f,0};
    check(g.openChest(c.id)&&c.lidTimeLeft==ChestOpenTime&&cueCount(g,Cue::ChestOpen)==1,
          "every physical lid starts with one spatial latch");
    g.update(.05f,{},false);
    const float t=c.lidTimeLeft;
    g.closeCorpse();
    check(t>0&&t<ChestOpenTime&&g.openChest(c.id)&&c.lidTimeLeft==t&&cueCount(g,Cue::ChestOpen)==1,
          "closing and reopening the panel does not restart a moving lid");
    for(int n=0;n<50;n++)g.update(1.f/60,{},false);
    check(c.lidTimeLeft==0&&c.opened&&g.lootCount(c.loot)>0,"the lid settles without changing loot");
   }
   for(int k=0;k<Game::ShrineCount;k++){
    const auto* s=g.shrine(k);
    if(!s){check(false,"missing shrine");continue;}
    g.player=s->pos+V{1.5f,0};
    g.*Game::ShrineTypes[k].timer=0;
    check(g.useShrine(k)&&s->pulseLeft==Game::ShrinePulseDuration,"a successful gift ignites its own shrine");
    g.update(.05f,{},false);
    check(!g.useShrine(k)&&s->pulseLeft<Game::ShrinePulseDuration&&s->pulseLeft>0,"spent shrines cannot restart the burst");
    for(int n=0;n<31;n++)g.update(.05f,{},false);
    check(!s->pulseLeft&&g.shrineSeconds(k)>58,"the visual fades independently of the blessing");
   }
  }
 }
 int common=0,rare=0;std::array<bool,EquipSize> slots{};bool varied=false;
 constexpr std::array realms{WorldLocation::Forest,WorldLocation::Desert,WorldLocation::Volcano,WorldLocation::Swamp};
 std::array<std::array<bool,ItemKindCount>,realms.size()> weaponsByRealm{};
 std::array<bool,ItemKindCount> regional{};
 auto original=makeTreasure(0);
 for(unsigned seed=0;seed<1000;seed++){
  auto chests=makeTreasure(seed),same=makeTreasure(seed);int forest=0,desert=0,volcano=0,swamp=0;
  for(int c=0;c<TreasureCount;c++){
   const auto& chest=chests[c];forest+=chest.location==WorldLocation::Forest;desert+=chest.location==WorldLocation::Desert;volcano+=chest.location==WorldLocation::Volcano;swamp+=chest.location==WorldLocation::Swamp;
   const auto bonus=chest.loot[RegionalChestSlot];
   check(regionalGear(bonus.kind)&&regionalRealm(bonus.kind)==regionIndex(chest.location)&&
         bonus.count==1&&same[c].loot[RegionalChestSlot].kind==bonus.kind,"the seeded fourth item comes from the chest's own realm");
   const auto arrows=chest.loot[AmmoChestSlot];
   check((arrows.empty()||(specialArrow(arrows.kind)&&arrows.count==ammoType(arrows.kind).bundle))&&
         same[c].loot[AmmoChestSlot].kind==arrows.kind,"a stable fifth slot only contains an optional arrow bundle");
   regional[int(bonus.kind)]=true;
   for(int i=0;i<LegacyChestSlots;i++)check(!regionalGear(chest.loot[i].kind),"legacy rolls remain independent");
   if(chest.location==WorldLocation::Ridge){
    check(c==RidgeVaultChest&&!chest.opened&&chest.loot[0].kind==same[c].loot[0].kind&&
          (chest.loot[0].kind==Kind::DawnBow||chest.loot[0].kind==Kind::DawnSpear)&&
          chest.loot[1].kind==Kind::Gold&&chest.loot[1].count==87&&chest.loot[2].kind==Kind::RuneStone&&chest.loot[2].count==3,
          "the optional cartographers' vault holds a seeded expedition weapon, coins and rune stones");
    continue;
   }
   const auto realm=std::find(realms.begin(),realms.end(),chest.location);
   check(realm!=realms.end(),"treasure belongs to a field realm");
   check(chest.id==c&&!chest.opened,"stable chest IDs start closed");
   for(int i=0;i<LegacyChestSlots;i++){
    Item value=chest.loot[i];auto rarity=itemRarity(value);
    check(!value.empty()&&value.count==1&&gearSlot(value.kind)>=0,"every chest guarantees three pieces of equipment");
    check(rarity==Rarity::Common||rarity==Rarity::Rare,"chests never drop very rare gear, materials or quest items");
    check(value.kind==same[c].loot[i].kind,"seed reproduces chest contents");
    for(int j=0;j<i;j++)check(value.kind!=chest.loot[j].kind,"a chest contains distinct kinds of gear");
    common+=rarity==Rarity::Common;rare+=rarity==Rarity::Rare;slots[gearSlot(value.kind)]=true;
    if(value.kind>=Kind::TrailFalchion)weaponsByRealm[realm-realms.begin()][int(value.kind)]=true;
    varied|=value.kind!=original[c].loot[i].kind;
   }
  }
  check(forest==2&&desert==2&&volcano==2&&swamp==4,"the marsh has four chests and each other field has two");
 }
 for(int i=FirstRegionalGear;i<FirstSpecialArrow;i++)check(regional[i],"every regional item drops from local treasure");
 check(varied&&rare>RidgeVaultChest*LegacyChestSlots*225&&rare<RidgeVaultChest*LegacyChestSlots*275&&common+rare==RidgeVaultChest*LegacyChestSlots*1000,"new seeds vary treasure and maintain the 75/25 rarity roll");
 for(bool seen:slots)check(seen,"treasure can supply every equipment slot");
 for(const auto& realm:weaponsByRealm)for(int id=int(Kind::TrailFalchion);id<=int(Kind::AshBow);id++)
  check(realm[id],"all ten weapons can roll in each realm's treasure pool");
 for(WorldLocation location:realms){
  Game g(9876),control(9876);g.activateField(location);
  int active=0;
  for(const auto& layout:TreasureLayout){
   if(layout.location!=location){check(!g.findChest(layout.id)&&!g.get({Place::Chest,0,layout.id}),"remote-realm treasure cannot be accessed");continue;}
   active++;auto* c=g.findChest(layout.id);Slot source{Place::Chest,0,c->id};
   check(!g.get(source),"closed chest contents cannot be accessed");
   check(!g.walkable(c->pos),"chest is a solid collision obstacle");
   int approach=0;for(V d:{V{1.5f,0},V{-1.5f,0},V{0,1.5f},V{0,-1.5f}})approach+=g.walkable(c->pos+d);
   check(approach>=3,"chest has at least three clear approach directions");
   g.player=c->pos+V{3,0};check(!g.openChest(c->id),"distant chest refuses opening");
   g.player=c->pos+V{1.5f,0};
   g.hp=0;check(!g.openChest(c->id),"dead hero cannot open a chest");g.hp=100;
   g.allocationRequired=true;check(!g.openChest(c->id),"point allocation blocks opening");g.allocationRequired=false;
   g.dawnQuest=DawnQuest::Returning;check(!g.openChest(c->id),"story transition blocks opening");g.dawnQuest=DawnQuest::Seeking;
   g.rollRemaining=.2f;check(!g.openChest(c->id),"rolling blocks opening");g.rollRemaining=0;
   g.sandPrisonRemaining=1;check(!g.openChest(c->id),"sand prison blocks opening");g.sandPrisonRemaining=0;
   check(g.openNearestChest()&&g.openedChest==c->id&&c->opened,"E interaction selects the nearest reachable chest");
   auto loot=c->loot;g.closeCorpse();check(g.openChest(c->id)&&c->loot[0].kind==loot[0].kind,"reopening does not reroll treasure");
   check(g.get(source)&&g.reachable(source),"opened chest exposes reachable loot");
   for(auto& value:g.bag)value=item(Kind::Sword);
   check(!g.transfer(source,{Place::Bag,10})&&c->loot[0].kind==loot[0].kind,"full backpack preserves treasure without swapping gear back");
   check(!g.transfer(source,{Place::Equip,(gearSlot(loot[0].kind)+1)%EquipSize})&&!g.drop(source,g.player)&&!g.use(source),"chest gear rejects a mismatched slot, ground drop and consumption");
   g.bag[10]={};check(g.transfer(source,{Place::Bag,10})&&c->loot[0].empty()&&g.bag[10].kind==loot[0].kind,"collecting transfers the exact piece once");
   check(!g.transfer({Place::Bag,10},source),"items cannot be deposited into treasure slots");
   check(!g.get({Place::Chest,-1,c->id})&&!g.get({Place::Chest,ChestLootSize,c->id}),"invalid chest slots are rejected");
   g.player=c->pos+V{5,0};g.enemies.clear();g.update(.01f,{},false);
   check(g.openedChest==-1&&!g.transfer({Place::Chest,1,c->id},{Place::Bag,11}),"leaving range closes the panel and denies remote transfers");
   g.enterMageTower();check(!g.findChest(c->id)&&!g.get(source),"tower hides field treasure");g.activateField(location);
   c=g.findChest(layout.id);check(c&&c->opened&&c->loot[0].empty()&&c->loot[1].kind==loot[1].kind,"travel preserves opened state and remaining treasure");
   g.player=c->pos+V{1.5f,0};g.openChest(c->id);g.bag[11]={};g.bag[12]={};
   check(g.transfer({Place::Chest,1,c->id},{Place::Bag,11})&&g.transfer({Place::Chest,2,c->id},{Place::Bag,12}),"all remaining treasure can be collected");
   g.bag[13]={};
   check(g.transfer({Place::Chest,LegacyChestSlots,c->id},{Place::Bag,13})&&g.bag[13].kind==loot[RegionalChestSlot].kind,
         "the regional slot remains accessible after travel");
   if(!loot[AmmoChestSlot].empty()){
    g.bag[14]={};
    check(g.transfer({Place::Chest,AmmoChestSlot,c->id},{Place::Bag,14})&&g.bag[14].kind==loot[AmmoChestSlot].kind,
          "the optional ammunition stack can be taken from the fifth chest cell");
   }
   g.closeCorpse();g.openChest(c->id);bool empty=true;for(auto value:c->loot)empty&=value.empty();
   check(empty,"empty chest stays empty after reopening");
  }
  check(active==(location==WorldLocation::Swamp?4:2)&&g.rng()==control.rng()&&g.combatRng()==control.combatRng(),"treasure is independent of combat and enemy-loot random streams");
 }
}
