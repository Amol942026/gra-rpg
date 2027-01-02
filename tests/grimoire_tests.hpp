#pragma once
void grimoireTests(){
 Game g=emptyArena();
 int last=0;
 std::array<int,BookCount> stock{},loot{},found{};
 for(auto& b:Grimoires){
  const auto k=b.kind;
  check(gearSlot(k)==2&&!stackable(k)&&!shieldCapacity(k)&&bookMana(k)>last&&power(item(k))==0,
        "an open grimoire has a fixed, increasing mana bonus and no shield stats");
  last=bookMana(k);
  g.equipment[2]={};g.bag[12]=item(k);
  const int cap=g.maxMana(),def=g.defense();
  g.mana=15;
  check(g.quickTransfer({Place::Bag,12})&&g.maxMana()==cap+last&&g.defense()==def&&g.mana==15&&
        !g.holdShield({1,0})&&!g.guarding(),"equipping a grimoire neither restores nor blocks");
  g.mana=float(g.maxMana());
  check(g.transfer({Place::Equip,2},{Place::Bag,12})&&g.maxMana()==cap&&g.mana==cap,
        "removing a grimoire caps actual mana");
 }
 for(int rank=0;rank<=17;++rank)for(auto& line:MerchantOffers){
  Kind k=line.at(rank).kind;if(isGrimoire(k))++stock[bookIndex(k)];
 }
 std::mt19937 rng(2107);
 for(int i=0;i<2400;++i){
  auto chests=makeTreasure(i,Difficulty(i%3));
  for(auto& c:chests)for(auto& x:c.loot)if(isGrimoire(x.kind))++loot[bookIndex(x.kind)];
  auto body=rollEnemyLoot(i%EnemyTypeCount,rng);
  for(auto& x:body)if(isGrimoire(x.kind))++found[bookIndex(x.kind)];
 }
 check(summonDeveloperItem(g,Kind::Sword,1)<0&&developerStart(g,0,true),"only DEV can summon an item");
 for(int i=0;i<BookCount;i++)check(stock[i]&&loot[i]&&found[i]&&g.bagCount(Grimoires[i].kind)==1,
     "each volume is available at a shop rank, in both random sources and on DEV start");
 const auto catalogue=g.bag;
 for(int k=1;k<ItemKindCount;k++){
  g.bag=catalogue;
  Kind kind=Kind(k);int before=g.bagCount(kind);
  check(summonDeveloperItem(g,kind,3)>=0&&g.bagCount(kind)==before+3,"summoning preserves exact counts");
 }
 g.bag.assign(DeveloperBagLimit,item(Kind::Sword));
 g.bag[0]=item(Kind::Health,0,98);
 check(summonDeveloperItem(g,Kind::Health,2)<0&&g.bag[0].count==98&&
       summonDeveloperItem(g,Kind::Sword,1)<0&&g.bag.size()==400,"DEV cap is atomic even when a partial stack fits");
 refreshDeveloperLoadout(g);
 check(g.bag.size()==400&&g.bagCount(Kind::Sword)==399,"refills respect a full DEV pack");
 check(!g.dawnFragments()&&summonDeveloperItem(g,Kind::None,5)<0&&summonDeveloperItem(g,Kind::Sword,0)<0&&
       summonDeveloperItem(g,Kind::Sword,1000)<0,"catalogue refuses invalid requests and does not advance the story");
 for(auto kind:EnemyTrophies){
  g.bag.assign(BagSize,{});g.bag[3]=item(kind,0,98);g.bag[7]=item(kind,1,3);
  g.consolidateMaterials();
  check(g.bag[3].count==99&&g.bag[7].count==2&&summonDeveloperItem(g,kind,5)==7&&g.bag[7].count==7,
        "legacy and newly granted trophies merge in place up to 99");
  g.addGround(item(kind,0,5),g.player);
  check(g.transfer({Place::Ground,g.ground.back().id},{Place::Bag,4})&&g.bag[4].empty()&&g.bag[7].count==12,
        "dragging a trophy into empty space fills an existing stack first");
 }
}
