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
 std::array<std::array<int,ChestLootSize>,TreasureCount> counts{};
 for(unsigned seed=0;seed<1000;seed++){
  const auto normal=makeTreasure(seed),same=makeTreasure(seed);
  const auto easy=makeTreasure(seed,Difficulty::Easy),hard=makeTreasure(seed,Difficulty::Hard);
  for(int c=0;c<TreasureCount;c++){
   const auto& chest=normal[c];
   const int count=Game::lootCount(chest.loot);
   check(count>=1&&count<=5&&count==Game::lootCount(easy[c].loot)&&count==Game::lootCount(hard[c].loot),
         "each chest rolls 1-5 occupied slots independently of difficulty");
   counts[c][count-1]++;
   check(chest.id==c&&!chest.opened&&chest.location==TreasureLayout[c].location,"stable chest IDs start closed in their own realm");
   if(c==RidgeVaultChest)check(chest.loot[0].kind==Kind::DawnBow||chest.loot[0].kind==Kind::DawnSpear,"vault retains expedition weapon");
   int books=0,local=0,ammo=0;
   for(int i=0;i<ChestLootSize;i++){
    auto value=chest.loot[i];
    check((i<count)==!value.empty()&&value.kind==same[c].loot[i].kind&&value.count==same[c].loot[i].count,"deterministic compact chest");
    if(value.empty())continue;
    for(int j=0;j<i;j++)check(value.kind!=chest.loot[j].kind,"distinct kinds in a chest");
    if(regionalGear(value.kind)){
     check(value.count==1&&regionalRealm(value.kind)==regionIndex(chest.location),"local treasure matches realm");
     regional[int(value.kind)]=true;local++;continue;
    }
    if(specialArrow(value.kind)){ammo++;check(value.count==ammoType(value.kind).bundle,"full ammo bundle");continue;}
    if(c==RidgeVaultChest){
     if(value.kind==Kind::Gold)check(value.count==87,"vault gold stack");
     if(value.kind==Kind::RuneStone)check(value.count==3,"vault stone stack");
     continue;
    }
    const auto realm=std::find(realms.begin(),realms.end(),chest.location);
    check(realm!=realms.end()&&value.count==1&&gearSlot(value.kind)>=0,"non-bonus equipment");
    const auto rarity=itemRarity(value);
    books+=isGrimoire(value.kind);
    check(rarity==Rarity::Common||rarity==Rarity::Rare||isGrimoire(value.kind),"only books can exceed rare in ordinary rolls");
    common+=rarity==Rarity::Common;rare+=rarity!=Rarity::Common;slots[gearSlot(value.kind)]=true;
    if(value.kind>=Kind::TrailFalchion)weaponsByRealm[realm-realms.begin()][int(value.kind)]=true;
    varied|=value.kind!=original[c].loot[i].kind;
   }
   check(local==(c==RidgeVaultChest&&count==1?0:1)&&books<=1&&ammo<=1,"bonuses stay within the rolled number of items");
  }
 }
 for(const auto& row:counts)for(int n:row)check(n>140&&n<260,"all five counts are approximately uniform per chest");
 for(int i=FirstRegionalGear;i<FirstSpecialArrow;i++)check(regional[i],"every regional item drops from local treasure");
 check(varied&&common+rare>12000&&std::abs(rare/double(common+rare)-.25)<.02,"new seeds vary treasure and maintain the 75/25 rarity roll");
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
   for(int i=1;i<ChestLootSize;i++)if(!loot[i].empty()){
    g.bag[10+i]={};
    check(g.transfer({Place::Chest,i,c->id},{Place::Bag,10+i})&&g.bag[10+i].kind==loot[i].kind&&g.bag[10+i].count==loot[i].count,
          "all rolled items including bundles can be taken once after travel");
   }
   g.closeCorpse();g.openChest(c->id);bool empty=true;for(auto value:c->loot)empty&=value.empty();
   check(empty,"empty chest stays empty after reopening");
  }
  check(active==(location==WorldLocation::Swamp?4:2)&&g.rng()==control.rng()&&g.combatRng()==control.combatRng(),"treasure is independent of combat and enemy-loot random streams");
 }
}
