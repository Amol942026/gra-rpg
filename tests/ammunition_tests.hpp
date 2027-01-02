#pragma once
void ammunitionTests(){
 const int bonus[]={0,4,8,14},bundle[]={0,5,3,2};
 const double percent[]={0,15,4,1};
 Game start;
 check(start.activeAmmo().kind==Kind::Arrow&&start.ammoCount()==20&&!start.selectAmmo(Kind::Gold),
       "the standard quiver is unchanged and rejects non-ammunition");
 for(int n=1;n<=SpecialAmmoCount;n++){
  const auto& ammo=AmmoTypes[n];
  check(ammoIndex(ammo.kind)==n&&stackable(ammo.kind)&&gearSlot(ammo.kind)<0&&
        ammo.bonus==bonus[n]&&ammo.bundle==bundle[n]&&int(ammo.rarity)==n&&
        ammo.bonus>AmmoTypes[n-1].bonus&&start.bagCount(ammo.kind)==0&&!start.selectAmmo(ammo.kind),
        "each new ammo kind is stackable, stronger, rarer and absent on an ordinary start");
  for(int mode=0;mode<3;mode++){
   Game g;g.enemies.clear();g.props.clear();g.player={15,15};g.selectWeapon(1);
   g.bag[10]=item(ammo.kind);g.enemies.push_back({81,1,{18,15},{18,15},500,500});
   g.enemies.push_back({82,1,{20,15},{20,15},500,500});
   check(g.quickTransfer({Place::Bag,10})&&g.activeAmmo().kind==ammo.kind&&g.ammoCount()==1&&
         g.displayedAttack()==g.damage()+bonus[n],"quick action selects a specific bundle");
   check(g.beginBow({1,0})&&!g.selectAmmo(Kind::Arrow),"ammunition cannot be swapped during the draw");
   g.cancelBow();
   check(g.ammoCount()==1&&g.bagCount(Kind::Arrow)==20,"a cancelled shot costs nothing");
   if(mode==2){g.skillRanks[int(Skill::PiercingArrow)]=1;g.mana=PiercingArrowCost;check(g.preparePiercingArrow(),"piercing arrow accepts special ammunition");}
   check(g.beginBow({1,0}),"special arrow can start the draw");g.bowDrawTime=BowDrawDuration;
   const float damage=(g.damage()+bonus[n]+12)*(mode==1?powerAttack(PowerStyle::Bow).multiplier:1.f);
   check(g.releaseBow(mode==1)&&g.arrows.size()==1&&g.arrows.front().ammunition==ammo.kind&&
         g.arrows.front().power==(mode==1)&&g.arrows.front().piercing==(mode==2)&&
         std::abs(g.arrows.front().damage-damage)<.001f&&g.bag[10].empty()&&
         g.activeAmmo().kind==Kind::Arrow&&g.ammoCount()==20,"last special arrow retains art and damage after switching back");
   g.arrows.front().critical=false;g.updateArrows(.7f);
   check(g.combatImpacts.size()==size_t(mode==2?2:1)&&std::all_of(g.combatImpacts.begin(),g.combatImpacts.end(),
         [&](const CombatImpact& burst){return burst.ammunition==ammo.kind&&burst.life==EnchantedImpactLife;}),
         "each struck target keeps the fired arrow's effect after quiver fallback");
   float dealt=damageAfterArmor(damage,g.enemies.front().defense());
   check(std::abs(g.enemies[0].hp-(500-dealt))<.001f&&
         std::abs(g.enemies[1].hp-(mode==2?500-dealt:500))<.001f,"real contacts apply ammunition damage to the intended targets");
  }
 }
 {
  Game g;g.player={15,15};g.enemies.clear();g.props={{{16.5f,15},0,1}};
  g.enemies.push_back({81,1,{18,15},{18,15},500,500});
  auto shoot=[&](Kind kind,V velocity){
   g.arrows.push_back({g.player,velocity,6,20});g.arrows.back().ammunition=kind;g.updateArrows(.6f);
  };
  shoot(Kind::ThornArrow,{15,0});shoot(Kind::MoonArrow,{0,15});
  check(g.combatImpacts.empty()&&g.enemies[0].hp==500,"blocked arrows and misses produce no enemy hit effect");
  g.props.clear();shoot(Kind::Arrow,{15,0});
  check(g.combatImpacts.size()==1&&g.combatImpacts.front().life==EnemyImpactLife&&
        g.combatImpacts.front().ammunition==Kind::Arrow,"standard arrows keep the short material burst");
  shoot(Kind::PhoenixArrow,{15,0});
  for(int tick=0;tick<18;++tick)g.update(1.f/60,{},false);
  check(g.combatImpacts.size()==1&&g.combatImpacts.front().ammunition==Kind::PhoenixArrow,
        "an ordinary burst ends independently of a simultaneous enchanted one");
  for(int tick=0;tick<20;++tick)g.update(1.f/60,{},false);
  check(g.combatImpacts.empty(),"no residual enchantment after the animation");
 }
 Game g;g.selectWeapon(1);g.bag[5]={};
 g.bag[7]=item(Kind::PhoenixArrow,0,2);g.bag[8]=item(Kind::ThornArrow);g.bag[9]=item(Kind::ThornArrow,0,2);
 check(g.activeAmmo().kind==Kind::ThornArrow&&g.ammoCount()==3,"fallback uses the weakest available kind across stacks");
 g.beginBow({1,0});g.releaseBow();
 for(int frame=0;frame<60&&g.bowReleaseQueued;frame++)g.update(1.f/60,{},false);
 check(g.ammoCount()==2&&g.bag[8].empty()&&g.bag[7].count==2&&g.bag[9].count==2,"tap consumes a single arrow across split stacks");
 for(auto mode:{Difficulty::Easy,Difficulty::Normal,Difficulty::Hard}){
  const double factor=mode==Difficulty::Easy?1.2:mode==Difficulty::Hard?.8:1.;
  for(int type=0;type<EnemyTypeCount;type++)for(int n=1;n<=SpecialAmmoCount;n++)
   check(std::abs(lootChance(type,item(AmmoTypes[n].kind),mode)-percent[n]*factor)<.00001,"ammo odds for every species and difficulty");
  std::mt19937 rng(21704);
  std::array<int,4> corpses{},caches{};
  constexpr int seeds=3000;
  bool valid=true;int eligible=0;
  for(int i=0;i<seeds;i++)for(auto& chest:makeTreasure(i,mode)){
   eligible+=Game::lootCount(chest.loot)>(chest.id==RidgeVaultChest?2:1);
   for(auto reward:chest.loot)if(specialArrow(reward.kind))caches[ammoIndex(reward.kind)]++;
   const int type=(i+chest.id)%EnemyTypeCount;
   int bundles=0;
   for(auto item:rollEnemyLoot(type,rng,enemyInfo(type).realm,mode))if(specialArrow(item.kind)){
    ++bundles;corpses[ammoIndex(item.kind)]++;valid&=item.count==ammoType(item.kind).bundle;
   }
   valid&=bundles<=1;
  }
  check(valid,"no duplicate bonus bundles on a corpse");
  for(const auto* pool:{&corpses,&caches})for(int n=1;n<=SpecialAmmoCount;n++){
   const auto& observed=*pool;
   double p=percent[n]*factor/100,trials=pool==&corpses?seeds*TreasureCount:eligible;
   check(std::abs(observed[n]-trials*p)<5*std::sqrt(trials*p*(1-p))&&
         (n==1||observed[n]<observed[n-1]),"stronger ammunition drops less often in both enemy and chest loot");
  }
 }
}
