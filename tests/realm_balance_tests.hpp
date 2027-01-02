#pragma once

void realmBalanceTests(std::ostream* report,Difficulty mode=Difficulty::Normal){
 const WorldLocation realms[]={WorldLocation::Forest,WorldLocation::Desert,WorldLocation::Volcano,WorldLocation::Swamp,WorldLocation::Ridge};
 const int levels[]={1,4,8,12,16};
 // Builds spend the five points per level and carry gear available before entering their realm.
 const Attributes builds[]={{},{5,2,2,2,4,0},{10,5,5,5,9,1},{16,8,8,8,14,1},{22,11,11,11,19,1}};
 const Kind weapons[]={Kind::Sword,Kind::BriarSword,Kind::OasisSpear,Kind::BasaltCleaver,Kind::DawnSpear};
 const Kind armor[]={Kind::Armor,Kind::BoarArmor,Kind::DuneLamellar,Kind::AshBrigandine,Kind::RiftCarapace};
 std::array<bool,EnemyTypeCount> seen{};
 std::array<double,3> previousMax{},previousBoss{};
 float lastBossHit=0;
 std::array<int,4> previousLoot{},previousBossLoot{};
 Game field(12593,mode);
 const auto rules=difficultyRules(mode);
 for(int region=0;region<int(std::size(realms));++region){
  field.activateField(realms[region]);
  std::array<double,3> regionMax{};
  std::array<int,4> regionLoot{};
  for(const Enemy& native:field.enemies){
   const int type=native.type;
   const auto& info=enemyInfo(type);
   check(info.realm==realms[region]&&native.hp==rules.health(info.health)&&native.maxHp==native.hp,"every native spawn gets the intended realm and full balanced HP");
   if(seen[type])continue;
   seen[type]=true;
   Game duel=field;
   duel.enemies={native};duel.props.clear();
   auto& foe=duel.enemies.front();
   duel.player=foe.pos+V{.65f,0};duel.level=levels[region];
   if(region){
    duel.attributePoints=(duel.level-1)*PointsPerLevel;duel.allocationRequired=true;
    check(duel.distribute(builds[region]),"the test build fits the actual attribute budget");
   }
   duel.equipment[0]=item(weapons[region]);duel.equipment[3]=item(armor[region]);
   duel.hp=float(duel.maxHp());
   // The slime has fewer than 40 HP. A non-lethal probe measures armor without truncation at death.
   const auto effectiveHealth=[&](DamageType hit){
    Game probe=duel;
    auto& e=probe.enemies.front();e.hp=e.maxHp=100;
    probe.hit(e,40,hit);
    return native.maxHp*40.0/(100-e.hp);
   };
   const std::array<double,3> resistance{effectiveHealth(DamageType::Physical),effectiveHealth(DamageType::Magic),double(info.attack)*rules.damagePercent/100.0};
   const auto odds=equipmentOdds(type,mode);
   const bool boss=enemyBoss(type);
   for(int i=0;i<3;i++){
    check(resistance[i]>(boss?previousBoss:previousMax)[i],"both effective HP pools and attack advance between realms for a fixed hero");
    if(boss)previousBoss[i]=resistance[i];else regionMax[i]=std::max(regionMax[i],resistance[i]);
   }
   for(int i=0;i<4;i++){
    check(odds.atLeast[i]>(boss?previousBossLoot:previousLoot)[i],"later realms improve all four cumulative loot odds");
    if(boss)previousBossLoot[i]=odds.atLeast[i];else regionLoot[i]=std::max(regionLoot[i],odds.atLeast[i]);
   }
   for(int other=0;other<EnemyTypeCount;other++)if(enemyInfo(other).realm==info.realm&&!enemyBoss(other)&&(boss||encounterRating(other)<encounterRating(type)))
    for(int r=0;r<4;r++)check(equipmentOdds(other,mode).atLeast[r]<odds.atLeast[r],"each harder native opponent has better quality odds");
   foe.windup=.001f;foe.abilityCd=foe.boulderCd=foe.boarChargeCd=foe.eruptionCd=20;
   // Measure the talon strike away from the beam that interrupts the approach.
   if(type==CopperOwl)duel.ridgeLight.arena=2;
   const float hpBefore=duel.hp;
   for(int frame=0;frame<(type==CopperOwl?300:60)&&duel.hp==hpBefore;frame++)duel.update(1.f/60,{},false);
   const float received=hpBefore-duel.hp;
   check(std::abs(received-duel.incomingDamage(float(info.attack),info.attackType))<.01f,"a native enemy's real attack or projectile applies the balanced damage and the hero's matching defense");
   if(boss){
    check(received>lastBossHit,"a later boss hits the representative build harder even after the matching defense");
    lastBossHit=received;
   }
   const int survives=int(std::ceil(hpBefore/received));
   check(survives>=3,"a healthy representative hero can survive two standard hits");
   Game physical=duel;int strikes=0;
   auto& target=physical.enemies.front();
   if(type==CopperOwl){target.owlFlight=ridge::Flight::Exposed;target.owlClock=.32f;}
   while(target.alive&&strikes<150){physical.hit(target,float(physical.damage()));++strikes;}
   const int upperBound=mode==Difficulty::Hard?(boss?40:16):(boss?32:12);
   check(!target.alive&&strikes>=(boss?8:2)&&strikes<=upperBound,"leveled melee builds have bounded ordinary and boss fights");
   if(report)*report<<(mode==Difficulty::Easy?"fight-easy\t":mode==Difficulty::Hard?"fight-hard\t":"fight\t")<<region<<'\t'<<type<<'\t'<<info.name<<'\t'<<int(boss)<<'\t'<<native.maxHp<<'\t'<<resistance[2]<<'\t'<<field.enemyDefense(native,DamageType::Physical)<<'\t'<<field.enemyDefense(native,DamageType::Magic)<<'\t'<<levels[region]<<'\t'<<physical.damage()<<'\t'<<strikes<<'\t'<<received<<'\t'<<survives<<'\t'<<resistance[0]<<'\t'<<resistance[1]<<'\t'<<encounterRating(type)<<'\n';
  }
  previousMax=regionMax;previousLoot=regionLoot;
 }
 check(std::all_of(seen.begin(),seen.end(),[](bool visited){return visited;}),"combat and loot tests cover every native species across the five campaign maps");
}
