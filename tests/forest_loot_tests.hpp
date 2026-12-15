#pragma once
void forestLootTests(std::ostream* report=nullptr){
 Game forest;
 check(forest.enemies.size()==181+RegionalEncountersPerRealm,"expanded forest includes the original population and new regional enemies");
 std::array<int,EnemyTypeCount> species{};std::array<bool,PropTypeCount> props{};
 for(const auto& e:forest.enemies){species[e.type]++;check(forest.enemyPositionClear(e.home,e.radius()),"every initial monster has clearance at its spawn");}
 for(const auto& p:forest.props)props[p.type]=true;
 for(int type=0;type<ForestEnemyTypeCount;type++)check(species[type]>0,"all eight species occur in the actual map");
 check(props[0]&&props[4]&&props[5]&&!forest.forage.empty(),"forest includes pine, birch, oak and mushrooms");
 check(separatedEnemies(forest)&&enemiesClearOfScenery(forest)&&forest.ground.empty(),"expanded initial world keeps body separation and empty starter ground");
 Game route=emptyArena();route.player={8,19};
 for(int i=0;i<420;i++)route.update(1.f/60,{1,0},false,true);
 check(route.player.x>40&&route.walkable(route.player),"player can run into the added eastern forest beyond the former border");
 Game edge=emptyArena();edge.player={MapWalkMax-.1f,MapWalkMax-.1f};edge.startRoll({1,1});
 for(int i=0;i<12;i++)edge.update(1.f/60,{},false);
 check(edge.player.x<=MapWalkMax&&edge.player.y<=MapWalkMax,"expanded border still stops rolling");
 std::mt19937 endpoints(24);for(int i=0;i<100;i++)check(!rollDrop(0,endpoints)&&rollDrop(100,endpoints),"0 percent never drops and 100 percent always drops");
 constexpr int trials=100000;
 for(int type=0;type<EnemyTypeCount;type++){
  std::mt19937 rng(4567+type);std::array<int,LootTableSize> occurrences{};int wolfBoth=0;bool valid=true;
  const auto& table=enemyLootTable(type);
  std::array<int,4> atLeast{};
  for(int n=0;n<trials;n++){
   auto loot=rollEnemyLoot(type,rng);bool fang=false,fur=false;int gear=0,trophies=0;
   for(const auto& value:loot)if(!value.empty()){
    int match=-1;for(int j=0;j<LootTableSize;j++)if(value.kind==table[j].kind&&value.tier==table[j].tier)match=j;
    if(match<0){valid=false;continue;}occurrences[match]++;const auto& rule=table[match];valid&=value.count>=rule.minCount&&value.count<=rule.maxCount;
    fang|=value.kind==Kind::WolfFang;fur|=value.kind==Kind::WolfFur;
    if(isTrophy(value.kind)){++trophies;valid&=trophyOwner(value.kind)==type&&value.count==1&&value.tier==0;}
    if(gearSlot(value.kind)>=0){++gear;for(int r=0;r<=int(itemRarity(value));++r)++atLeast[r];}
   }
   wolfBoth+=fang&&fur;valid&=gear<=1&&trophies==1;
  }
  check(valid,"every kill yields exactly one native trophy, at most one equipment drop and valid bonus rewards");
  for(int j=0;j<LootTableSize;j++){
   double chance=lootChance(type,item(table[j].kind,table[j].tier))/100.0,observed=occurrences[j]/double(trials);
   double tolerance=5*std::sqrt(chance*(1-chance)/trials)+1.0/trials;
   check(std::abs(observed-chance)<tolerance,"100000 seeded kills reproduce each species item probability");
   if(report&&table[j].kind!=Kind::None)*report<<"item\t"<<type<<'\t'<<itemName(item(table[j].kind))<<'\t'<<table[j].tier<<'\t'<<rarityName(itemRarity(table[j].kind))<<'\t'<<100*chance<<'\t'<<table[j].minCount<<'\t'<<table[j].maxCount<<'\t'<<occurrences[j]<<'\n';
  }
  for(int r=0;r<4;r++){
   const double target=equipmentOdds(type).atLeast[r]/10000.;
   check(std::abs(atLeast[r]-trials*target)<5*std::sqrt(trials*target*(1-target))+1,"per-kill quality distribution meets its target including no-gear corpses");
  }
  if(report)*report<<"loot\t"<<type<<'\t'<<trials<<'\t'<<atLeast[0]<<'\t'<<atLeast[1]<<'\t'<<atLeast[2]<<'\t'<<atLeast[3]<<'\n';
  if(type==1)check(std::abs(wolfBoth/double(trials)-.60)<.02,"each wolf drops a fang and fur keeps its separate 60 percent chance");
 }
 for(int k=int(Kind::WolfFang);k<=int(Kind::RuneStone);k++){
  Kind kind=static_cast<Kind>(k);Game g=emptyArena();g.bag[6]=item(kind,0,98);
  V pos=g.player+V{1,0};g.enemies.push_back({901,1,pos,pos,0,54});g.enemies.back().alive=false;g.enemies.back().loot[0]=item(kind,0,3);g.openCorpse(901);
  check(g.transfer({Place::Corpse,0,901},{Place::Bag,6})&&g.bag[6].count==99&&g.enemies.back().loot[0].count==2,"every material stacks from a body with excess left safely in the corpse");
  check(!g.transfer({Place::Bag,6},{Place::Equip,0})&&!g.use({Place::Bag,6})&&power(g.bag[6])==0,"materials cannot be equipped, consumed or counted as combat gear");
 }
 for(Kind kind:{Kind::Dagger,Kind::Cloak,Kind::Amulet}){Game g=emptyArena();g.bag[8]=item(kind,1);int slot=gearSlot(kind),before=slot==3?g.defense():g.damage();
  check(g.transfer({Place::Bag,8},{Place::Equip,slot})&&(slot==3?g.defense():g.damage())>before,"new weapon, cloak and amulet equip into the correct slot and improve stats");}
 Game moving=emptyArena(),still=emptyArena();V home{35,35};moving.player=still.player={2,2};moving.enemies.push_back({77,5,home,home,1,48});still.enemies=moving.enemies;
 for(int i=0;i<600;i++)moving.update(1.f/60,{},false);
 moving.hit(moving.enemies[0],100);still.hit(still.enemies[0],100);bool identical=true;
 for(int i=0;i<CorpseLootSize;i++){const auto&a=moving.enemies[0].loot[i];const auto&b=still.enemies[0].loot[i];identical&=a.kind==b.kind&&a.count==b.count&&a.tier==b.tier;}
 check(identical,"new spider patrols do not consume the separate loot RNG stream");
}
