#pragma once
void volcanoSaveTests(){
 // Old saves straddling a fork of the rift, with one or both actors
 // on ground that has since fallen away.
 struct Pursuit {int type;V start,target;bool moveEnemy,moveHero;};
 for(auto shot:{
     Pursuit{CinderhornType,{48.95447f,101.76819f},{42.57746f,99.26331f},false,true},
     Pursuit{FireImpType,{45.94933f,98.25569f},{43.59786f,102.10148f},true,false},
     Pursuit{FireImpType,{45.49823f,97.03484f},{44.54425f,101.74736f},true,true}}){
  Game old;old.activateField(WorldLocation::Volcano);old.player=shot.target;
  old.enemies={old.makeEnemy(2111,shot.type,shot.start)};
  old.rememberPursuitTarget(old.enemies.front(),shot.target);
  auto g=saves::decode(saves::encode({old,{},{},{}})).game;
  g.ensureEnemyFooting();
  const auto& enemy=g.enemies.front();
  check((distance(enemy.pos,shot.start)>0)==shot.moveEnemy&&(distance(g.player,shot.target)>0)==shot.moveHero,
        "only actors whose old positions fell into the fork change banks");
  check(enemy.patrolGoalActive&&distance(enemy.patrolGoal,g.player)<.001f&&g.walkable(g.player)&&
        g.enemyPositionClear(enemy.pos,enemy.radius(),0),"the active chase regains its last sighting on dry land");
  for(int step=0;step<400&&g.hp==g.maxHp();step++)g.update(.05f,{},false);
  check(g.hp<g.maxHp(),"the interrupted pursuit still leads to a counterattack");
 }
 // Three nonoverlapping positions from a v62 pursuit before the first
 // fissure opened. The drake was already clear of its rim.
 for(bool active:{true,false}){
  Game old(3271894);old.activateField(WorldLocation::Volcano);old.player=VolcanoArrival;
  const V drake{4.9001379f,15.3979921f};
  old.enemies={old.makeEnemy(2007,LavaSalamanderType,{6.40173149f,16.3336945f}),
               old.makeEnemy(2024,FireImpType,{6.88249445f,15.157753f}),
               old.makeEnemy(2027,EmberDrakeType,drake)};
  if(!active){old.activateField(WorldLocation::Desert);old.player=DesertArrival;}
  auto g=saves::decode(saves::encode({old,{},{},{}})).game;
  if(active)g.ensureEnemyFooting();
  else{g.activateField(WorldLocation::Volcano);g.player=VolcanoArrival;}
  check(g.enemies.size()==3&&distance(g.enemies.back().pos,drake)==0,
        "an undisturbed neighbour keeps its exact saved spot on the rim");
  for(size_t i=0;i<g.enemies.size();++i){
   const auto& a=g.enemies[i];
   check(g.enemyPositionClear(a.pos,a.radius(),0),"a pack evacuated from a fissure lands on solid ground");
   for(size_t j=0;j<i;++j){
    const auto& b=g.enemies[j];
    check(distance(a.pos,b.pos)>=a.radius()+b.radius(),"old pursuers cannot land on one another");
   }
  }
  const auto once=saves::encode({g,{},{},{}});
  auto reloaded=saves::decode(once).game;reloaded.ensureEnemyFooting();
  check(saves::encode({reloaded,{},{},{}})==once,"a repaired pack is stable after reloading");
 }
 for(bool active:{true,false}){
  Game old;
  const V lip=caldera_rifts::outlines.front().points.front();
  old.addGround(item(Kind::Mana),lip); // same coordinates in the forest
  old.activateField(WorldLocation::Volcano);old.player=VolcanoArrival;
  old.addGround(item(Kind::Health,0,2),lip);
  const int drop=old.ground.back().id;
  auto& fallen=old.enemies.front();
  const int id=fallen.id;
  fallen.pos=lip;fallen.hp=0;fallen.alive=false;fallen.loot[0]=item(Kind::Mana,0,3);
  if(!active){old.activateField(WorldLocation::Desert);old.player=DesertArrival;}
  auto g=saves::decode(saves::encode({old,{},{},{}})).game;
  g.ensureEnemyFooting();
  if(!active){g.activateField(WorldLocation::Volcano);g.player=VolcanoArrival;}
  const auto* body=g.findCorpse(id);
  check(body&&g.walkable(body->pos)&&distance(body->pos,lip)<2.5f&&
        g.walkable(g.ground.back().pos)&&distance(g.ground.back().pos,lip)<2.5f,
        "the old Caldera returns bodies and dropped supplies to a nearby dry bank");
  const auto once=saves::encode({g,{},{},{}});
  g.ensureEnemyFooting();
  check(once==saves::encode({g,{},{},{}})&&distance(g.ground.front().pos,lip)==0,
        "field repairs are stable and never move other realms' drops");
  g.player=body->pos;
  const int mana=g.bagCount(Kind::Mana),health=g.bagCount(Kind::Health);
  check(g.openCorpse(id)&&g.takeAllLoot()&&g.bagCount(Kind::Mana)==mana+3,
        "the recovered corpse can be looted once");
  g.player=g.ground.back().pos;
  check(g.transfer({Place::Ground,drop},{Place::Bag,0})&&g.bagCount(Kind::Health)==health+2&&
        !g.get({Place::Ground,drop}),"the recovered ground stack can be picked up once");
 }
 {auto bytes=saves::readBytes("art/volcano/layout/fixtures/revision-3-v10.efs");saves::Archive file(true,bytes);std::string magic;int version;size_t size;uint64_t hash;file(magic,version,size,hash);saves::Archive payload(true,bytes.substr(file.at),10);saves::Snapshot original;payload(original);auto upgraded=saves::decode(bytes);
  check(version==10&&original.game.volcanoSceneryVersion==3&&upgraded.game.volcanoSceneryVersion==VolcanoSceneryRevision,"real previous-release save receives redistributed scenery");
  verifyAndAlignWorldExpansion(original,upgraded);original.game.volcanoSceneryVersion=upgraded.game.volcanoSceneryVersion;
  check(saves::encode(original)==saves::encode(upgraded),"redistribution preserves every non-scenery byte, including enemy corpses, loot, quests and both RNG streams");
  auto once=saves::encode(upgraded);check(saves::encode(saves::decode(once))==once,"redistribution migration is saved and runs only once");}
 {auto bytes=saves::readBytes("art/volcano/river-detail/fixtures/legacy-v10.efs");saves::Archive file(true,bytes);std::string magic;int version;size_t size;uint64_t hash;file(magic,version,size,hash);saves::Archive payload(true,bytes.substr(file.at),10);saves::Snapshot original;payload(original);auto upgraded=saves::decode(bytes);
  check(version==10&&original.game.volcanoSceneryVersion==2&&upgraded.game.volcanoSceneryVersion==VolcanoSceneryRevision&&upgraded.game.props.size()>original.game.props.size(),"real v10 scenery revision gains additional volcanic objects without respawning the realm");
  verifyAndAlignWorldExpansion(original,upgraded);original.game.volcanoSceneryVersion=upgraded.game.volcanoSceneryVersion;
  check(saves::encode(original)==saves::encode(upgraded),"v10 scenery upgrade preserves every other serialized field including loot, quests and RNG");
  auto once=saves::encode(upgraded);check(saves::encode(saves::decode(once))==once,"new scenery revision migrates only once");}
 {auto migrating=saves::read("art/volcano/river-detail/fixtures/legacy-v10.efs");V occupied=migrating.game.props.front().pos;migrating.game.enemies[1].pos=occupied;migrating.game.volcanoSceneryVersion=2;migrating.game.refreshVolcanoScenery();
  check(migrating.game.walkable(occupied)&&distance(migrating.game.enemies[1].pos,occupied)==0,"new decoration migration keeps a currently wandering enemy clear without moving it");}
 auto v9=saves::read("art/volcano/polish/fixtures/legacy-v9.efs");
 check(v9.game.volcanoSceneryVersion==VolcanoSceneryRevision&&v9.game.props.size()>50,"real v9 save receives the clustered scenery revision");
 check(v9.game.hp==63&&v9.game.mana==21&&v9.game.gold==137&&distance(v9.game.player,VolcanoArrival)==0,"scenery migration preserves player position, resources and money");
 check(v9.game.bag[12].kind==Kind::GuardianAxe&&v9.game.bag[12].tier==2&&v9.game.chests[4].opened&&v9.game.chests[4].loot[0].empty()&&v9.game.volcanoFountainUsed[0],"scenery migration preserves gear, chest contents and used shrine");
 check(!v9.game.enemies[0].alive&&v9.game.enemies[0].hp==0&&v9.game.enemies[0].loot[0].count==12&&v9.game.desertBossDead&&v9.game.collectedFragments==2,"scenery migration preserves corpse loot, boss state and quest progression");
 auto migrated=saves::encode(v9);check(saves::encode(saves::decode(migrated))==migrated,"scenery migration runs only once and saves exactly");
 {auto bytes=saves::readBytes("art/volcano/polish/fixtures/legacy-v9.efs");saves::Archive file(true,bytes);std::string magic;int version;size_t size;uint64_t hash;file(magic,version,size,hash);saves::Archive payload(true,bytes.substr(file.at),9);saves::Snapshot original;payload(original);verifyAndAlignWorldExpansion(original,v9);
  saves::Archive before(false,{},9),after(false,{},9);before(original);after(v9);check(version==9&&before.bytes==after.bytes,"real v9 migration changes only scenery and preserves every other legacy byte including both RNG states");}
 auto stored=v9;stored.game.activateField(WorldLocation::Desert);stored.game.volcanoSceneryVersion=0;stored.game.volcanoState.props={};auto random=stored.game.rng,combat=stored.game.combatRng;stored.game.refreshVolcanoScenery();
 check(stored.game.volcanoState.props.size()>50&&stored.game.rng==random&&stored.game.combatRng==combat&&!stored.game.volcanoState.enemies[0].alive,"stored field scenery refresh preserves random streams and dead enemies");
 auto occupied=v9;occupied.game.player=occupied.game.props.front().pos;V position=occupied.game.player;occupied.game.volcanoSceneryVersion=0;occupied.game.refreshVolcanoScenery();
 check(distance(occupied.game.player,position)==0&&occupied.game.walkable(position),"layout refresh leaves a loaded hero in place without trapping them inside a new obstacle");
 for(bool active:{false,true}){
  saves::Snapshot old;auto& g=old.game;g.activateField(WorldLocation::Volcano);
  if(!active)g.activateField(WorldLocation::Desert);
  auto& decorations=active?g.props:g.volcanoState.props;
  const size_t clearCount=decorations.size();
  const V deck{lavaCenter(0,VolcanoBridges[0].y),VolcanoBridges[0].y};
  decorations.push_back({deck,16,.87f});
  decorations.push_back({deck+V{3.3f,4.4f},17,.97f});
  check(Game::volcanoPropCoversBridge(decorations.back()),"a stalagmite can overlap the bridge from outside its footprint");
  g.volcanoSceneryVersion=6;
  auto upgraded=saves::decode(saves::encode(old));
  decorations.resize(clearCount);g.volcanoSceneryVersion=VolcanoSceneryRevision;
  check(saves::encode(old)==saves::encode(upgraded),"revision six clears the crater and stalagmite without shifting other props or saved progress");
 }
 for(bool active:{false,true}){
  saves::Snapshot old;auto& g=old.game;g.activateField(WorldLocation::Volcano);
  auto expected=std::find_if(g.props.begin(),g.props.end(),[](const Prop& p){return volcanoLandmark(p.type);});
  check(expected!=g.props.end(),"new Caldera provides a landmark to occupy in the migration fixture");
  if(active)g.player=expected->pos;
  else g.activateField(WorldLocation::Desert);
  auto& original=active?g.props:g.volcanoState.props;
  original.erase(std::remove_if(original.begin(),original.end(),[](const Prop& p){return volcanoLandmark(p.type);}),original.end());
  g.volcanoSceneryVersion=7;
  auto migrated=saves::decode(saves::encode(old));
  auto& scenery=active?migrated.game.props:migrated.game.volcanoState.props;
  std::array<int,VolcanoLandmarkCount> received{};
  for(const auto& prop:scenery)if(volcanoLandmark(prop.type))received[prop.type-VolcanoLandmarkStart]++;
  check(std::all_of(received.begin(),received.end(),[](int count){return count==4;})&&
        (!active||migrated.game.walkable(g.player)),"revision seven gains the four designs without blocking the loaded hero");
  const auto once=saves::encode(migrated);
  check(saves::encode(saves::decode(once))==once,"new Caldera landmarks are added once");
  scenery.resize(original.size());g.volcanoSceneryVersion=VolcanoSceneryRevision;
  check(saves::encode(old)==saves::encode(migrated),"adding landmarks leaves existing scenery and all other save bytes intact");
 }
 auto legacy=saves::read("art/volcano/fixtures/legacy-v8.efs");
 check(!legacy.game.volcanoCreated&&!legacy.game.volcanoBossDead&&legacy.game.chests.size()==TreasureCount&&legacy.game.chests[6].location==WorldLocation::Swamp&&!legacy.game.marshCreated&&legacy.game.chests[4].location==WorldLocation::Volcano,"real v8 save gains an unexplored third realm and two fresh chests");roundtrip(legacy);
 auto oldBytes=saves::readBytes("art/volcano/fixtures/legacy-v8.efs");saves::Archive oldFile(true,oldBytes);std::string magic;int version;size_t size;uint64_t hash;oldFile(magic,version,size,hash);
 saves::Archive rawPayload(true,oldBytes.substr(oldFile.at),8);saves::Snapshot raw;rawPayload(raw);auto projected=legacy;
 auto cut=[](auto& a,const auto& b){a.enemies.resize(b.enemies.size());a.props.resize(b.props.size());};
 auto restoreDesertScenery=[](std::vector<Prop>& current,const std::vector<Prop>& previous){
  size_t index=0;
  for(const auto& old:previous){
   if(Game::legacyDesertGroveProp(old))continue;
   check(index<current.size()&&current[index].type==old.type&&current[index].size==old.size&&
         distance(current[index].pos,expectedDesertPosition(old))==0,"v8 desert keeps scenery outside the grove and chest corrections");
   ++index;
  }
  current=previous;
 };
 projected.game.enemies.resize(raw.game.enemies.size());
 if(raw.game.fieldLocation==WorldLocation::Forest)projected.game.props=raw.game.props;
 else if(raw.game.fieldLocation==WorldLocation::Desert)restoreDesertScenery(projected.game.props,raw.game.props);
 else projected.game.props.resize(raw.game.props.size());
 cut(projected.game.forestState,raw.game.forestState);projected.game.forestState.props=raw.game.forestState.props;
 projected.game.desertState.enemies.resize(raw.game.desertState.enemies.size());
 restoreDesertScenery(projected.game.desertState.props,raw.game.desertState.props);
 cut(projected.game.volcanoState,raw.game.volcanoState);
 projected.game.selectedSpell=raw.game.selectedSpell; // Restore only the intentionally cleared pre-lesson selection for byte comparison.
 projected.game.chests[ForestCircleChestId].pos=raw.game.chests[ForestCircleChestId].pos;
 auto projectOldHp=[](std::vector<Enemy>& restored,const std::vector<Enemy>& previous){
  check(restored.size()==previous.size(),"original v8 enemies survive world expansion");
  for(size_t i=0;i<previous.size();i++){
   auto& e=restored[i];const auto& old=previous[i];
   check(e.id==old.id&&e.alive==old.alive,"original v8 enemy identity and life state survive migration");
   projectLegacyHealth(e,old);
  }
 };
 projectOldHp(projected.game.enemies,raw.game.enemies);
 projectOldHp(projected.game.forestState.enemies,raw.game.forestState.enemies);
 projectOldHp(projected.game.desertState.enemies,raw.game.desertState.enemies);
 saves::Archive oldPayload(false,{},8);oldPayload(projected);
 check(version==8&&oldPayload.bytes==oldBytes.substr(oldFile.at),"legacy v8 migration preserves bytes outside intentional migrations");
 saves::Snapshot s;s.game.activateField(WorldLocation::Volcano);s.game.player=VolcanoArrival;s.game.collectedFragments=2;s.game.desertBossDead=true;s.game.dawnQuest=DawnQuest::AtTower;roundtrip(s);
 s.game.player=VolcanoFountains[0]+V{1.6f,0};s.game.mana=2;check(s.game.useFountain(0),"save fixture uses actual third-realm mana shrine");s.game.update(.05f,{},false);roundtrip(s);
 s.game.player=TreasureLayout[4].pos+V{1.6f,0};check(s.game.openChest(4)&&s.game.quickTransfer({Place::Chest,0,4}),"save fixture opens and loots actual third-realm chest");roundtrip(s);
 auto before=saves::encode(s);s.game.activateField(WorldLocation::Desert);roundtrip(s);s.game.activateField(WorldLocation::Volcano);
 check(s.game.chests[4].opened&&s.game.chests[4].loot[0].empty()&&s.game.volcanoFountainUsed[0],"stored third realm restores looted chest and consumed shrine after switching fields");
 auto encounter=s;encounter.game.enemies.clear();encounter.game.props.clear();encounter.game.player={16,50};float hp=enemyInfo(VolcanoBossType).health;
 encounter.game.enemies.push_back({VolcanoBossId,VolcanoBossType,{12,50},{12,50},hp,hp});encounter.game.enemies[0].eruptionCd=0;
 encounter.game.update(.05f,{},false);check(encounter.game.fissures.size()==3,"save fixture contains actual active eruption warnings");roundtrip(encounter);
 for(float offset:{-.000005f,0.f,.000005f}){
  auto contact=encounter;
  auto& g=contact.game;
  for(auto& f:g.fissures)f.age=VarkhorFirstFissure-.05f+offset;
  g.updateVolcanoAttacks(.05f,g.player,false,0);
  check(g.hp<g.maxHp()&&std::count_if(g.fissures.begin(),g.fissures.end(),
        [](const auto& f){return f.struck&&f.age>=f.delay;})==1,
        "the spent fissure and its clock agree in the impact frame");
  auto loaded=saves::decode(saves::encode(contact));
  loaded.game.updateVolcanoAttacks(.05f,loaded.game.player,false,0);
  check(loaded.game.hp==g.hp,"saving on a fissure impact cannot repeat its damage after loading");
 }
 for(int frames:{0,20}){
  auto stacked=encounter;
  auto& g=stacked.game;
  g.fissures[0].pos=g.fissures[2].pos=g.player;
  for(int n=0;n<frames;n++)g.updateVolcanoAttacks(.05f,g.player,false,0);
  auto restored=saves::decode(saves::encode(stacked));
  auto& loaded=restored.game;
  check(loaded.fissures.size()==1&&loaded.fissures[0].struck==(frames>0),"a legacy stack keeps the central warning and its impact state");
  for(int n=frames;n<26;n++)loaded.updateVolcanoAttacks(.05f,loaded.player,false,0);
  check(std::abs(loaded.hp-(loaded.maxHp()-loaded.incomingDamage(g.fissures[1].damage,DamageType::Magic)))<.001f,
        "loading before or after eruption cannot repeat damage");
 }
 auto resumed=saves::decode(saves::encode(encounter));for(int i=0;i<95;i++){encounter.game.update(1.f/60,{},false);resumed.game.update(1.f/60,{},false);}
 check(saves::encode(encounter)==saves::encode(resumed),"v9 restores exact eruption damage, expiry, movement and RNG");
 {
  auto punching=s;
  auto& g=punching.game;
  g.enemies={{VolcanoBossId,VolcanoBossType,{12,50},{12,50},hp,hp}};
  auto& boss=g.enemies.front();
  boss.strike=meleeRecovery(boss.type);
  boss.varkhorPunch={{10.4f,50.4f},4};
  boss.animation.faceAim(-1.6f,.4f,true);
  const auto restored=saves::decode(saves::encode(punching));
  const auto& saved=restored.game.enemies.front();
  check(saved.varkhorPunch.arm==4&&distance(saved.varkhorPunch.target,boss.varkhorPunch.target)==0&&
        saved.animation.targetAngle==boss.animation.targetAngle,"Varkhor retains the striking arm and impact aim");
  saves::Archive previous(false,{},31);
  previous(punching);
  saves::Archive envelope(false);
  std::string magic="EMBERFALL-SAVE";int version=31;
  size_t size=previous.bytes.size();uint64_t hash=saves::checksum(previous.bytes);
  envelope(magic,version,size,hash);
  const auto legacy=saves::decode(envelope.bytes+previous.bytes);
  check(legacy.game.enemies.front().varkhorPunch.arm==0&&legacy.game.enemies.front().strike==boss.strike,
        "version 31 preserves Varkhor's attack clock without a recorded punch target");
  boss.varkhorPunch.arm=6;
  rejects([&]{saves::encode(punching);},"invalid Varkhor striking arm rejected");
 }
 auto caster=s;caster.game.props.clear();caster.game.enemies.clear();caster.game.player={16,50};caster.game.enemies.push_back({2000,14,{12,50},{12,50},104,104});
 for(int i=0;i<35&&caster.game.cinders.empty();i++)caster.game.update(.02f,{},false);
 check(!caster.game.cinders.empty(),"save fixture contains a real caster projectile");roundtrip(caster);resumed=saves::decode(saves::encode(caster));
 for(int i=0;i<60;i++){caster.game.update(1.f/60,{},false);resumed.game.update(1.f/60,{},false);}check(saves::encode(caster)==saves::encode(resumed),"v9 resumes exact projectile trajectory and damage");
 s.tower.beginTalk(true,2,true);s.tower.enter(TowerPhase::Choice);roundtrip(s);check(s.tower.chooseVolcano(),"save fixture chooses volcanic teleport");roundtrip(s);
 auto invalid=s;invalid.game.volcanoCreated=false;rejects([&]{saves::encode(invalid);},"uninitialized active third realm refused");
 invalid=s;invalid.game.volcanoFountainUsed[0]=false;rejects([&]{saves::encode(invalid);},"draining unused third-realm shrine refused");
 // Keep a snapshot in the actual previous payload layout, then let the
 // versioned reader reconstruct an imp launch without changing a wraith bolt.
 for(int type:{FireImpType,AshWraithType}){
  auto shot=caster;shot.game.enemies[0].type=type;shot.game.cinders.clear();
  shot.game.launchCinder(shot.game.enemies[0]);shot.game.updateVolcanoAttacks(.12f,shot.game.player,false,0);
  const auto fresh=saves::decode(saves::encode(shot));
  check(fresh.game.cinders.size()==1&&fresh.game.cinders[0].aimRange==shot.game.cinders[0].aimRange&&
        fresh.game.cinders[0].castFacing==shot.game.cinders[0].castFacing,"v31 keeps the airborne spell's release range and facing");
  auto longShot=saves::decode(envelope(shot,71));
  longShot.game.player={13,56};
  longShot.game.updateVolcanoAttacks(1.3f,longShot.game.player,false,0);
  check(longShot.game.cinders.size()==1&&longShot.game.cinders[0].flown()>7,
        "an orb restored from v71 continues beyond its old range");
  roundtrip(longShot);
  saves::Archive old(false,{},30);old(shot);saves::Archive decodeOld(true,old.bytes,30);saves::Snapshot migrated;decodeOld(migrated);
  check(decodeOld.at==old.bytes.size()&&migrated.game.cinders.size()==1&&
        (migrated.game.cinders[0].aimRange>0)==(type==FireImpType),"v30 caster projectiles acquire the correct presentation from their owner");
  migrated.game.updateVolcanoAttacks(1.2f,migrated.game.player,false,0);
  check(migrated.game.explosions.size()==1&&migrated.game.explosions.front().wraith==(type==AshWraithType),"v30 orbs retain their caster on impact");
  if(!migrated.game.explosions.empty()){
   auto loaded=saves::decode(saves::encode(migrated));const auto& before=migrated.game.explosions[0];
   const auto& after=loaded.game.explosions[0];
   check(after.cinderHandWeight==before.cinderHandWeight&&after.cinderFacing==before.cinderFacing&&after.life==before.life&&distance(after.pos,before.pos)==0,"v31 retains world contact, height and life of a hostile fireburst");
  }
 }
 invalid=caster;invalid.game.cinders.push_back({{16,50},{2,0},4,20,2000});rejects([&]{saves::encode(invalid);},"invalid projectile speed refused");
 invalid=encounter;invalid.game.enemies[0].eruptionWindup=1.2f;rejects([&]{saves::encode(invalid);},"oversized eruption preparation refused");
}
