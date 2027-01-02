#include "../src/save_game.hpp"
#include "../src/developer_mode.hpp"
#include <iostream>
#include <future>
using namespace ember;
namespace fs=std::filesystem;
int checks=0;
void check(bool ok,const char* label){checks++;if(!ok)throw std::runtime_error(label);}
template<class F>void rejects(F fn,const char* label){bool rejected=false;try{fn();}catch(...){rejected=true;}check(rejected,label);}
void roundtrip(const saves::Snapshot& snapshot){auto bytes=saves::encode(snapshot);auto restored=saves::decode(bytes);check(saves::encode(restored)==bytes,"all serialized fields roundtrip exactly");auto a=snapshot.game.rng,b=restored.game.rng,c=snapshot.game.combatRng,d=restored.game.combatRng;for(int i=0;i<40;i++)check(a()==b()&&c()==d(),"both random streams continue exactly");}
std::string envelope(saves::Snapshot snapshot,int version){
 saves::Archive payload(false,{},std::min(version,saves::CurrentVersion)),file(false);
 payload(snapshot);
 std::string magic="EMBERFALL-SAVE";size_t size=payload.bytes.size();
 uint64_t hash=saves::checksum(payload.bytes);file(magic,version,size,hash);
 return file.bytes+payload.bytes;
}
#include "boar_save_tests.hpp"
#include "world_expansion_save_tests.hpp"
#include "audio_save_tests.hpp"
#include "spell_learning_save_tests.hpp"
#include "volcano_save_tests.hpp"
#include "enemy_ability_save_tests.hpp"
#include "marsh_campaign_tests.hpp"
#include "field_return_save_tests.hpp"

void launchOverlapSaveTests(){
 for(bool bow:{false,true}){
  saves::Snapshot s;
  auto& g=s.game;
  g.player={44,45};g.enemies.clear();g.props.clear();g.shrines={};
  g.learnedSpells=spellBit(Spell::Fireball);g.chooseSpell(Spell::Fireball);
  g.equipment[0]=item(Kind::Bow);g.bag[10]=item(Kind::Arrow,0,9);
  for(int id:{650,651}){
   auto e=g.makeEnemy(id,2,g.player+V{id==650?-.21f:2.55f,0});
   e.attack=2;e.windup=1.5f;g.enemies.push_back(e);
  }
  const auto original=g.enemies;
  if(bow){
   check(g.beginBow({1,0}),"draw the bow after passing an enemy");
   g.bowDrawTime=BowMinDrawTime;
   check(g.releaseBow(),"release while overlapping a rear enemy");
  }else check(g.spell({1,0}),"launch a spell while overlapping a rear enemy");
  auto legacy=saves::decode(envelope(s,65)).game;
  g.update(.005f,{},false);
  check(bow?g.arrows.size()==1:g.fireballs.size()==1,"a short first step leaves the projectile in flight");
  auto resumed=saves::decode(saves::encode(s)).game;
  for(Game* copy:{&g,&legacy,&resumed}){
   for(int f=0;f<45;++f)copy->update(1.f/60,{},false);
   check(copy->enemies[0].hp==original[0].hp&&copy->enemies[1].hp<original[1].hp,
         "a reload during launch neither spends a hit nor detonates a spell on a rear enemy");
  }
 }
}
void combatInterruptionSaveTests(){
 // Circle the target several times in either direction before a knockdown.
 for(int sign:{-1,1}){
  Game g;
  g.props.clear();g.player={30,30};
  g.enemies={g.makeEnemy(13,StoneGuardianType,{26,30})};
  for(int step=0;step<40;++step){
   const float angle=sign*step*AnimationPi/4;
   g.animation.faceAim(std::cos(angle)+2*std::sin(angle),2*std::sin(angle)-std::cos(angle),true);
   for(int frame=0;frame<6;++frame)g.animation.advanceFacing(1.f/60,0);
   check(std::abs(g.animation.facingAngle)<=AnimationPi,"circling a target keeps an equivalent bounded heading");
  }
  // An old save can resume just before landing, with no new turn between frames.
  g.animation.facingAngle+=sign*4*AnimationPi;
  const float heading=g.animation.facingAngle;
  const V origin=g.player-V{3,0};
  g.enemies.front().boulderCd=BoulderCooldown-BoulderMinFlight;
  g.boulders.push_back({origin,g.player,origin,0,BoulderMinFlight,0,0,5,13});
  g.updateBoulders(BoulderMinFlight,g.player);
  check(g.knockedBack()&&std::abs(std::remainder(g.heroKnockdownFacing-heading,2*AnimationPi))<.00001f,
        "the guardian preserves the orientation on impact after several turns");
  auto loaded=saves::decode(saves::encode({g,{},{},{}})).game;
  check(loaded.heroKnockdownFacing==g.heroKnockdownFacing&&loaded.heroKnockdownRemaining==g.heroKnockdownRemaining,
        "a save at the start of the fall preserves the knockdown");
  for(int frame=0;frame<120;frame++)loaded.update(1.f/60,{},false);
  check(!loaded.knockedBack()&&!loaded.dead(),"the hero can get up after loading");
 }
 for(const auto& shape:caldera_rifts::outlines){
  Game old;old.activateField(WorldLocation::Volcano);
  old.player=shape.points.front();
  auto restored=saves::decode(saves::encode({old,{},{},{}})).game;
  check(restored.walkable(restored.player)&&distance(old.player,restored.player)<=5.01f,"a save on a new chasm loads on the closest dry bank");
 }
 for(int type:{FireImpType,AshWraithType})for(float gap:{0.f,.00072f})for(bool roll:{false,true}){
  Game g;
  g.activateField(WorldLocation::Volcano);
  g.player=VolcanoArrival;
  g.enemies={g.makeEnemy(2033,type,g.player+V{gap,0})};
  g.enemies.front().animation.face(1,-1);
  if(roll)check(g.startRoll({0,1}),"start rolling through the caster");
  g.launchCinder(g.enemies.front());
  check(g.cinders.size()==1&&std::abs(length(g.cinders.front().velocity)-7.5f)<.001f,
        "a point-blank projectile always leaves the caster at full speed");
  auto loaded=saves::decode(saves::encode({g,{},{},{}})).game;
  const float hp=loaded.hp;
  loaded.updateVolcanoAttacks(1.f/60,loaded.player,loaded.rolling(),0);
  check(loaded.cinders.empty()&&(roll?loaded.hp==hp:loaded.hp<hp),
        "after loading, a point-blank shot resolves once and respects the dodge");
 }
}

void dialogueSaveTests(){
 saves::Snapshot expedition;
 auto& g=expedition.game;
 auto& talk=expedition.tower;
 g.collectedFragments=4;g.dawnQuest=DawnQuest::AtTower;
 g.bossDead=g.desertBossDead=g.volcanoBossDead=g.marshBossDead=true;
 g.enterMageTower();g.player=MagePosition;
 auto resume=[&](const auto& lines){
  beginEldrinTalk(talk,g);
  check(talk.dialogue().lines==lines.data(),"Eldrin recognizes this stage of the ridge expedition");
  talk.line=lines.size()-1;talk.age=.87f;
  auto restored=saves::decode(saves::encode(expedition));
  check(restored.tower.line==talk.line&&restored.tower.dialogue().lines==lines.data()&&
        restored.tower.visibleText()==talk.visibleText(),"the same speaker, hint and partial sentence survive a save");
 };
 resume(MarshCompletedTalk);
 talk.nextLine();check(talk.chooseRidge(),"choose the first ridge trip after the briefing");
 for(int i=0;i<12;i++)talk.update(.1f);
 check(talk.takeDesertArrival()&&g.travelToRidge()&&talk.phase==TowerPhase::TravelIn,"the first ridge trip changes the world during the fade");
 roundtrip(expedition);
 g.player=ridge::Portal;check(g.useRidgePortal(),"return to Eldrin before solving the mirrors");g.player=MagePosition;
 resume(RidgeStairsTalk);
 g.ridgeLight.steps=true;resume(RidgeGateTalk);
 g.ridgeLight.gate=true;g.ridgeLight.fork=1;resume(RidgeOwlTalk);
 g.owlFreed=true;resume(RidgeShardPendingTalk);
 g.collectedFragments=5;resume(RidgeCompletedTalk);
 check(std::string(towerChronicleText(1,g)).find("Sowa")!=std::string::npos,"the completed chronicle records the last guardian");

 // Older endings could also be saved during the short reveal after the ritual.
 talk.beginReturn(5);talk.enter(TowerPhase::Reveal);talk.age=.3f;talk.time=52;
 auto restored=saves::decode(saves::encode(expedition)).tower;
 restored.skip();
 check(restored.credits()&&restored.age==talk.age&&!restored.takeCompletion(),"the first instant of the credits survives loading and a stray click");
 talk.age=dawn_finale::CreditsTime-.08f;talk.time=52+talk.age;
 restored=saves::decode(saves::encode(expedition)).tower;
 restored.update(.04f);
 check(restored.credits()&&!restored.takeCompletion(),"resuming the last card preserves the remaining fade");
 restored.update(.05f);
 check(!restored.active()&&restored.takeCompletion()&&!restored.takeCompletion(),"a resumed ending completes exactly once");
}

void groundLifetimeTests(){
 saves::Snapshot s;
 Game& g=s.game;
 g.bag[2].shieldWear=6;
 for(size_t i=0;i<=saves::MaxEntries;++i){
  check(g.drop({Place::Bag,2},g.player)&&g.transfer({Place::Ground,g.ground.back().id},{Place::Bag,2}),
        "repeatedly drop and pick up a worn shield");
  g.sounds.clear();
 }
 check(g.ground.empty()&&g.bag[2].shieldWear==6,"pickups leave no invisible save entries");
 roundtrip(s);
 g.addGround(item(Kind::Mana,0,3),g.player);
 const Slot stack{Place::Ground,g.ground.back().id};
 g.bag[1]=item(Kind::Mana,0,98);
 check(g.takeGroundStack(stack,{Place::Bag,1},1)&&g.get(stack)&&g.get(stack)->count==2,"partial transfer keeps stack and ID");
 check(g.drop(stack,g.player+V{.4f,0})&&g.ground.size()==1&&g.get(stack)&&g.get(stack)->count==2,
       "repositioning loot keeps the same stack");
 g.mana=10;
 check(g.use(stack)&&g.get(stack)&&g.get(stack)->count==1,"consuming one unit preserves the rest");
 g.potionCd=0;
 check(g.use(stack)&&!g.get(stack)&&g.ground.empty(),"using the final unit removes only that ground slot");
 // Simulate a pre-cleanup save with empty slots surrounding real loot.
 g.addGround({},g.player);g.addGround(g.bag[2],g.player);g.bag[2]={};
 const int kept=g.ground.back().id;
 g.addGround({},g.player);
 auto loaded=saves::decode(saves::encode(s));
 check(loaded.game.ground.size()==1&&loaded.game.ground.front().id==kept&&
       loaded.game.ground.front().value.shieldWear==6&&loaded.game.nextGround==g.nextGround,
       "loading older empty records preserves live IDs, wear and the next ID");
 roundtrip(loaded);
}

void changedLootFootprints(){
 struct Site {int version;V point;};
 for(Site site:std::array<Site,5>{{{24,ForestRitualCircle},{36,TreasureLayout[MarshFerryChestId].pos},
                                  {36,TreasureLayout[MarshMillChestId].pos},{37,marsh::Fountains[0]},{37,marsh::Fountains[1]}}}){
  const auto realm=site.version==24?WorldLocation::Forest:WorldLocation::Swamp;
  for(bool stored:{false,true})for(bool alreadyMigrated:{false,true}){
   saves::Snapshot prior;
   auto& g=prior.game;
   if(realm==WorldLocation::Swamp)g.activateField(realm);
   else if(!alreadyMigrated)g.chests[ForestCircleChestId].pos={57,57};
   g.player=site.point+V{2,0};
   g.addGround(item(Kind::Mana,0,9),g.player);
   g.addGround(item(Kind::Shield),site.point);
   // The old layouts predate shield wear. Also cover a current save in
   // which a previous migration has already left the shield under a prop.
   const int wear=alreadyMigrated?6:0;
   g.ground.back().value.shieldWear=wear;
   const int stack=g.ground.back().id;
   auto foe=std::find_if(g.enemies.begin(),g.enemies.end(),[&](const Enemy& e){return e.type==(g.inMarsh()?MarshLeech:0);});
   check(foe!=g.enemies.end(),"an original inhabitant is present at the old site");
   foe->pos=site.point;g.level=10;g.hit(*foe,100000);g.settleEnemyDeaths();
   const int id=foe->id;
   if(stored)g.enterMageTower();
   auto loaded=saves::decode(alreadyMigrated?saves::encode(prior):envelope(prior,site.version));
   auto& field=loaded.game;
   if(stored)field.activateField(realm);
   else field.ensureEnemyFooting();
   const auto* body=field.findCorpse(id);
   check(body&&field.enemyPositionClear(body->pos,body->radius(),0)&&distance(body->pos,site.point)<2,
         "a body covered by a new chest or spring returns to the nearest clearing");
   check(field.ground.size()==2&&distance(field.ground.front().pos,site.point+V{2,0})==0&&
         field.walkable(field.ground.back().pos)&&distance(field.ground.back().pos,site.point)<2,
         "only the obstructed item moves, on both active and stored maps");
   field.player=field.ground.back().pos;
   auto again=saves::decode(saves::encode(loaded)).game;
   again.ensureEnemyFooting();
   const auto* next=again.findCorpse(id);
   const int room=again.stowTarget().index;
   check(next&&distance(body->pos,next->pos)==0&&distance(again.ground.back().pos,field.player)==0&&
         again.transfer({Place::Ground,stack},{Place::Bag,8})&&room>=0&&again.bag[room].kind==Kind::Shield&&
         again.bag[room].shieldWear==wear&&!again.get({Place::Ground,stack}),
         "a salvaged item keeps its wear and ID and can be collected once");
   again.player=next->pos;
   check(again.openCorpse(id),"the rescued body still opens after saving again");
  }
 }
 for(int floor=0;floor<TowerFloorCount;floor++)for(int dir:{-1,1}){
  saves::Snapshot old;auto& hero=old.game;
  hero.enterMageTower();hero.towerFloor=floor;
  if(!hero.stairPresent(dir))continue;
  hero.player=towerStairBase(dir)+V{.51f*dir,0};
  auto loaded=saves::decode(envelope(old,17));
  check(loaded.game.towerFloor==floor&&loaded.game.walkable(loaded.game.player)&&
        distance(hero.player,loaded.game.player)<.55f,"repair a save by an old stair post on its original floor");
 }
 for(bool away:{false,true}){
  saves::Snapshot prior;auto& g=prior.game;
  g.enterMageTower();g.towerFloor=MerchantFloor;g.player=TowerArrival;
  g.addGround(item(Kind::Mana,0,7),MerchantPosition);
  const int id=g.ground.back().id;
  g.towerFloor=1;g.addGround(item(Kind::Health),MerchantPosition);
  if(away){g.activateField(WorldLocation::Forest);g.player=ForestArrival;}
  auto loaded=saves::decode(envelope(prior,17));
  auto& ready=loaded.game;
  check(ready.ground.size()==2&&distance(ready.ground.back().pos,MerchantPosition)==0&&
        ready.ground.front().floor==MerchantFloor&&towerWalkable(ready.ground.front().pos,MerchantFloor)&&
        distance(ready.ground.front().pos,MerchantPosition)<1.1f,"only Miron's floor needs a new position for old loot");
  if(away)ready.enterMageTower();
  ready.towerFloor=MerchantFloor;ready.player=ready.ground.front().pos;
  const int before=ready.bagCount(Kind::Mana);
  check(ready.transfer({Place::Ground,id},{Place::Bag,8})&&ready.bagCount(Kind::Mana)==before+7&&!ready.get({Place::Ground,id}),"recover the old stack by Miron");
 }
}

void fieldInteractionSaveTests(){
 saves::Snapshot saved;
 auto& g=saved.game;
 g.player=g.chests[0].pos+V{1.5f,0};
 check(g.openNearestChest()&&g.chests[0].lidTimeLeft>0,"save begins at the latch");
 for(int i=0;i<6;i++)g.update(.05f,{},false);
 g.sounds.clear(); // AudioSystem drains the frame before the save menu opens.
 auto open=saves::decode(saves::encode(saved));
 const auto& c=open.game.chests[0];
 check(c.opened&&!c.lidTimeLeft&&open.game.openChest(c.id)&&open.game.sounds.empty()&&c.loot[0].kind==g.chests[0].loot[0].kind,
       "loading settles the lid without replaying audio or rerolling treasure");
 g.closeCorpse();
 g.player=g.speedShrine()->pos+V{1.5f,0};
 check(g.useSpeedShrine()&&g.speedShrine()->pulseLeft>0,"save begins in a shrine pulse");
 auto gift=saves::decode(saves::encode(saved));
 check(gift.game.speedShrine()->spent&&!gift.game.speedShrine()->pulseLeft&&gift.game.speedSeconds==Game::ShrineDuration,
       "resume a blessing without replaying the activation");
 g.enterMageTower();g.activateField(WorldLocation::Forest);
 check(!g.chests[0].lidTimeLeft&&!g.speedShrine()->pulseLeft&&g.chests[0].opened&&g.speedShrine()->spent,
       "field travel ends only the local visuals");
 g.activateField(WorldLocation::Desert);
 auto obelisk=std::find_if(g.props.begin(),g.props.end(),[](const auto& p){return p.type==10&&distance(p.pos,Game::SunObelisk)<.01f;});
 check(obelisk!=g.props.end(),"the obelisk no longer hides the desert lock");
 obelisk->pos={46,17};
 g.player=Game::SunObelisk;
 auto desert=saves::decode(saves::encode(saved));
 const auto& field=desert.game;
 check(field.walkable(g.player)&&distance(field.player,g.player)<.001f&&
       std::none_of(field.props.begin(),field.props.end(),[](const auto& p){return p.type==10&&distance(p.pos,{46,17})<.01f;}),
       "old obelisk clears the chest and avoids a saved hero at the new location");
}

// Keep the later snapshots off the stack while running campaign tests.
void campaignSaveTests(const fs::path& root){
  {
   saves::Snapshot visit;
   auto& g=visit.game;
   g.enterMageTower();g.dawnQuest=DawnQuest::AtTower;g.collectedFragments=1;
   g.player=CharmerPosition;
   auto migrated=saves::decode(envelope(visit,67)).game;
   check(migrated.cobraQuest==CobraQuest::Available&&migrated.walkable(migrated.player)&&
         migrated.charmerReachable(),"a v67 player at the hearth can move and meet Samir");
   g.player=migrated.player;
   check(g.acceptScales(),"the v67 visit admits a side quest");
   g.bag[5]=item(Kind::CobraScale,0,4);
   roundtrip(visit);
   auto quest=saves::decode(saves::encode(visit));
   check(quest.game.cobraQuest==CobraQuest::Accepted&&!quest.game.deliverScales(),"four scales cannot be exchanged after reload");
   quest.game.bag[7]=item(Kind::CobraScale,0,2);
   check(quest.game.deliverScales()&&quest.game.bagCount(Kind::CobraScale)==1,"save keeps the fifth scale and leaves the surplus");
   roundtrip(quest);
   quest.game.cobraQuest=static_cast<CobraQuest>(3);
   rejects([&]{saves::decode(envelope(quest,saves::CurrentVersion));},"invalid side quest state rejected");
  }
  groundLifetimeTests();
  changedLootFootprints();
  dialogueSaveTests();
  fieldReturnSaveTests();
  fieldInteractionSaveTests();
  launchOverlapSaveTests();
  combatInterruptionSaveTests();
  for(int hz:{72,125,240}){
   saves::Snapshot run;
   auto& g=run.game;g.enterMageTower();g.mana=0;
   for(int n=1;n<5*hz;n++)g.update(1.f/hz,{},false);
   auto saved=saves::decode(saves::encode(run));
   check(saved.game.mana==0,"a save on the last tick does not grant early mana");
   for(int n=0;n<10*hz+1;n++){
    saved.game.update(1.f/hz,{},false);
    check(saved.game.mana==1+n/(5*hz),"regeneration cadence survives a save one tick before recovery");
   }
  }
  {
   saves::Snapshot scout;
   scout.game=Game::newAdventure(12593,Difficulty::Normal);
   auto& g=scout.game;
   check(g.equipment[0].kind==Kind::Sword&&g.equipment[3].kind==Kind::Armor&&
         g.equipment[4].kind==Kind::Boots&&!g.bagCount(Kind::ScoutBoots)&&!g.bagCount(Kind::Boots),"campaign starts with one pair of travelling boots");
   g.equipment[1]=item(Kind::Helmet);g.equipment[2]=item(Kind::Shield);g.equipment[5]=item(Kind::Ring);
   const auto before=g.equipment;
   for(int i=0;i<EquipSize;i++)
    check(g.quickTransfer({Place::Equip,i})&&g.equipment[i].empty(),"each slot unequips without needing a replacement");
   auto loaded=saves::decode(saves::encode(scout));
   auto& h=loaded.game;
   check(h.damage()==2,"bare hands have a weak base strike after reload");
   for(int i=0;i<EquipSize;i++){
    auto found=std::find_if(h.bag.begin(),h.bag.end(),[&](Item it){return it.kind==before[i].kind;});
    check(h.equipment[i].empty()&&found!=h.bag.end()&&h.quickTransfer({Place::Bag,int(found-h.bag.begin())})&&
          h.equipment[i].kind==before[i].kind,"an empty saved slot accepts its old item");
   }
   for(auto& slot:h.bag)slot=item(Kind::Sword);
   check(!h.quickTransfer({Place::Equip,4})&&h.equipment[4].kind==Kind::Boots,"a full bag keeps footwear equipped");
  }
  {
   saves::Snapshot trophyRun;
   auto& g=trophyRun.game;
   check(developerStart(g,0,true),"start a DEV inventory with trophies");
   check(g.equipment[4].kind==Kind::ScoutBoots&&g.quickTransfer({Place::Equip,4}),"DEV starts with removable scout boots");
   for(auto kind:EnemyTrophies)check(g.bagCount(kind)==1,"initial DEV trophy catalogue is complete");
   check(developerStart(g,13,false),"move the DEV character to another realm");
   auto devLoad=saves::decode(saves::encode(trophyRun));
   check(devLoad.game.bagCount(Kind::DawnHeart)==1,"transfer and reload keep a single complete DEV heart");
   check(devLoad.game.equipment[4].empty()&&devLoad.game.bagCount(Kind::ScoutBoots)==1,
         "DEV travel and reload retain the single unequipped pair");
   const int progress=devLoad.game.dawnFragments();
   for(auto& v:devLoad.game.bag)if(v.kind==Kind::DawnHeart)v={};
   refreshDeveloperLoadout(devLoad.game);refreshDeveloperLoadout(devLoad.game);
   check(devLoad.game.bagCount(Kind::DawnHeart)==1&&devLoad.game.dawnFragments()==progress,
         "older DEV bags gain the heart once without collecting any quest fragments");
   for(auto difficulty:{Difficulty::Easy,Difficulty::Normal,Difficulty::Hard}){
    g.difficulty=difficulty;g.merchantArrows=8;
    const auto restored=saves::decode(saves::encode(trophyRun)).game;
    check(restored.merchantArrows==8,"shop refresh retains the purchased arrow stock");
    for(int i=0;i<int(MerchantOffers.size());++i){
     auto a=g.merchantOfferItem(i),b=restored.merchantOfferItem(i);
     check(a.kind==b.kind&&a.tier==b.tier,"Miron quotes the same goods after save and reload");
    }
   }
   for(auto kind:EnemyTrophies)check(devLoad.game.bagCount(kind)==1,"DEV travel and reload keep every trophy exactly once");
   saves::Snapshot ordinary;
   ordinary.game.bag[14]=item(Kind::OwlFeather,0,17);
   auto& enemies=ordinary.game.enemies;
   auto wolf=std::find_if(enemies.begin(),enemies.end(),[](const Enemy& e){return e.type==1;});
   check(wolf!=enemies.end(),"the forest contains a wolf for the trophy test");
   const auto wolfId=wolf->id;
   ordinary.game.hit(*wolf,10000);
   while(wolf->dying())ordinary.game.advanceEnemyDeaths(.05f);
   roundtrip(ordinary);
   auto restored=saves::decode(saves::encode(ordinary));
   const auto* body=restored.game.findCorpse(wolfId);
   check(restored.game.bagCount(Kind::OwlFeather)==17&&body&&std::count_if(body->loot.begin(),body->loot.end(),
         [](Item drop){return drop.kind==Kind::WolfFang&&drop.count==1;})==1,"save keeps a trophy stack and the uncollected fang on the wolf");
   wolf->loot={};
   auto looted=saves::decode(saves::encode(ordinary));
   const auto* oldBody=looted.game.findCorpse(wolfId);
   check(oldBody&&std::all_of(oldBody->loot.begin(),oldBody->loot.end(),[](Item drop){return drop.empty();}),
         "loading a previously empty corpse does not add a new trophy");
  }
  for(int mode=0;mode<3;++mode){
   saves::Snapshot scene;auto& g=scene.game;
   g.activateField(WorldLocation::Desert);
   const V old=DesertOasis+V{3.56f,-2.61f},now=DesertOasis+Game::OasisPalmOffset;
   auto palm=std::find_if(g.props.begin(),g.props.end(),[&](const Prop& p){return p.type==12&&distance(p.pos,now)<.01f;});
   check(palm!=g.props.end(),"the new oasis grove leaves the northeast bank open");
   palm->pos=old;
   if(mode==1)g.activateField(WorldLocation::Forest);
   if(mode==2)g.player=now;
   auto loaded=saves::decode(saves::encode(scene));
   auto& restored=loaded.game;
   const auto& scenery=mode==1?restored.desertState.props:restored.props;
   check(std::none_of(scenery.begin(),scenery.end(),[&](const Prop& p){return distance(p.pos,old)<.01f;}),
         "both stored and active desert saves open the former palm bottleneck");
   if(mode==2)check(distance(restored.player,now)<.001f&&restored.walkable(now),"migration leaves the traveller's occupied spot clear");
   roundtrip(loaded);
  }
  {
   saves::Snapshot scene;auto& g=scene.game;
   g.activateField(WorldLocation::Swamp);
   g.enemies={g.makeEnemy(122,BellKeeper,{88.24784088f,81.29808807f})};
   g.player={86.55078125f,82.99514771f};
   const V end{84.04055023f,85.50537872f},dir=normalized(end-g.player);
   for(int f=0;f<=480;f++)g.update(1.f/60,distance(end,g.player)<.08f?V{}:dir,false);
   check(!g.canSeePlayer(g.enemies[0])&&g.enemies[0].behavior==EnemyBehavior::Chase,
         "the keeper has rounded the lake beyond sight of the hero");
   auto loaded=saves::decode(saves::encode(scene));
   auto& world=loaded.game;auto& e=world.enemies[0];
   bool clear=true;
   for(int i=0;i<2400&&e.windup==0;i++){
    world.update(1.f/60,{},false);
    clear&=e.behavior==EnemyBehavior::Chase&&world.enemyPositionClear(e.pos,e.radius()-.0002f,0);
   }
   check(clear&&e.windup>0&&world.canSeePlayer(e),"the keeper rebuilds the long way around after loading");
  }
  {
   saves::Snapshot saved;
   auto& g=saved.game;g.player={14.48f,42.88f};
   g.enemies={g.makeEnemy(610,0,{9.15f,41})};
   g.update(1.f/30,{},false);
   const V lastSeen=g.player;
   g.player={14.48f,41};
   check(!g.canSeePlayer(g.enemies[0]),"a chest now hides the hero");
   auto loaded=saves::decode(saves::encode(saved));
   auto& world=loaded.game;
   auto& e=world.enemies[0];
   world.update(1.f/30,{},false);
   check(e.behavior==EnemyBehavior::Chase&&distance(e.patrolGoal,lastSeen)<.001f&&e.patrolWait>0,
         "loading preserves the last sighting while the target is behind cover");
   for(int i=0;i<240&&e.windup==0;i++)world.update(1.f/30,{},false);
   check(e.windup>0&&world.canSeePlayer(e),"the route is rebuilt after loading and the enemy regains sight");
  }
  {
   // A previous draw put a shrine too close to the rocks for the Dune.
   saves::Snapshot saved;
   auto& g=saved.game;g.activateField(WorldLocation::Desert);
   const V safe=g.speedShrine()->pos,old={90.94641f,113.3215f};
   g.shrines[Game::AttackGift][regionIndex(g.location)]={old,true};
   g.attackSeconds=42;
   auto* scorpion=g.findEnemy(1012);check(scorpion!=nullptr,"resident scorpion on the old map");
   scorpion->pos=safe-V{1.8f,0};scorpion->home=scorpion->patrolGoal=safe+V{1.8f,0};
   scorpion->behavior=EnemyBehavior::Return;scorpion->patrolGoalActive=true;
   auto loaded=saves::decode(saves::encode(saved));
   auto& world=loaded.game;world.ensureEnemyFooting();
   const auto* shrine=world.attackShrine();
   check(shrine&&shrine->spent&&world.attackSeconds==42&&distance(shrine->pos,old)>0&&
         distance(safe,world.speedShrine()->pos)==0&&distance(world.player,g.player)==0,
         "repair only the blocked shrine and preserve the player and blessing");
   const V repaired=shrine->pos;
   const float body=enemyInfo(DesertBossType).radius;
   for(int i=0;i<16;i++){
    const float a=AnimationPi*i/8.f;
    check(world.enemyPositionClear(repaired+V{std::cos(a),std::sin(a)}*(Game::ShrineRadius+body+.08f),body),
          "the Dune fits around the repaired site");
   }
   auto& actor=*world.findEnemy(1012);
   check(!actor.patrolGoalActive,"discard a saved return leg through a shrine");
   world.ensureEnemyFooting();
   check(distance(repaired,shrine->pos)==0,"re-entering the field keeps the repaired position stable");
   roundtrip(loaded);
   V next;
   check(world.homeWaypoint(actor,next)&&world.clearEnemySegment(actor.pos,next,actor.radius()),
         "the new return leg clears the shrine");
  }
  {
   saves::Snapshot saved;
   auto& g=saved.game;g.activateField(WorldLocation::Desert);
   const V chest=g.chests[2].pos;
   g.player=chest+V{0,.7f};
   auto* scorpion=g.findEnemy(1012);check(scorpion!=nullptr,"the oasis scorpion exists");
   scorpion->home=scorpion->pos=chest+V{1,0};
   auto loaded=saves::decode(saves::encode(saved));
   auto& world=loaded.game;world.ensureEnemyFooting();
   check(world.walkable(world.player)&&distance(world.player,g.player)<.4f&&world.chestReachable(2),
         "reload clears the hero's feet without leaving the chest");
   const auto& e=*world.findEnemy(1012);
   check(distance(e.pos,chest)>=ChestRadius+e.radius()&&distance(e.home,chest)>=ChestRadius+e.radius(),
         "restoring the field clears both the live scorpion and its old patrol anchor");
   roundtrip(loaded);
  }
  {
   saves::Snapshot crossing;
   auto& g=crossing.game;
   g.activateField(WorldLocation::Ridge);g.ridgeLight.steps=true;
   const V across=normalized(ridge::BridgeB-ridge::BridgeA);
   for(const auto& post:ridge::bridgePosts()){
    const V at=post.center;
    const V entry=post.x<768?ridge::BridgeA:ridge::BridgeB;
    check(!g.walkable(at)&&g.walkable(entry),"solid rope post, open bridge entrance");
    if(post.front()){
     for(int i=0;i<=12;++i){
      const float t=i/12.f;
      check(!g.walkable(at+(post.base-at)*t)&&!g.walkable(post.base+(post.brace-post.base)*t),"full timber and diagonal brace block entry");
     }
    }
    g.player=at;
    const auto loaded=saves::decode(saves::encode(crossing));
    check(loaded.game.walkable(loaded.game.player)&&distance(at,loaded.game.player)<1.1f,"recover an old position inside a rope post locally");
    for(int dir=0;dir<8;++dir){
     V outward{std::cos(dir*.78539816f),std::sin(dir*.78539816f)};
     g.player=at+outward*1.1f;
     if(!g.walkable(g.player))continue;
     g.move(outward*(-1.1f));
     check(g.walkable(g.player)&&distance(g.player,at)>=ridge::BridgePostRadius+HeroBodyRadius-.001f,"movement cannot enter a bridge support from any side");
    }
   }
   for(float sign:{-1.f,1.f}){
    const V start=sign>0?ridge::BridgeA:ridge::BridgeB,end=sign>0?ridge::BridgeB:ridge::BridgeA;
    g.player=start-across*sign;
    g.move(across*(sign*(distance(start,end)+2)));
    check(distance(g.player,end+across*sign)<.10f,"both approaches and the full central lane stay open");
   }
  }
  marshCampaignTests();
  marshRootsTests();
  enemyAbilitySaveTests();
  worldExpansionSaveTests();
  audioSaveTests();
  spellLearningSaveTests();
  check(!fs::exists(root),"fresh isolated test directory");fs::create_directories(root);
  boarSaveTests();
  volcanoSaveTests();
}

static void overlappingSaveTests(const fs::path& root,const saves::Snapshot& source){
 saves::Store store(root/"overlapping");
 auto base=source;base.game.gold=21;store.save(0,base);
 const auto file=store.path(0);
 auto pending=file;pending+=L".tmp";
 auto occupied=file;occupied+=L".tmp-0";
 auto backup=file;backup+=L".bak";
 saves::atomicWrite(pending,"earlier process");
 saves::atomicWrite(occupied,"reserved name");
#ifdef _WIN32
 // Two windows may reach the same slot while either is refreshing its menu.
 auto a=base,b=base;a.game.gold=71;b.game.gold=90;
 std::promise<void> start;auto ready=start.get_future().share();
 auto other=std::async(std::launch::async,[&]{ready.wait();store.save(0,b);});
 start.set_value();store.save(0,a);
 const auto inspected=store.inspect(0);
 other.get();
 const auto now=store.load(0).game.gold;
 const auto prior=store.readSlot(backup).game.gold;
 check(inspected.valid&&!inspected.backup,"menu can read a slot while two writes are pending");
 check((now==71&&prior==90)||(now==90&&prior==71),"latest save and its immediate predecessor survive concurrent writes");
#else
 store.save(0,base);
#endif
 check(saves::readBytes(pending)=="earlier process"&&saves::readBytes(occupied)=="reserved name",
       "commit never replaces or removes an existing scratch file");
}

void snapshotSaveTests(const fs::path& root){
  for(bool reverse:{false,true}){
   saves::Snapshot stepping;auto& g=stepping.game;
   g.player={20,20};g.props.clear();g.enemies.clear();g.forage.clear();
   for(int i=0;i<14;i++)g.update(1.f/60,{1,0},false,true);
   if(reverse)for(int i=0;i<6;i++)g.update(1.f/60,{1,0},false,false);
   auto loaded=saves::decode(saves::encode(stepping));
   check(g.animation.runBlend>0&&g.animation.runBlend<1,"save contains a partial walk-to-run transition");
   for(int i=0;i<25;i++){
    g.update(1.f/60,{1,0},false,i<9);
    loaded.game.update(1.f/60,{1,0},false,i<9);
    const auto& a=loaded.game.animation;
    check(distance(g.player,loaded.game.player)==0&&g.animation.runBlend==a.runBlend&&
          g.animation.phase==a.phase&&g.animation.swordStow==a.swordStow,
          "restored pace, foot phase and weapon attachment resume exactly through a Shift reversal");
   }
  }
  for(int type:{StoneGuardianType,DesertBossType,VolcanoBossType,10,14,CinderhornType,BoarType,DuneJackalType,GlassReaperType}){
   saves::Snapshot summoned;
   Game& g=summoned.game;
   check(developerStart(g,type==StoneGuardianType||type==BoarType?13:0,true),"start a DEV realm outside the creature's native habitat");
   g.player={20,20};g.facing={1,0};g.props.clear();g.enemies.clear();
   check(summonDeveloperEnemy(g,type),"spawn a creature to test special attacks and save");
   auto& e=g.enemies.back();
   const int id=e.id;
   // Place the caster inside every tested ability's range, including the longer charge startup.
   e.pos=e.home=g.player+V{3.f,0};
   e.boulderCd=e.eruptionCd=e.boarChargeCd=e.abilityCd=0;e.sandPrisonCd=0;
   for(int i=0;i<150;i++){
    g.update(1.f/60,{},false);
    if(!g.boulders.empty()||g.sandTrapped()||!g.fissures.empty()||!g.venomGlobs.empty()||!g.cinders.empty()||
       e.chargeBusy()||(newDesertEnemy(type)&&e.strike>0))break;
   }
   check(type==StoneGuardianType?!g.boulders.empty():type==DesertBossType?g.sandTrapped():
         type==VolcanoBossType?!g.fissures.empty():type==10?!g.venomGlobs.empty():
         type==14?!g.cinders.empty():newDesertEnemy(type)?e.strike>0:e.chargeBusy(),
         (std::string(enemyInfo(type).name)+" uses its attack outside its native realm").c_str());
   const auto restored=saves::decode(saves::encode(summoned));
   check(restored.game.developerSession&&restored.game.enemies.back().id==id&&restored.game.enemies.back().type==type&&
         restored.game.boulders.size()==g.boulders.size()&&restored.game.sandTrapped()==g.sandTrapped()&&
         restored.game.fissures.size()==g.fissures.size()&&restored.game.venomGlobs.size()==g.venomGlobs.size()&&
         restored.game.cinders.size()==g.cinders.size()&&restored.game.enemies.back().strike==e.strike,
         "a DEV save preserves the summoned enemy and its active attack");
   if(type==StoneGuardianType){
    for(int frame=0;frame<90&&!g.knockedBack();frame++)g.update(1.f/60,{},false);
    check(g.knockedBack()&&g.inDesert(),"summoned guardian knocks down the DEV hero in the desert");
    const auto afterImpact=saves::decode(saves::encode(summoned));
    check(afterImpact.game.heroKnockdownRemaining==g.heroKnockdownRemaining&&afterImpact.game.hp==g.maxHp(),
          "save after a cross-realm boulder impact keeps the knockdown and full health");
   }
  }
  saves::Snapshot s;roundtrip(s);
  {
   saves::Snapshot devHit;
   check(developerStart(devHit.game,0,true),"start the DEV save with a live hit reaction");
   const auto hp=devHit.game.hp;
   devHit.game.takeMonsterDamage(20,devHit.game.player,.2f,{1,0});
   const auto restored=saves::decode(saves::encode(devHit));
   check(restored.game.hp==hp&&restored.game.hitReactionProgress()==0&&restored.game.effects.back().text=="TRAFIENIE",
         "save during a DEV hit keeps the visible reaction and full health");
  }
  auto recoil=s;
  recoil.game.player={20,20};recoil.game.props.clear();recoil.game.enemies.clear();
  const V recoilOrigin=recoil.game.player;
  recoil.game.takeMonsterDamage(4,recoil.game.player,.2f,{1,1});
  recoil.game.advanceHeroHitReaction(.05f);
  const auto recoilBytes=saves::encode(recoil);
  auto resumed=saves::decode(recoilBytes);
  check(recoil.game.hitReactionProgress()>0&&resumed.game.hitReactionProgress()==recoil.game.hitReactionProgress()&&
        distance(resumed.game.heroHitDirection,recoil.game.heroHitDirection)==0&&distance(resumed.game.player,recoilOrigin)==0&&
        saves::encode(resumed)==recoilBytes,"saving during the lean retains its exact phase, direction, position and damage");
  bool sameLean=true;
  for(int i=0;i<20;i++){
   recoil.game.update(1.f/60,{},false);resumed.game.update(1.f/60,{},false);
   sameLean&=resumed.game.hitReactionProgress()==recoil.game.hitReactionProgress()&&distance(resumed.game.player,recoilOrigin)==0;
  }
  check(sameLean&&resumed.game.hitReactionProgress()<0&&saves::encode(recoil)==saves::encode(resumed),
        "loading mid-lean completes the same reaction in place");
  auto fallen=s;
  auto& body=fallen.game.enemies.front();
  body.animation.direction=Direction::E;
  fallen.game.hit(body,10000,DamageType::Physical,false,flankImpulse(body.animation,-1));fallen.game.advanceEnemyDeaths(.05f);
  check(body.dying()&&body.deathProgress()>0,"save fixture contains a partially animated death");
  const auto settled=saves::decode(saves::encode(fallen));
  const auto* loaded=settled.game.findCorpse(body.id);
  check(loaded&&!loaded->dying()&&loaded->loot[0].kind==body.loot[0].kind&&settled.game.kills==fallen.game.kills&&
        loaded->deathSide()==-1&&distance(loaded->deathDirection,body.deathDirection)<.0001f,
        "reloading during a death restores the settled body, its side, the kill and the rolled loot");
  saves::Archive previousBody(false,{},27),bodyHeader(false);
  previousBody(fallen);
  std::string saveMagic="EMBERFALL-SAVE";int previousVersion=27;size_t bodySize=previousBody.bytes.size();
  uint64_t bodyHash=saves::checksum(previousBody.bytes);
  bodyHeader(saveMagic,previousVersion,bodySize,bodyHash);
  const auto importedBody=saves::decode(bodyHeader.bytes+previousBody.bytes);
  const auto* older=importedBody.game.findCorpse(body.id);
  check(older&&length(older->deathDirection)==0&&older->loot[0].kind==body.loot[0].kind,"old saves retain bodies and loot with a default resting side");
  for(int k=int(Kind::SlimeBlade);k<FirstSpecialArrow;k++){
   const Kind kind=Kind(k);const int slot=gearSlot(kind);
   auto extra=s;extra.game.bag[10]=item(kind,2);extra.game.equipment.at(slot)=item(kind,1);
   if(kind>=Kind::TrailFalchion)extra.game.chests[0].loot[0]=item(kind);
   if(kind>=Kind::TrailFalchion&&slot==0)extra.game.weaponWheel[6]={kind,1};
   extra.game.enemies[0].alive=false;extra.game.enemies[0].hp=0;extra.game.enemies[0].loot[14]=item(kind);roundtrip(extra);
   check(saves::decode(saves::encode(extra)).game.bag[10].kind==kind,"every new item ID persists in bags, equipment and corpse loot");
  }
  auto spear=s;
  spear.game.props.clear();spear.game.player={20,20};spear.game.equipment[0]=item(Kind::DawnSpear);
  spear.game.enemies.resize(1);auto& target=spear.game.enemies[0];
  target.pos=target.home=spear.game.player+V{1.64f,0};target.hp=target.maxHp=150;target.windup=3;
  check(spear.game.attack({1,0}),"save fixture starts a real spear thrust");
  for(int i=0;i<SpearImpactFrame-1;i++)spear.game.update(1.f/60,{},false);
  auto beforeContact=saves::decode(saves::encode(spear));
  beforeContact.game.update(1.f/60,{},false);
  check(beforeContact.game.enemies[0].hp<150&&
        std::count_if(beforeContact.game.sounds.begin(),beforeContact.game.sounds.end(),
            [](auto e){return e.cue==Cue::DawnSpearImpact;})==1,"loading before impact resolves the correct spear strike once");
  auto afterContact=saves::decode(saves::encode(beforeContact));afterContact.game.sounds.clear();
  for(int i=0;i<10;i++)afterContact.game.update(1.f/60,{},false);
  check(afterContact.game.enemies[0].hp==beforeContact.game.enemies[0].hp&&
        std::none_of(afterContact.game.sounds.begin(),afterContact.game.sounds.end(),
            [](auto e){return e.cue==Cue::DawnSpearImpact;}),"loading in recovery does not repeat the spear hit");
  auto assignments=s;assignments.game.skillAssigned={false,true,false};
  auto weaponSkills=s;weaponSkills.game.skillRanks={1,2,1,3,4,5};weaponSkills.game.weaponSkillCds={.4f,.7f,1.3f};
  auto loadedSkills=saves::decode(saves::encode(weaponSkills)).game;
  check(loadedSkills.skillRanks==weaponSkills.game.skillRanks&&loadedSkills.weaponSkillCds==weaponSkills.game.weaponSkillCds,
        "all weapon skill ranks and separate cooldowns survive save and load");
  check(saves::decode(saves::encode(assignments)).game.skillAssigned==assignments.game.skillAssigned,"skill slot choices persist in current saves");
  assignments.game.potionAssigned={Kind::Health,Kind::None};
  check(saves::decode(saves::encode(assignments)).game.potionAssigned==assignments.game.potionAssigned,"potion assignment and unassignment persist in current saves");
  {
   auto older=s;older.game.bag.resize(25);older.game.bag.back()=item(Kind::Sword);
   auto pack=saves::decode(envelope(older,68)).game;
   check(pack.bag.size()==30&&pack.bag[24].kind==Kind::Sword&&pack.bag[29].empty(),"legacy normal character gains a free row");
   for(int n=30;n<=45;n+=5){
    auto expanded=s;expanded.game.bag.resize(n);expanded.game.bag.back()=item(Kind::Health,0,4);
    auto restored=saves::decode(saves::encode(expanded)).game;
    check(restored.bag.size()==n&&restored.bag.back().count==4&&restored.nextBagPrice()==(n==45?0:BagUpgradePrices[(n-30)/5]),"capacity, last item and next upgrade persist");
   }
   older.game.bag.resize(31);
   rejects([&]{saves::encode(older);},"refuse partial normal rows");
  }
  auto dev=s;dev.game.developerSession=true;dev.game.level=100;dev.game.hp=dev.game.maxHp();dev.game.mana=dev.game.maxMana();
  dev.game.bag.resize(2*BagSize);dev.game.bag.back()=item(Kind::DawnSpear,2);
  saves::Store standardStore(root/"profiles"),developerStore(root/"profiles",true);
  standardStore.save(0,s);developerStore.save(0,dev);
  auto ordinary=standardStore.load(0).game,restoredDev=developerStore.load(0).game;
  check(!ordinary.developerSession&&ordinary.bag.size()==InitialBagSlots&&ordinary.hp==100&&ordinary.mana==100,
        "developer saves leave normal progress and capacity in the ordinary slot");
  check(restoredDev.developerSession&&restoredDev.bag.size()==2*BagSize&&restoredDev.bag.back().kind==Kind::DawnSpear&&
        restoredDev.bag.back().tier==2&&restoredDev.hp==920&&restoredDev.mana==510,
        "developer slot roundtrips later pages, gear and developer resources");
  for(int capacity:{400,405,410,415}){
   auto staged=dev;staged.game.bag.resize(capacity);staged.game.bag.back()=item(Kind::Sword,1);
   auto loaded=saves::decode(saves::encode(staged)).game;refreshDeveloperLoadout(loaded);
   check(int(loaded.bag.size())==capacity&&loaded.bag.back().kind==Kind::Sword&&
         loaded.nextBagPrice()==(capacity==415?0:BagUpgradePrices[(capacity-400)/5]),"DEV purchased rows survive a catalogue refresh");
  }
  refreshDeveloperLoadout(restoredDev);
  check(restoredDev.bag.size()==400&&restoredDev.bag[49].kind==Kind::DawnSpear,"loading a legacy DEV pack reserves 400 slots");
  rejects([&]{standardStore.save(0,dev);},"developer session cannot overwrite a normal slot");
  saves::atomicWrite(standardStore.path(1),saves::encode(dev));
  rejects([&]{standardStore.load(1);},"a developer file copied into a normal slot is refused");
  auto legacy=saves::read("art/gameplay/guardian/fixtures/legacy-v1.efs");
  check(distance(legacy.game.player,{8,19})==0&&legacy.game.hp==57&&legacy.game.gold==123&&legacy.game.bag[8].kind==Kind::GuardianSword,"real pre-change v1 save preserves existing position and inventory");
  check(legacy.game.boulders.empty()&&legacy.game.enemies.back().boulderCd==BoulderFirstDelay,"v1 saves receive safe default boss timers");roundtrip(legacy);
  auto legacy2=saves::read("art/gameplay/guardian/fixtures/legacy-v2.efs");
  check(legacy2.game.enemies[0].boulderWindup>0&&!legacy2.game.knockedBack()&&length(legacy2.game.heroKnockback)==0,"real previous v2 player save retains its pending throw with safe recoil defaults");roundtrip(legacy2);
  auto legacy3=saves::read("art/gameplay/guardian/fixtures/legacy-v3.efs");
  check(legacy3.game.knockedBack()&&legacy3.game.heroKnockbackRemaining>0&&legacy3.game.knockdownProgress()<0,"real v3 mid-slide save loads with no invented fall progress");roundtrip(legacy3);
  auto legacy4=saves::read("art/gameplay/guardian/fixtures/legacy-v4.efs");
  check(legacy4.game.knockedBack()&&legacy4.game.heroKnockdownRemaining>HeroKnockdownDuration-.1f&&legacy4.game.heroKnockbackRemaining>.45f,"real v4 save migrates normalized fall and slide clocks into the current clip");roundtrip(legacy4);
  auto legacy5=saves::read("art/gameplay/guardian/fixtures/legacy-v5.efs");
  check(legacy5.game.knockedBack()&&legacy5.game.heroKnockdownRemaining<=HeroKnockdownDuration&&legacy5.game.fountainUsed==std::array<bool,FountainCount>{},"v5 fall migrates into faster recovery and unused fountains");roundtrip(legacy5);
  auto legacy6=saves::read("art/gameplay/guardian/fixtures/legacy-v6.efs");check(legacy6.game.fountainUsed[0]&&legacy6.game.fountainUsed[1]&&legacy6.game.merchantArrows==20,"real v6 save preserves exhausted fountains and adds finite shop stock");roundtrip(legacy6);
  auto throwing=s;throwing.game.props.clear();throwing.game.player=ForestGuardian+V{4,0};auto& guardian=throwing.game.enemies.back();guardian.boulderCd=0;
  for(auto& e:throwing.game.enemies)if(e.type!=3)e.alive=false;
  throwing.game.update(.05f,{},false);check(guardian.boulderWindup>0,"save fixture contains an actual pending boss throw");roundtrip(throwing);
  while(throwing.game.boulders.empty())throwing.game.update(.05f,{},false);
  throwing.game.update(.05f,{},false);roundtrip(throwing);
  auto continued=saves::decode(saves::encode(throwing));
  auto shattering=throwing;while(shattering.game.boulderImpacts.empty())shattering.game.update(.05f,{},false);
  check(shattering.game.knockedBack(),"actual throw creates a live impulse before saving");roundtrip(shattering);
  auto recoilRestored=saves::decode(saves::encode(shattering));auto fractureSnapshot=shattering;
  for(float elapsed:{.7f,1.4f}){
   auto fallen=shattering;for(int i=0;i<int(elapsed/.05f+.1f);i++)fallen.game.update(.05f,{},false);
   check(fallen.game.knockedBack()&&fallen.game.heroKnockbackRemaining==0,"save fixture is lying or standing up after the slide");roundtrip(fallen);
   auto restored=saves::decode(saves::encode(fallen));for(int i=0;i<30;i++){fallen.game.update(.05f,{},false);restored.game.update(.05f,{},false);}
   check(saves::encode(fallen)==saves::encode(restored),"mid-lying and mid-get-up saves continue identically through restored control");
  }
  for(int i=0;i<172;i++){shattering.game.update(1.f/60,{},false);recoilRestored.game.update(1.f/60,{},false);}
  check(saves::encode(shattering)==saves::encode(recoilRestored)&&!shattering.game.knockedBack(),"v6 resumes the backfall and quicker get-up, health and RNG");
  shattering=fractureSnapshot;for(int i=0;i<4;i++)shattering.game.update(.05f,{},false);
  check(shattering.game.boulderImpacts.size()==1&&shattering.game.boulderImpacts[0].progress()>0,"save fixture contains an actual mid-fracture animation");roundtrip(shattering);
  auto fragmentsRestored=saves::decode(saves::encode(shattering));
  for(int i=0;i<30;i++){shattering.game.update(.05f,{},false);fragmentsRestored.game.update(.05f,{},false);}
  check(saves::encode(shattering)==saves::encode(fragmentsRestored),"current save resumes identical fragment phase, expiry, health and RNG");
  for(int i=0;i<30;i++){throwing.game.update(.05f,{},false);continued.game.update(.05f,{},false);}
  check(saves::encode(throwing)==saves::encode(continued),"midair save resumes the identical trajectory, damage, knockback and cooldown");
  s.game.level=5;s.game.xp=47;s.game.gold=567;s.game.attributePoints=5;s.game.skillPoints=1;s.game.allocationRequired=true;
  s.game.bag[8]=item(Kind::GuardianSword,2);s.game.equipment[1]=item(Kind::GuardianHelmet);s.game.hp=37;s.game.mana=42;
  s.game.chests[0].opened=true;s.game.chests[0].loot[0]={};s.game.hit(s.game.enemies[1],10000);s.game.forage[0].value={};
  s.game.addGround(item(Kind::WolfFang,0,2),s.game.player);s.game.rng();s.game.combatRng();roundtrip(s);
  s.game.activateField(WorldLocation::Desert);s.game.collectedFragments=1;s.game.dawnQuest=DawnQuest::AtTower;s.game.player=DesertArrival;
  s.game.chests[2].opened=true;s.game.chests[2].loot[1]={};s.game.hit(s.game.enemies[0],10000);roundtrip(s);
  s.game.enterMageTower();s.game.towerFloor=4;s.game.towerRuneMask=7;roundtrip(s);
  s.game.activateField(WorldLocation::Forest);check(!s.game.enemies[1].alive&&s.game.forage[0].value.empty(),"forest state persisted across regions");roundtrip(s);
  s.game.activateField(WorldLocation::Desert);check(!s.game.enemies[0].alive,"desert corpse persisted across regions");roundtrip(s);
  s.game.enterMageTower();s.game.dawnQuest=DawnQuest::Returning;s.game.towerReturnPending=true;
  for(int phase=0;phase<9;phase++){s.tower={};s.tower.phase=TowerPhase(phase);s.tower.returning=true;s.tower.age=.17f;s.tower.time=4;s.tower.line=2;roundtrip(s);}
  s.tower={};for(int phase=0;phase<6;phase++){s.intro={};s.intro.phase=IntroPhase(phase);s.intro.line=7;s.intro.age=.28f;s.intro.time=9;s.intro.revealed=true;roundtrip(s);}s.intro={};
  auto combat=s;combat.game.arrows.push_back({{15,15},{2,3},7,24,true,3,{2,4},true});combat.game.fireballs.push_back({{16,16},{3,2},6,32,true});combat.game.explosions.push_back({{17,17},.12f});combat.game.pierceFlashes.push_back({{18,18},.17f});combat.game.healingCd=.3f;combat.game.rollCd=.9f;combat.game.sandPrisonRemaining=2;combat.game.weaponWheel[4]={Kind::MirageBow,2};roundtrip(combat);
  combat.game.hp=0;roundtrip(combat);
  auto bytes=saves::encode(s);
  for(size_t i=0;i<85;i++)rejects([&]{saves::decode(bytes.substr(0,i));},"truncated headers/payload rejected");
  for(size_t i:{bytes.size()/4,bytes.size()/2,bytes.size()-1})rejects([&]{saves::decode(bytes.substr(0,i));},"truncated world rejected");
  for(size_t i=0;i<bytes.size();i+=std::max(size_t(1),bytes.size()/64)){auto corrupt=bytes;corrupt[i]^=0x5a;rejects([&]{saves::decode(corrupt);},"modified save rejected");}
  rejects([&]{saves::decode(bytes+"extra");},"trailing bytes rejected");
  rejects([&]{saves::decode(std::string(saves::MaxBytes+1,'x'));},"oversized save rejected");
  auto invalid=s;invalid.game.bag[0].kind=Kind(999);rejects([&]{saves::encode(invalid);},"invalid item rejected");
  invalid=s;invalid.intro.phase=IntroPhase::Dialogue;invalid.intro.line=999;rejects([&]{saves::encode(invalid);},"invalid dialogue index rejected");
  invalid=s;invalid.game.player.x=std::numeric_limits<float>::quiet_NaN();rejects([&]{saves::encode(invalid);},"nonfinite position rejected");
  invalid=s;invalid.game.enemies.push_back(invalid.game.enemies[0]);rejects([&]{saves::encode(invalid);},"duplicate enemy ID rejected");
  invalid=s;invalid.game.equipment[0]=item(Kind::Boots);rejects([&]{saves::encode(invalid);},"wrong equipment slot rejected");
  auto powerBow=s;powerBow.game.equipment[0]=item(Kind::Bow);powerBow.game.lastBowPower=true;
  powerBow.game.bowReleaseTime=.20f;powerBow.game.arrows.push_back({{15,15},{24,0},7,32,false,1,{},false,true});
  auto savedPower=saves::decode(saves::encode(powerBow)).game;
  check(savedPower.arrows[0].power&&savedPower.activePowerVisual()==PowerStyle::Bow,"saved power arrow keeps its trail and bow recoil");
  {
   saves::Snapshot active;auto& actor=active.game;
   actor.beginAttackCooldown(powerAttack(PowerStyle::Spear).cooldown);
   actor.attackCd*=.75f;
   actor.equipment[0]=item(Kind::Bow);
   const auto restored=saves::decode(saves::encode(active)).game;
   check(std::abs(restored.attackCooldownFraction()-.75f)<.00001f&&restored.attackCd==actor.attackCd,
         "a weapon switch and reload preserve the original attack bar and remaining lock");
   const auto old=saves::decode(envelope(active,66)).game;
   check(old.attackCd==actor.attackCd&&old.attackCooldownFraction()==1,"legacy attack timers neither overflow nor lose time");
   actor.attackCooldownTotal=0;
   rejects([&]{saves::decode(envelope(active,saves::CurrentVersion));},"refuse an invalid attack recovery scale");
  }
  for(auto style:{PowerStyle::Sword,PowerStyle::Axe}){
   saves::Snapshot snapshot;
   const auto& attack=powerAttack(style);
   snapshot.game.equipment[0]=item(attack.weapon);
   snapshot.game.meleeDuration=attack.duration;
   snapshot.game.swing=attack.duration-.06f;
   auto restored=saves::decode(saves::encode(snapshot)).game;
   check(restored.activePowerMelee()==style&&std::abs(restored.powerVisualAge()-.06f/attack.duration)<.001f,
         "an existing charged melee clock restores its animation phase");
   restored.update(.03f,{},false);
   check(std::abs(restored.swing-(attack.duration-.06f-.03f*powerAttackRate(style)))<.001f,
         "a restored charged melee swing advances at the new release speed");
  }
  {
   saves::Snapshot clock;auto& hero=clock.game;hero.enemies.clear();
   hero.mana=FireballCost-1;hero.learnedSpells=spellBit(Spell::Fireball);hero.selectedSpell=Spell::Fireball;
   for(int n=0;n<99;n++)hero.update(.05f,{},false);
   hero.update(.0228f,{},false);
   auto before=saves::decode(envelope(clock,60)),after=saves::decode(saves::encode(clock));
   check(before.game.manaRegenTime==float(hero.manaRegenTime),"version 60 restores the earlier precision of the regeneration clock");
   check(after.game.manaRegenTime==hero.manaRegenTime,"preserve the exact time until the next point of mana");
   for(double gap:{-0.1e-6,0.1e-6}){
    auto live=hero,saved=after.game;
    const float tail=float(ManaRegenInterval-hero.manaRegenTime-.000001+gap);
    live.update(tail,{},false);saved.update(tail,{},false);
    const bool expect=gap>0;
    check(live.spell({1,0})==expect&&saved.spell({1,0})==expect,
          "loading a save cannot grant or deny a spell on the regeneration boundary");
   }
   for(double bad:{-.001,double(ManaRegenInterval)+.001}){
    hero.manaRegenTime=bad;
    rejects([&]{saves::decode(envelope(clock,saves::CurrentVersion));},"reject impossible mana timers");
   }
  }
  {
   saves::Snapshot evasion;auto& live=evasion.game;
   live=enemyAbilityArena(10);live.shrines={};
   live.player={135.716995f,81.9219971f};auto& snake=live.enemies.front();
   snake.pos=snake.home=live.player+V{.7f,0};snake.attack=snake.strike=1;
   live.venomGlobs.push_back({snake.pos,{6,0},7,23,snake.id});
   check(live.startRoll({1,0}),"start a roll before an in-flight save");
   for(int i=0;i<37;++i)live.update(1.f/240,{},false);
   auto resumed=saves::decode(saves::encode(evasion));
   auto older=saves::decode(envelope(evasion,59));
   check(length(live.travelRemainder)>0&&length(older.game.travelRemainder)==0,
         "an older save starts its roll at the stored position");
   for(int i=0;i<65;++i){live.update(1.f/240,{},false);resumed.game.update(1.f/240,{},false);}
   check(saves::encode(evasion)==saves::encode(resumed),"the last part of the roll and incoming hit resume exactly");
  }
  {
   saves::Snapshot walk;auto& live=walk.game;
   live.enemies.clear();live.props.clear();live.shrines={};live.player={120,99};
   for(int i=0;i<37;++i)live.update(1.f/144,{1,-1},false,true);
   const auto before=live.travelRemainder;
   auto resumed=saves::decode(saves::encode(walk));
   const auto old=saves::decode(envelope(walk,62));
   check(length(before)>0&&distance(before,resumed.game.travelRemainder)==0&&length(old.game.travelRemainder)==0,
         "a walking save keeps rounding while an older non-rolling save starts from its stored coordinates");
   for(int i=0;i<98;++i){live.update(1.f/144,{1,-1},false,true);resumed.game.update(1.f/144,{1,-1},false,true);}
   check(saves::encode(walk)==saves::encode(resumed),"a restored sprint keeps the same stride and foot position");
   live.enterMageTower();
   check(length(live.travelRemainder)==0,"a portal does not transfer a fractional stride to the destination");
  }
  for(bool fire:{false,true}){
   saves::Snapshot volley;auto& live=volley.game;
   live=enemyAbilityArena(fire?FireImpType:10,4.f);
   auto& source=live.enemies.front();source.attack=1;source.abilityCd=2;
   live.shrines={};
   if(fire)live.cinders.push_back({source.pos,{7.5f,0},7,23,source.id});
   else live.venomGlobs.push_back({source.pos,{6,0},7,23,source.id});
   live.arrows.push_back({live.player,{0,20},9,10});
   live.fireballs.push_back({live.player,{0,-8},8,10});
   live.update(.03333f,{},false);
   check(live.arrows.size()==1&&live.fireballs.size()==1&&live.cinders.size()+live.venomGlobs.size()==1,
         "save a volley with player and enemy shots in flight");
   if(live.arrows.empty()||live.fireballs.empty())continue;
   auto resumed=saves::decode(saves::encode(volley));
   auto older=saves::decode(envelope(volley,59));
   check(length(older.game.arrows.front().flight.offset)==0&&length(older.game.fireballs.front().flight.offset)==0&&
         older.game.cinders.size()+older.game.venomGlobs.size()==1,"version 59 uses its stored shot positions directly");
   auto corrupt=volley;corrupt.game.arrows.front().flight.offset.x=.1f;
   rejects([&]{saves::encode(corrupt);},"a rounding carry cannot teleport a shot");
   for(int frame=0;frame<85;++frame){
    live.update(1.f/144,{},false);resumed.game.update(1.f/144,{},false);older.game.update(1.f/144,{},false);
   }
   check(saves::encode(volley)==saves::encode(resumed)&&older.game.hp==live.hp&&live.hp<live.maxHp(),
         "a resumed volley preserves sub-tile flight and legacy projectiles still hit");
  }
  {
   saves::Snapshot chase;auto& live=chase.game;live=enemyAbilityArena(BellKeeper,6.45f);
   auto& keeper=live.enemies.front();
   keeper.abilityCd=keeper.abilityProfile().cooldown;
   keeper.pos=keeper.home={129,12};live.player=keeper.pos+V{6.45f,0};
   live.shrines={};
   check(live.walkable(live.player)&&live.clearEnemySegment(keeper.pos,live.player,keeper.radius()),
         "save a chase on an open path away from the pool");
   for(int i=0;i<37;++i)live.update(1.f/360,{},false);
   auto resumed=saves::decode(saves::encode(chase));
   auto older=saves::decode(envelope(chase,62));
   check(length(keeper.strideRemainder)>0&&length(older.game.enemies.front().strideRemainder)==0&&
         distance(older.game.enemies.front().pos,keeper.pos)==0,"version 62 resumes at the stored enemy position");
   auto invalid=chase;invalid.game.enemies.front().strideRemainder.y=.01f;
   rejects([&]{saves::encode(invalid);},"a stride remainder cannot carry a blocked move into a save");
   for(int i=0;i<500;++i){
    live.update(1.f/100,{},false);resumed.game.update(1.f/100,{},false);older.game.update(1.f/100,{},false);
   }
   check(saves::encode(chase)==saves::encode(resumed)&&older.game.hp==live.hp&&live.hp<live.maxHp(),
         "a chase resumes at the same precision and the old save still resolves the first blow");
  }
  {
   saves::Snapshot turning;auto& live=turning.game;live=enemyAbilityArena(CopperOwl,1.1f);
   auto& bird=live.enemies.front();
   for(int frame=0;frame<100&&std::abs(bird.animation.turnLean)<.25f;frame++)live.update(1.f/30,{},false);
   check(std::abs(bird.animation.turnLean)>=.25f,"save the owl in the middle of an accelerating turn");
   auto older=saves::decode(envelope(turning,58));
   check(older.game.enemies.front().animation.facingAngle==bird.animation.facingAngle&&
         older.game.enemies.front().animation.turnLean==0,"a v58 save retains its heading and defaults the missing angular velocity");
   auto resumed=saves::decode(saves::encode(turning));
   for(int frame=0;frame<75;frame++){
    live.update(1.f/30,{},false);resumed.game.update(1.f/30,{},false);
    const auto& other=resumed.game.enemies.front();
    check(other.animation.facingAngle==bird.animation.facingAngle&&other.animation.turnLean==bird.animation.turnLean&&
          other.owlClock==bird.owlClock&&other.owlClockCarry==bird.owlClockCarry&&resumed.game.hp==live.hp,
          "the owl follows exactly the same arc, flight clock and hit timeline after loading");
   }
   bird.animation.turnLean=1.5f;
   rejects([&]{saves::decode(envelope(turning,saves::CurrentVersion));},"reject impossible turn rates");
  }
  {
   saves::Snapshot crawling;crawling.game=enemyAbilityArena(MarshLeech,1.1f);
   auto& leech=crawling.game.enemies.front();auto& grip=leech.crawlGrip;
   leech.animation.travelAxis={.6f,.8f};
   marsh_leech::advance(grip,0,.1f,0,.12f,{2,1},true,.02f);
   marsh_leech::advance(grip,.1f,.2f,.12f,.25f,{2,1},true,.02f);
   const auto loaded=saves::decode(saves::encode(crawling));
   const auto& other=loaded.game.enemies.front();
   check(grip.active&&other.crawlGrip.active&&other.crawlGrip.history==grip.history&&
         other.crawlGrip.offset.x==grip.offset.x&&other.animation.travelAxis.y==.8f,
         "loading preserves the curved leech trail, anchors and movement direction");
   grip.newest=grip.Samples;
   rejects([&]{saves::decode(envelope(crawling,saves::CurrentVersion));},"reject a leech history index outside its sample buffer");
  }
  {
   saves::Snapshot falling;auto& g=falling.game;
   g.activateField(WorldLocation::Ridge);g.player=ridge::Roost;g.level=20;
   g.ridgeLight.steps=g.ridgeLight.gate=true;g.collectedFragments=4;g.dawnQuest=DawnQuest::AtTower;
   auto bird=std::find_if(g.enemies.begin(),g.enemies.end(),[](const Enemy& e){return e.type==CopperOwl;});
   check(bird!=g.enemies.end()&&g.walkable(g.player),"the roost is a legal place to wait for the final shard");
   {
    auto copy=falling;auto& state=copy.game;
    auto& perched=*state.findEnemy(bird->id);
    perched.owlFlight=ridge::Flight::Gust;perched.owlClock=2.375f;perched.owlGustCd=0;
    state.ridgeLight.fork=2;state.ridgeMelt[2]=.75f;
    auto restored=saves::decode(saves::encode(copy)).game;
    const auto* fan=restored.findEnemy(bird->id);
    check(fan&&fan->owlFlight==ridge::Flight::Gust&&fan->owlClock==2.375f&&fan->owlGustCd==0,
          "reloading preserves the remaining wind rather than restarting it");
    restored.advanceSolarIce(.5f);
    check(!restored.ridgeLight.vault&&restored.ridgeMelt[2]==.25f,"ice stays closed while thawing after reload");
    restored.advanceSolarIce(.25f);
    check(restored.ridgeLight.vault&&!restored.ridgeMelt[2],"reloaded ice clears when the last fragment melts");
    auto older=saves::decode(envelope(falling,69)).game;
    check(older.findEnemy(bird->id)->owlGustCd==ridge::GustDelay&&older.ridgeMelt[2]==0,
          "older saves start with a full safety delay for the new gust");
   }
   bird->owlFlight=ridge::Flight::Above;bird->owlClock=.3f;
   g.hit(*bird,10000,DamageType::Physical,false,{0,-1},HitSource::BowArrow,Kind::Arrow);
   g.advanceEnemyDeaths(.04f);
   const V midair=bird->pos;
   check(bird->dying()&&distance(midair,ridge::Roost)>2.5f&&!g.pickRidgeShard(),"the owl is still descending outside pickup range");
   check(!g.openCorpse(bird->id)&&g.message=="Zaczekaj, aż Sowa osiądzie.","the waiting prompt applies only while the owl is landing");
   // Raw archive reproduces saves made before landing was resolved on write.
   for(const auto& bytes:{saves::encode(falling),envelope(falling,saves::CurrentVersion)}){
    auto loaded=saves::decode(bytes).game;
    const auto* body=loaded.findCorpse(bird->id);
    loaded.player=ridge::Arrival;
    check(body&&!body->dying()&&!loaded.openCorpse(bird->id)&&loaded.message=="Podejdź do Sowy (maks. 2,5 pola).",
          "a distant landed owl asks for a closer approach rather than more waiting");
    loaded.player=ridge::Roost;
    check(body&&distance(body->pos,ridge::Roost)<.001f&&loaded.pickRidgeShard()&&loaded.towerReturnPending&&
          loaded.recoveredDawnFragments()==5&&!loaded.pickRidgeShard(),"the owl lands at the roost and grants exactly one final shard on reload");
   }
   check(bird->dying()&&distance(bird->pos,midair)==0,"writing the save preserves the live landing animation");
  }
  {
   saves::Snapshot pursuit;auto& live=pursuit.game;
   live.props.clear();live.player={21,20};
   live.enemies={live.makeEnemy(304,0,{17,20})};
   auto& actor=live.enemies.front();
   actor.behavior=EnemyBehavior::Chase;actor.patrolGoal=live.player;actor.patrolGoalActive=true;
   actor.detour={{{19,20.8f},{17.4f,20.8f}},live.player,actor.pos,.28f,.61f,false};
   auto legacy=saves::decode(envelope(pursuit,57)).game;
   check(legacy.enemies.front().detour.turns.empty()&&legacy.enemies.front().patrolGoalActive,
         "pre-route saves retain the last sighting and replan as before");
   auto again=saves::decode(saves::encode(pursuit)).game;
   again.ensureEnemyFooting();
   const auto& resumed=again.enemies.front();
   check(resumed.detour.turns.size()==2&&resumed.detour.progressTime==.28f&&resumed.detour.queueDelay==.61f,
         "route, progress clock and queue wait survive loading");
   for(int step=0;step<60;step++){
    live.update(.05f,{},false);again.update(.05f,{},false);
    check(distance(actor.pos,resumed.pos)<.00001f&&actor.windup==resumed.windup&&live.hp==again.hp,
          "loading a turn keeps the next attack on the same frame");
   }
   check(actor.pos.y>20||live.hp<live.maxHp(),"the resumed pursuit advances");
   actor.detour.turns={{-200,400}};
   rejects([&]{saves::decode(envelope(pursuit,58));},"reject a waypoint outside the game world");
   actor.detour.turns.clear();actor.detour.queueDelay=-1;
   rejects([&]{saves::encode(pursuit);},"reject a negative queue wait");
  }
  {
   saves::Snapshot active;auto& g=active.game;
   check(developerStart(g,0,true)&&g.learnedSpells==AllSpells,"all lessons available on DEV start");
   for(auto spell:{Spell::StoneSkin,Spell::Fury,Spell::FireRain})
    check(g.chooseSpell(spell)&&g.spell({2,1}),"cast all advanced spells during DEV expedition");
   g.advanceAdvancedMagic(.75f);
   auto moved=saves::decode(saves::encode(active)).game;
   refreshDeveloperLoadout(moved);
   check(moved.learnedSpells==AllSpells&&moved.advancedCooldowns==g.advancedCooldowns&&moved.rain.waveDamage>0,
         "DEV load restores spells without resetting active magic");
   check(developerStart(moved,1,false)&&moved.learnedSpells==AllSpells&&moved.advancedCooldowns==g.advancedCooldowns&&!moved.rain.waveDamage,
         "DEV transfer retains buffs and cooldowns without moving rain to another map");
  }
  for(int version:{17,56}){
   saves::Snapshot legacy;legacy.game.learnedSpells=7;legacy.game.chooseSpell(Spell::LightningOrb);
   auto g=saves::decode(envelope(legacy,version)).game;
   check(g.learnedSpells==7&&g.selectedSpell==Spell::LightningOrb&&g.attackMultiplier()==1&&!g.spellRemaining(Spell::FireRain),
         "pre-enchantment saves retain old lessons without free advanced magic");
  }
  {
   saves::Snapshot expedition;
   Game& g=expedition.game;
   const auto old=saves::decode(envelope(expedition,53));
   check(old.game.speedShrine()&&!old.game.speedShrine()->spent&&old.game.walkable(old.game.player),"older saves get an accessible shrine away from the player");
   check(developerStart(g,0,true,19334),"start DEV shrine test");
   g.learnedSpells=7; // Construct a v54/v55 character with the three lessons available then.
   const V site=g.speedShrine()->pos;
   const FieldSite marker{"speed-shrine","Kapliczka",g.location,site};
   check(jumpToDeveloperSite(g,marker)&&g.useSpeedShrine(),"DEV travel to fresh shrine");
   g.update(.04f,{},false);
   auto legacy=saves::decode(envelope(expedition,54)).game;
   check(legacy.speedShrine()->spent&&legacy.speedSeconds==g.speedSeconds&&distance(legacy.speedShrine()->pos,site)==0&&
         legacy.attackShrine()&&!legacy.attackShrine()->spent&&legacy.attackSeconds==0&&legacy.walkable(legacy.player),
         "v54 preserves the old gift and adds a fresh attack shrine off the player");
   const V attackSite=g.attackShrine()->pos;
   const FieldSite attackMarker{"attack-shrine","Atak",g.location,attackSite};
   check(jumpToDeveloperSite(g,attackMarker)&&g.useShrine(Game::AttackGift),"DEV travel to fresh attack shrine");
   g.update(.04f,{},false);
   auto previous=saves::decode(envelope(expedition,55)).game;
   check(previous.speedSeconds==g.speedSeconds&&previous.attackSeconds==g.attackSeconds&&
         previous.speedShrine()->spent&&previous.attackShrine()->spent&&previous.defenseShrine()&&
         !previous.defenseShrine()->spent&&!previous.defenseSeconds&&previous.walkable(previous.player),
         "v55 preserves both gifts and adds defense without moving the player");
   const V defenseSite=g.defenseShrine()->pos;
   const FieldSite defenseMarker{"defense-shrine","Obrona",g.location,defenseSite};
   check(jumpToDeveloperSite(g,defenseMarker)&&g.useShrine(Game::DefenseGift),"DEV travel to fresh defense shrine");
   g.update(.04f,{},false);
   check(developerStart(g,1,false)&&g.speedSeconds>59&&g.attackSeconds>g.speedSeconds&&g.defenseSeconds>g.attackSeconds,"DEV transfer keeps three independent timers");
   auto resumed=saves::decode(saves::encode(expedition)).game;
   check(resumed.speedShrine()&&resumed.speedShrine()->spent&&distance(site,resumed.speedShrine()->pos)==0&&resumed.speedSeconds==g.speedSeconds,"shrine state and exact timer after load");
   check(resumed.attackShrine()&&resumed.attackShrine()->spent&&distance(attackSite,resumed.attackShrine()->pos)==0&&resumed.attackSeconds==g.attackSeconds,"attack shrine state and independent timer after load");
   check(resumed.defenseShrine()&&resumed.defenseShrine()->spent&&distance(defenseSite,resumed.defenseShrine()->pos)==0&&resumed.defenseSeconds==g.defenseSeconds&&resumed.defense()==g.defense(),"defense position and remaining effect after load");
   check(!jumpToDeveloperSite(resumed,marker)&&!jumpToDeveloperSite(resumed,attackMarker)&&!jumpToDeveloperSite(resumed,defenseMarker),"spent markers are disabled");
   auto invalid=expedition;invalid.game.attackSeconds=61;
   rejects([&]{saves::decode(envelope(invalid,55));},"excess attack duration refused");
   invalid=expedition;invalid.game.shrines[Game::AttackGift][0].spent=false;
   rejects([&]{saves::decode(envelope(invalid,55));},"another blessing cannot legitimize an unearned attack timer");
   invalid=expedition;invalid.game.defenseSeconds=61;
   rejects([&]{saves::decode(envelope(invalid,56));},"excess defense duration refused");
   invalid=expedition;invalid.game.shrines[Game::DefenseGift][0].spent=false;
   rejects([&]{saves::decode(envelope(invalid,56));},"another blessing cannot legitimize an unearned defense timer");
   check(developerStart(resumed,0,true,19334)&&!resumed.defenseSeconds&&!resumed.defenseShrine()->spent&&!resumed.attackSeconds&&!resumed.attackShrine()->spent&&!resumed.speedSeconds&&!resumed.speedShrine()->spent&&distance(site,resumed.speedShrine()->pos)==0,"fresh seeded DEV expedition restores shrine");
   saves::Snapshot mountain;
   auto& m=mountain.game;
   m.activateField(WorldLocation::Ridge);
   // Recreate a pre-defense game with both broad clearings occupied.
   m.shrines={};m.placeShrine(Game::SpeedGift,false);m.placeShrine(Game::AttackGift,false);
   m.player={48.9f,81.2f};
   auto restoredMountain=saves::decode(envelope(mountain,55));
   auto& migrated=restoredMountain.game;
   check(migrated.defenseShrine()&&distance(migrated.defenseShrine()->pos,m.player)>=3.f&&
         distance(m.player,migrated.player)==0&&migrated.walkable(migrated.player),"occupied ridge pass uses an alternate safe defense site");
   roundtrip(restoredMountain);
  }
  {
   saves::Snapshot guarded;
   auto& g=guarded.game;
   g.equipment[2]=item(Kind::Shield);
   g.holdShield({0,1});g.takeMonsterDamage(50,g.player);
   g.bag[2].shieldWear=8;
   g.addGround(g.bag[2],g.player);
   const auto loadedGuard=saves::decode(saves::encode(guarded));
   const auto& restored=loadedGuard.game;
   check(shieldDurability(restored.equipment[2])==9&&shieldDurability(restored.bag[2])==2&&
         restored.ground.back().value.shieldWear==8&&!restored.shieldHeld,"shield wear persists, mouse input does not");
   const auto old=saves::decode(envelope(guarded,52));
   check(shieldDurability(old.game.equipment[2])==10&&shieldDurability(old.game.bag[2])==10,
         "old saves grant full durability to existing shields");
   g.equipment[2].shieldWear=10;
   rejects([&]{saves::encode(guarded);},"a broken shield cannot stay equipped");
   g.equipment[2]={};g.bag[2].shieldWear=-1;
   rejects([&]{saves::encode(guarded);},"negative shield wear rejected");
   g.bag[2]={};g.bag[0].shieldWear=1;
   rejects([&]{saves::encode(guarded);},"wear on a potion rejected");
  }
  {
   saves::Snapshot guardDev;
   auto& g=guardDev.game;
   check(developerStart(g,0,true)&&g.quickTransfer({Place::Bag,2}),"equip shield in DEV");
   g.holdShield({1,0});g.takeMonsterDamage(900,g.player);
   check(g.hp==g.maxHp()&&shieldDurability(g.equipment[2])==9,"DEV still spends shield durability");
   check(developerStart(g,1,false)&&!g.shieldHeld,"developer travel clears shield input");
   auto restored=saves::decode(saves::encode(guardDev));
   refreshDeveloperLoadout(restored.game);
   check(shieldDurability(restored.game.equipment[2])==9,"developer travel and catalogue refresh preserve wear");
  }
  {
   saves::Snapshot previous;
   auto& g=previous.game;
   g.difficulty=Difficulty::Hard;g.chests[1].opened=true;g.chests[1].loot[0]={};
   g.selectWeapon(1);g.beginBow({1,0});g.bowDrawTime=BowDrawDuration;
   check(g.releaseBow()&&g.arrows.size()==1,"legacy shot in flight");
   const auto old=saves::decode(envelope(previous,51));
   check(old.game.difficulty==Difficulty::Hard&&old.game.selectedAmmo==Kind::Arrow&&
         old.game.arrows.front().ammunition==Kind::Arrow&&old.game.arrows.front().damage==g.arrows.front().damage&&
         old.game.chests[1].loot[AmmoChestSlot].empty()&&old.game.chests[1].loot[0].empty()&&old.game.rng==g.rng,
         "v51 keeps an ordinary shot in flight and never restocks opened chests");
   roundtrip(old);
   for(int n=1;n<=SpecialAmmoCount;n++){
    const auto& ammo=AmmoTypes[n];
    saves::Snapshot active;
    auto& run=active.game;
    run.bag[10]=item(ammo.kind,0,ammo.bundle);run.chests[0].loot[AmmoChestSlot]=run.bag[10];
    run.enemies.front().loot[8]=run.bag[10];
    check(run.selectWeapon(1)&&run.selectAmmo(ammo.kind)&&run.beginBow({1,0}),"draw the selected ammunition before saving");
    run.bowDrawTime=BowDrawDuration;
    auto loaded=saves::decode(saves::encode(active));
    check(loaded.game.selectedAmmo==ammo.kind&&loaded.game.releaseBow()&&loaded.game.arrows.front().ammunition==ammo.kind&&
          loaded.game.ammoCount()==ammo.bundle-1,"a saved draw resumes with the correct stack and projectile");
    roundtrip(loaded);
    loaded.game.selectedAmmo=Kind::Health;
    rejects([&]{saves::decode(envelope(loaded,52));},"a potion cannot become active ammo on load");
    loaded.game.selectedAmmo=ammo.kind;loaded.game.arrows.front().ammunition=Kind::Ring;
    rejects([&]{saves::decode(envelope(loaded,52));},"in-flight projectile must carry an ammunition kind");
   }
  }
  {
   saves::Snapshot prior;
   prior.game.chests[0].opened=true;prior.game.chests[0].loot[0]={};
   prior.game.enemies.front().hp/=2;
   auto migrated=saves::decode(envelope(prior,50));
   projectLegacyShrines(prior.game);
   auto expectedRolls=prior.game.rng;
   for(auto& chest:prior.game.chests){
    const Item bonus=rollBonusAmmo(expectedRolls,Difficulty::Normal);
    chest.loot[AmmoChestSlot]=chest.opened?Item{}:bonus;
   }
   check(migrated.game.difficulty==Difficulty::Normal&&saves::encode(migrated)==saves::encode(prior),
         "v50 defaults to Normal without rerolling chests, healing enemies or advancing RNG");
   auto invalidChoice=prior;invalidChoice.game.difficulty=Difficulty(3);
   rejects([&]{saves::decode(envelope(invalidChoice,51));},"unknown difficulty in a checksummed save is rejected");
   saves::Store expeditions{root/"difficulty",false};
   for(Difficulty mode:{Difficulty::Easy,Difficulty::Normal,Difficulty::Hard}){
    Game journey(377,mode);
    journey.enemies.front().hp/=2;
    const auto wounded=journey.enemies.front().hp;
    journey.chests[0].opened=true;journey.chests[0].loot[1]={};
    for(auto realm:FieldRealms)journey.activateField(realm);
    journey.player=ridge::Arrival;
    expeditions.save(int(mode),{journey,{},{},{}});
    auto restored=expeditions.load(int(mode));
    check(expeditions.inspect(int(mode)).difficulty==mode&&restored.game.difficulty==mode,"save metadata and restored game agree");
    roundtrip(restored);
    auto& game=restored.game;
    check(game.chests[0].loot[1].empty()&&game.chests[0].opened&&game.rng==journey.rng,"difficulty preserves loot and random state");
    for(auto realm:FieldRealms){
     game.activateField(realm);
     for(const auto& e:game.enemies)
      check(e.maxHp==difficultyRules(mode).health(enemyInfo(e.type).health),"all five stored enemy populations retain scaled HP once");
     if(realm==WorldLocation::Forest)check(game.enemies.front().hp==wounded,"loading does not heal a wounded opponent");
    }
    check(developerStart(game,0,false)&&game.difficulty==mode,"developer transfer retains campaign difficulty");
    check(summonDeveloperEnemy(game,1)&&game.enemies.back().maxHp==difficultyRules(mode).health(enemyInfo(1).health),"developer summons use the same balance");
    roundtrip({game,{},{},{}});
    check(developerStart(game,0,true)&&game.difficulty==mode,"resetting the developer session retains the selected preset");
   }
  }
  {
   saves::Snapshot old;
   old.game.chests[0].opened=true;old.game.chests[0].loot[0]={};
   const auto upgraded=saves::decode(envelope(old,48));
   check(upgraded.game.chests[0].loot[RegionalChestSlot].empty()&&upgraded.game.chests[0].loot[AmmoChestSlot].empty()&&upgraded.game.chests[0].loot[0].empty(),
         "an opened chest gains nothing when upgrading a v48 save");
   check(old.game.rng==upgraded.game.rng&&old.game.combatRng==upgraded.game.combatRng,"migration preserves random streams");
   for(int i=1;i<TreasureCount;i++){
    auto& chest=upgraded.game.chests[i];
    check(regionalGear(chest.loot[RegionalChestSlot].kind)&&regionalRealm(chest.loot[RegionalChestSlot].kind)==regionIndex(chest.location),
          "sealed chests gain the local fourth item");
    for(int j=0;j<LegacyChestSlots;j++)check(chest.loot[j].kind==old.game.chests[i].loot[j].kind,"earlier rewards survive migration");
   }
   roundtrip(upgraded);
  }
  {
   saves::Snapshot older;
   const WorldLocation realms[]={WorldLocation::Forest,WorldLocation::Desert,WorldLocation::Volcano,WorldLocation::Swamp};
   const int types[]={7,8,16,PeatToad};
   const float oldHP[]={170,82,205,208};
   auto target=[](Game& g,int type)->Enemy&{
    auto it=std::find_if(g.enemies.begin(),g.enemies.end(),[&](const Enemy& e){return e.type==type;});
    check(it!=g.enemies.end(),"migration fixture uses an actual native spawn");return *it;
   };
   for(int i=0;i<4;i++){
    older.game.activateField(realms[i]);auto& e=target(older.game,types[i]);e.maxHp=oldHP[i];e.hp=e.maxHp*.25f;
   }
   auto& body=target(older.game,MarshLeech);body.alive=false;body.hp=0;body.loot[2]=item(Kind::VenomRing,2);
   auto migrated=saves::decode(envelope(older,42));
   roundtrip(migrated);
   auto& corpse=target(migrated.game,MarshLeech);
   check(!corpse.alive&&corpse.hp==0&&corpse.loot[2].kind==Kind::VenomRing&&corpse.loot[2].tier==2,"pre-balance corpse keeps its rolled loot after migration");
   for(int i=0;i<4;i++){
    migrated.game.activateField(realms[i]);const auto& e=target(migrated.game,types[i]);
    check(e.maxHp==enemyInfo(types[i]).health&&e.hp==e.maxHp*.25f,"active and cached v42 realms retain the injured percentage at the new max HP");
   }
  }
  {
   saves::Snapshot swamp;swamp.game.activateField(WorldLocation::Swamp);
   auto& monsters=swamp.game.enemies;
   auto boss=std::find_if(monsters.begin(),monsters.end(),[](const Enemy& e){return e.type==BellKeeper;});
   check(boss!=monsters.end(),"swamp contains the Bell Keeper");
   if(boss!=monsters.end()){
    const auto index=std::size_t(boss-monsters.begin());
    boss->windup=.64f;boss->keeperStepPhase=.71f;boss->keeperStepWeight=.83f;
    for(int hand:{KeeperLeftHand,KeeperRightHand}){
     boss->keeperPunchSide=hand;boss->keeperPunchArc=-hand;boss->keeperPunchAim={.60f,.80f};
     auto loaded=saves::decode(saves::encode(swamp));
     const auto& kept=loaded.game.enemies.at(index);
     check(kept.keeperPunchSide==hand&&kept.keeperPunchArc==-hand&&distance(kept.keeperPunchAim,boss->keeperPunchAim)<.0001f&&kept.windup==boss->windup,"mid-windup save preserves the selected hand");
     check(kept.keeperStepPhase==boss->keeperStepPhase&&kept.keeperStepWeight==boss->keeperStepWeight,
           "loading the keeper's punch preserves the arm pose of the last walking step");
     const auto old=saves::decode(envelope(swamp,39)).game.enemies.at(index);
     check(old.keeperPunchArc==keeperTargetLiftArc(boss->keeperPunchAim,hand)&&old.keeperStepPhase==boss->animation.phase,
           "v39 keeper attacks resume on the forward rail with the saved stride");
    }
    boss->keeperPunchSide=KeeperLeftHand;
    auto old=saves::decode(envelope(swamp,38));
    check(old.game.enemies.at(index).keeperPunchSide==KeeperRightHand&&old.game.enemies.at(index).windup==boss->windup,
          "v38 saves continue the original right-handed windup");
    boss->keeperPunchSide=0;
    rejects([&]{saves::encode(swamp);},"invalid keeper hand rejected");
   }
  }
  for(bool developer:{false,true}){
   saves::Snapshot prior;auto& g=prior.game;g.developerSession=developer;g.activateField(WorldLocation::Swamp);
   g.player=g.fountains()[developer?0:1];g.fountainUsed[0]=g.volcanoFountainUsed[1]=true;
   const auto before=g.player;
   auto upgraded=saves::decode(envelope(prior,37));auto& field=upgraded.game;
   check(field.inMarsh()&&field.developerSession==developer&&field.fountainUsed[0]&&field.volcanoFountainUsed[1]&&
         !field.fountainSpent(0)&&!field.fountainSpent(1),"v37 player and DEV saves gain unused marsh fountains and retain past uses elsewhere");
   check(field.walkable(field.player)&&distance(field.player,before)<=FountainUseRange,
         "a hero saved where a new fountain stands loads on the nearby clearing");
   roundtrip(upgraded);
   upgraded.game.marshFountainDrain[0]=.5f;
   rejects([&]{saves::encode(upgraded);},"an unused marsh fountain cannot be draining");
  }
  for(bool stored:{false,true}){
   saves::Snapshot prior;auto& g=prior.game;g.activateField(WorldLocation::Swamp);
   g.chests[6].opened=true;g.chests[6].loot={Item{},item(Kind::Cloak),Item{}};
   g.player=g.chests[MarshFerryChestId].pos;
   if(stored)g.enterMageTower();
   auto restored=saves::decode(envelope(prior,36));auto& field=restored.game;
   if(stored)field.activateField(WorldLocation::Swamp);
   else check(field.walkable(field.player)&&field.chestReachable(MarshFerryChestId),
              "an old position on the new chest footprint loads beside it on dry ground");
   check(field.chests[6].opened&&field.chests[6].loot[0].empty()&&field.chests[6].loot[1].kind==Kind::Cloak&&field.chests[6].loot[2].empty(),
         "loading a previous-format marsh keeps the existing chest's exact loot state");
   for(int id:{MarshFerryChestId,MarshMillChestId}){
    const auto* chest=field.findChest(id);
    check(chest&&!chest->opened&&Game::lootCount(chest->loot)>=1&&Game::lootCount(chest->loot)<=5&&regionalGear(chest->loot[0].kind),
          "both added marsh chests are stocked in previous-format saves");
    field.player=chest->pos+V{1.5f,0};
    check(field.openChest(id)&&field.quickTransfer({Place::Chest,0,id}),"added marsh treasure can be opened and collected");
   }
   restored.game.enterMageTower();roundtrip(restored);
  }
  for(int version:{34,35})for(bool stored:{false,true}){
   saves::Snapshot prior;auto& g=prior.game;g.activateField(WorldLocation::Swamp);
   const V visitor=version<35?V{70.5f,123}:marsh::FishingHuts[0].pos+V{.5f,.5f};
   g.player=visitor;
   g.props.erase(std::remove_if(g.props.begin(),g.props.end(),[&](const Prop& p){
    return p.type==MarshFishingHut||(version<35&&p.type>=MarshFishTrap);
   }),g.props.end());
   for(V old:{V{78,78},V{77,68.5f},V{41,98},V{47,92.5f},V{106,98},V{113,102},V{112,92.5f}})
    g.props.push_back({old,MarshFishingHut,1.03f});
   if(stored){g.activateField(WorldLocation::Forest);g.player={20,20};}
   auto restored=saves::decode(envelope(prior,version));auto& field=restored.game;
   field.activateField(WorldLocation::Swamp);
   const auto count=[&](int type){return std::count_if(field.props.begin(),field.props.end(),[&](auto p){return p.type==type;});};
   check(count(MarshFishTrap)==6&&count(MarshPeatCart)==5,"existing active and stored marshes gain the eleven worksite props");
   check(count(MarshFishingHut)==std::size(marsh::FishingHuts)&&
         std::all_of(std::begin(marsh::FishingHuts),std::end(marsh::FishingHuts),[&](const auto& plot){
          return std::any_of(field.props.begin(),field.props.end(),[&](const Prop& prop){
           return prop.type==MarshFishingHut&&distance(prop.pos,plot.pos)<=4.01f;
          });
         }),"old active and stored marshes move every cottage to its new shore");
   if(!stored)check(distance(field.player,visitor)<.01f&&field.walkable(field.player),
                    "marsh scenery migrations keep the saved player's position clear");
   auto roundTrip=saves::decode(saves::encode(restored));
   check(roundTrip.game.props.size()==field.props.size(),"new marsh scenery is not duplicated on reload");
  }
  for(bool stored:{false,true}){
   saves::Snapshot prior;
   auto& g=prior.game;
   g.activateField(WorldLocation::Swamp);
   g.props.erase(std::remove_if(g.props.begin(),g.props.end(),[](const Prop& p){
    return p.type==MarshCausewayLantern||p.type==MarshSluice;
   }),g.props.end());
   const V visitor=marsh::CausewayLantern;
   g.player=visitor;
   if(stored)g.enterMageTower();
   auto upgraded=saves::decode(envelope(prior,41));
   auto& restored=upgraded.game;
   if(stored)restored.activateField(WorldLocation::Swamp);
   else check(distance(restored.player,visitor)<.01f&&restored.walkable(visitor),"new lantern leaves the legacy player's spot clear");
   for(int type:{MarshCausewayLantern,MarshSluice})
    check(std::count_if(restored.props.begin(),restored.props.end(),[&](const Prop& p){return p.type==type;})==1,
          "v41 active and stored marshes gain exactly one of each landmark");
   auto reloaded=saves::decode(saves::encode(upgraded));
   check(reloaded.game.props.size()==restored.props.size(),"reloading the new scenery keeps its placements without duplicates");
  }
  {
   saves::Snapshot prior;prior.game.dawnQuest=DawnQuest::AtTower;prior.game.collectedFragments=3;
   prior.game.desertBossDead=prior.game.volcanoBossDead=true;prior.game.enterMageTower();prior.game.player=MagePosition;
   auto fromV33=saves::decode(envelope(prior,33));
   check(!fromV33.game.developerSession&&fromV33.game.canTravelMarsh()&&fromV33.game.travelToMarsh(),"existing ordinary campaign at three shards continues directly to the fourth realm");
   check(fromV33.game.chests[6].location==WorldLocation::Swamp&&!fromV33.game.chests[6].opened,"older saves gain unopened marsh treasure");
  }
  {
   saves::Snapshot nocking;auto& archer=nocking.game;
   archer.props.clear();archer.enemies.clear();archer.forage.clear();archer.selectWeapon(1);
   archer.beginBow({1,0});archer.update(.05f,{},false);
   auto held=saves::decode(saves::encode(nocking));
   check(held.game.bowNockProgress()==archer.bowNockProgress()&&!held.game.bowReleaseQueued&&held.game.bowCharge()==0,
         "loading a held arrow preserves the exact reach into the quiver");
   archer.releaseBow(true);
   auto pending=saves::decode(saves::encode(nocking));
   for(int i=0;i<60;i++){
    archer.update(1.f/60,{},false);pending.game.update(1.f/60,{},false);
    check(archer.bowNockProgress()==pending.game.bowNockProgress()&&archer.bowCharge()==pending.game.bowCharge()&&
          archer.bowReleaseQueued==pending.game.bowReleaseQueued&&archer.ammoCount()==pending.game.ammoCount(),
          "restored quick shot keeps its phase and fires on the same frame");
   }
   check(archer.ammoCount()==19&&pending.game.ammoCount()==19&&!pending.game.lastBowPower,
         "resuming a queued tap spends just one arrow");
   held.game.bowDrawTime=.37f;held.game.equipment[0]=item(Kind::MirageBow);
   held.game.animation.motionInitialized=true;held.game.animation.moveBlend=.68f;held.game.animation.phase=.73f;
   held.game.animation.idleTime=1.6f;held.game.animation.facingInitialized=true;held.game.animation.facingAngle=-1.17f;
   auto legacyDraw=saves::decode(envelope(held,29));
   check(legacyDraw.game.bowDrawing&&!legacyDraw.game.bowReleaseQueued&&legacyDraw.game.bowNockProgress()==1&&
         legacyDraw.game.bowDrawTime==.37f&&legacyDraw.game.releaseBow()&&legacyDraw.game.ammoCount()==19,
         "v29 saves with an arrow already on the string keep their tension and release normally");
   legacyDraw.game.equipment[0]=item(Kind::Sword);legacyDraw.game.animation={};
   auto restoredShot=saves::decode(saves::encode(legacyDraw));
   const auto& launch=restoredShot.game.arrows.at(0).launch;
   check(launch.charge==.37f/BowDrawDuration&&launch.bow==Kind::MirageBow&&launch.phase==.73f&&
         launch.moving==.68f&&launch.facing==-1.17f&&launch.idleTime==1.6f,
         "in-flight arrow preserves its original bow and release pose after a gear change and save");
   auto oldFlight=saves::decode(envelope(legacyDraw,29));
   const auto beforeElevation=saves::decode(envelope(legacyDraw,47));
   const auto& flat=beforeElevation.game.arrows.at(0);
   check(flat.heightAt()==35.f&&flat.launch.charge==launch.charge,
         "v47 arrows retain the saved nock pose and ordinary level trajectory");
   check(oldFlight.game.arrows.at(0).launch.charge==-1&&oldFlight.game.arrows[0].remaining==restoredShot.game.arrows[0].remaining,
         "v29 in-flight arrows keep their trajectory without inventing a visual launch pose");
  }
  {
   saves::Snapshot bank;
   auto& g=bank.game;g.activateField(WorldLocation::Volcano);g.collectedFragments=2;
   g.desertBossDead=true;g.dawnQuest=DawnQuest::AtTower;
   auto& c=g.chests[RedPassChestId];g.player=c.pos;
   c.pos={55,52};c.opened=true;c.loot[0]={};
   g.bag[10]=item(Kind::CobraScale,0,9);g.bag[11]=item(Kind::CobraScale,0,3);
   g.equipment[2]=item(Kind::EclipseTome);g.mana=float(g.maxMana());
   auto migrated=saves::decode(envelope(bank,saves::CurrentVersion));
   const auto& chest=migrated.game.chests[RedPassChestId];
   check(chest.opened&&chest.loot[0].empty()&&distance(chest.pos,TreasureLayout[RedPassChestId].pos)==0&&
         migrated.game.walkable(migrated.game.player)&&migrated.game.chestReachable(chest.id),
         "a hero on the new bank chest lands on nearby dry ground and the chest stays looted");
   check(migrated.game.mana==g.mana&&migrated.game.bag[10].count==12&&migrated.game.bag[11].empty(),
         "a full enhanced mana pool survives loading and stray trophies merge");
   roundtrip(migrated);
  }
  {
   saves::Snapshot beforeMove;
   auto& chest=beforeMove.game.chests[ForestCircleChestId];
   chest.pos={57,57};chest.opened=true;chest.loot={Item{},item(Kind::Cloak),Item{}};
   beforeMove.game.player=ForestRitualCircle;
   auto migrated=saves::decode(envelope(beforeMove,24));
   const auto* moved=migrated.game.findChest(ForestCircleChestId);
   check(moved&&distance(moved->pos,ForestRitualCircle)==0&&moved->opened&&
         moved->loot[0].empty()&&moved->loot[1].kind==Kind::Cloak&&moved->loot[2].empty(),
         "moving the circle chest preserves existing loot, empty slots and open state");
   check(migrated.game.walkable(migrated.game.player)&&migrated.game.chestReachable(ForestCircleChestId),
         "old hero position inside relocated chest moves to a walkable point nearby");
   roundtrip(migrated);
  }
  check(saves::decode(envelope(weaponSkills,21)).game.skillRanks==SkillRanks{1,2,1},
        "normal v21 saves preserve their three ranks and start new weapon skills locked");
  check(saves::decode(envelope(dev,22)).game.skillRanks==SkillRanks{0,0,0,1,1,1},
        "v22 developer saves automatically unlock the added weapon skills");
  check(!saves::decode(envelope(powerBow,18)).game.arrows[0].power,"version 18 arrows load without a power marker");
  auto oldDesert=s;oldDesert.game=Game{};oldDesert.game.activateField(WorldLocation::Desert);oldDesert.game.player=DesertArrival;
  oldDesert.game.props.clear();oldDesert.game.props.push_back({DesertFountains[0],7,1});oldDesert.game.props.push_back({{35,35},8,1});
  auto migrated=saves::decode(envelope(oldDesert,5));
  check(migrated.game.fountainUsed==std::array<bool,FountainCount>{}&&migrated.game.props.size()>1&&distance(migrated.game.props[0].pos,{35,35})==0&&std::all_of(migrated.game.props.begin()+1,migrated.game.props.end(),[](const Prop& p){return (p.type>=DesertDecorationStart&&p.type<VolcanoDecorationStart)||p.pos.x>=71.5f||p.pos.y>=71.5f;}),"legacy desert save retains safe old scenery and gains unused fountains, expanded terrain and new desert designs");roundtrip(migrated);
  auto fountains=migrated;fountains.game.player=DesertFountains[0]+V{1.6f,0};fountains.game.mana=7;check(fountains.game.useFountain(0),"save fixture uses actual mana fountain");roundtrip(fountains);
  fountains.game.update(.05f,{},false);roundtrip(fountains);
  auto badFountain=fountains;badFountain.game.fountainUsed[0]=false;rejects([&]{saves::encode(badFountain);},"draining unused fountain rejected");
  badFountain=fountains;badFountain.game.fountainDrain[0]=1.1f;rejects([&]{saves::encode(badFountain);},"oversized drain clock rejected");
  badFountain=fountains;badFountain.game.fountainDrain[0]=-.01f;rejects([&]{saves::encode(badFountain);},"negative drain clock rejected");
  for(bool active:{true,false}){
   saves::Snapshot previous;auto& g=previous.game;g.activateField(WorldLocation::Desert);g.player=DesertArrival;
   g.enemies.erase(std::remove_if(g.enemies.begin(),g.enemies.end(),[](const Enemy& e){return newDesertEnemy(e.type);}),g.enemies.end());
   g.hit(g.enemies.front(),10000);
   const int defeated=g.enemies.front().id;
   if(!active){g.activateField(WorldLocation::Forest);g.player=ForestArrival;}
   auto restored=saves::decode(envelope(previous,32));
   auto& desert=restored.game;
   desert.activateField(WorldLocation::Desert);desert.player=DesertArrival;
   for(int type:{DuneJackalType,GlassReaperType})
    check(std::count_if(desert.enemies.begin(),desert.enemies.end(),[=](const Enemy& e){return e.type==type;})==6,
          "v32 migration adds the distributed species to active and stored desert maps");
   check(std::any_of(desert.enemies.begin(),desert.enemies.end(),[=](const Enemy& e){return e.id==defeated&&!e.alive;}),
         "v32 migration keeps defeated original enemies");
   auto killed=std::find_if(desert.enemies.begin(),desert.enemies.end(),[](const Enemy& e){return newDesertEnemy(e.type);});
   desert.hit(*killed,10000);
   roundtrip(restored);
  }
  auto oldProgress=s;oldProgress.game=Game{};oldProgress.game.level=5;oldProgress.game.xp=200;oldProgress.game.attributes[0]=12;
  auto oldProgressLoaded=saves::decode(envelope(oldProgress,6));
  check(oldProgressLoaded.game.level==5&&oldProgressLoaded.game.xp==experienceForLevel(5)/2&&oldProgressLoaded.game.attributes[0]==12,"legacy saves retain earned levels, allocated stats and proportional XP progress");roundtrip(oldProgressLoaded);
  auto scarce=s;scarce.game.merchantArrows=7;roundtrip(scarce);scarce.game.merchantArrows=0;scarce.game.desertBossDead=true;roundtrip(scarce);
  auto badStock=s;badStock.game.merchantArrows=-1;rejects([&]{saves::encode(badStock);},"negative shop stock rejected");badStock.game.merchantArrows=21;rejects([&]{saves::encode(badStock);},"oversized shop stock rejected");
  check(saves::decode(envelope(assignments,15)).game.skillAssigned==std::array<bool,SkillSlotCount>{true,true,true},
        "v15 saves use the previous Z X V assignments");
  const auto legacyPotions=saves::decode(envelope(assignments,16)).game;
  check(legacyPotions.potionAssigned==DefaultPotions&&legacyPotions.skillAssigned==assignments.game.skillAssigned,
        "v16 saves retain skill selections and initialize both potion shortcuts");
  auto wrongPotion=assignments;wrongPotion.game.potionAssigned={Kind::Mana,Kind::Health};
  rejects([&]{saves::decode(envelope(wrongPotion,17));},"cross-category potion assignments are rejected");
  wrongPotion.game.potionAssigned={Kind::Sword,Kind::None};
  rejects([&]{saves::decode(envelope(wrongPotion,17));},"non-potion items cannot be assigned to a potion slot");
  rejects([&]{saves::decode(envelope(s,saves::CurrentVersion+1));},"unknown future version refused");
  auto oldRecoil=saves::decode(envelope(saves::decode(recoilBytes),28));
  check(oldRecoil.game.hitReactionProgress()<0&&length(oldRecoil.game.heroHitDirection)==0&&
        distance(oldRecoil.game.player,recoilOrigin)==0,"v28 saves retain the saved position with an inactive light hit reaction");
  auto invalidRecoil=saves::decode(recoilBytes);
  invalidRecoil.game.heroHitReactionRemaining=HeroHitReactionDuration+.01f;
  rejects([&]{saves::encode(invalidRecoil);},"oversized light hit timer rejected");
  invalidRecoil.game.heroHitReactionRemaining=.1f;invalidRecoil.game.heroHitDirection={.4f,.4f};
  rejects([&]{saves::encode(invalidRecoil);},"non-normalized light hit direction rejected");
  invalid=s;invalid.game.heroKnockback={100,0};rejects([&]{saves::encode(invalid);},"oversized knockback vector rejected");
  invalid=s;invalid.game.heroKnockbackRemaining=BoulderKnockbackDuration+.1f;rejects([&]{saves::encode(invalid);},"oversized knockback timer rejected");
  invalid=s;invalid.game.heroKnockdownRemaining=HeroKnockdownDuration+.1f;rejects([&]{saves::encode(invalid);},"oversized fall/get-up timer rejected");
  invalid=s;invalid.intro.line=999;rejects([&]{saves::decode(envelope(invalid,1));},"valid checksum cannot bypass dialogue bounds");
  invalid=s;invalid.game.location=WorldLocation(999);rejects([&]{saves::decode(envelope(invalid,1));},"valid checksum cannot bypass location bounds");
  saves::Store store(root/fs::u8path(u8"Zapisy-żółć"));for(int i=0;i<3;i++){check(!store.inspect(i).exists,"empty slots reported");store.save(i,s);check(store.inspect(i).valid&&store.load(i).game.gold==567,"slot saved and loaded from Unicode directory");}
  auto previous=saves::readBytes(store.path(0));s.game.gold=999;store.save(0,s);auto current=saves::readBytes(store.path(0));check(previous!=current,"overwrite replaces state");check(saves::readBytes(fs::path(store.path(0).wstring()+L".bak"))==previous,"previous save retained exactly");
  {std::ofstream out(store.path(0),std::ios::binary|std::ios::trunc);out<<"broken";}
  bool backup=false;auto recovered=store.load(0,&backup);check(backup&&recovered.game.gold==567&&store.inspect(0).backup,"corrupted primary recovers valid backup");
  store.save(0,s);check(saves::readBytes(fs::path(store.path(0).wstring()+L".bak"))==previous,"corrupted primary cannot replace good backup");
  invalid=s;invalid.game.gold=-1;auto before=saves::readBytes(store.path(0));rejects([&]{store.save(0,invalid);},"invalid replacement refused");check(saves::readBytes(store.path(0))==before,"failed save preserves target");
  rejects([&]{store.path(-1);},"negative slot refused");rejects([&]{store.path(saves::Store::LegacySaveSlot+1);},"extra slot refused");
  {
   saves::Store recovery(root/"ended-run");
   auto alive=s;alive.game.hp=1;alive.game.gold=235;
   auto ended=alive;ended.game.hp=0;
   const auto file=recovery.path(1);auto bak=file;bak+=L".bak";
   recovery.save(1,alive);const auto playing=saves::readBytes(file);
   const auto defeated=saves::encode(ended);
   rejects([&]{recovery.save(1,ended);},"defeat cannot replace a playable one-HP slot");
   check(saves::readBytes(file)==playing&&!fs::exists(bak),"rejected writes leave the slot and backup intact");
   saves::atomicWrite(file,defeated);
   auto row=recovery.inspect(1);
   check(row.exists&&!row.valid&&row.location=="Wyprawa zakończona"&&!row.error.empty()&&saves::read(file).game.dead(),
         "an ended legacy expedition stays readable but is not a continuation");
   saves::atomicWrite(bak,"invalid");
   check(recovery.inspect(1).location==row.location,"a damaged backup preserves the reason for the defeat");
   saves::atomicWrite(bak,playing);
   bool fallback=false;
   auto rescued=recovery.load(1,&fallback);row=recovery.inspect(1);
   check(fallback&&row.valid&&row.backup&&rescued.game.hp==1&&rescued.game.gold==235,
         "an older defeat slot falls back to the last playable state");
   check(saves::readBytes(file)==defeated&&saves::readBytes(bak)==playing,"reading a defeat and its backup changes neither file");
   rescued.game.gold++;recovery.save(1,rescued);
   check(saves::readBytes(bak)==playing&&recovery.load(1,&fallback).game.gold==236&&!fallback,
         "a defeat screen never replaces the recovery copy");
  }
  overlappingSaveTests(root,s);
  const auto manualBefore=saves::readBytes(store.path(0));
  const int legacySlot=saves::Store::LegacySaveSlot;
  saves::atomicWrite(store.path(legacySlot),envelope(s,23));
  rejects([&]{store.save(legacySlot,s);},"legacy checkpoint can no longer be written");
  check(store.inspect(legacySlot).valid&&saves::readBytes(store.path(0))==manualBefore,"old checkpoints remain readable without changing any manual slot");
  fs::path blocked=root/"file-instead-of-directory";{std::ofstream out(blocked);out<<"keep";}saves::Store blockedStore(blocked);rejects([&]{blockedStore.save(0,s);},"filesystem failure surfaced");check(saves::readBytes(blocked)=="keep","unrelated file preserved");
}

int main(int argc,char** argv){
 if(argc<2||std::string(argv[1])!="--no-audio")return 3;
 try{
  const fs::path root=argc>2?fs::path(argv[2]):fs::path("dist")/("qa-save-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
  {
   saves::Snapshot named;
   const std::string name="ŻółćŁĄŚŹĘąśźóńł";
   check(heroNameLength(name)==15&&validHeroName(name)&&validHeroName("Łuk"),"3-15 letters counted as Unicode");
   named.game.heroName=name;named.intro.begin(name);named.intro.advance();
   auto loaded=saves::decode(saves::encode(named));
   check(loaded.game.heroName==name&&std::string(loaded.intro.current().text).find(name)!=std::string::npos,"named prologue survives save");
   check(saves::decode(envelope(named,70)).game.heroName=="Wędrowiec","old saves retain default name");
   for(const auto& bad:std::array<std::string,8>{"","Aą",name+"a","Jan1","A-B","A B","ABC!","AŁ\xc5"}){
    auto broken=named;broken.game.heroName=bad;
    rejects([&]{saves::decode(envelope(broken,saves::CurrentVersion));},"invalid names rejected");
   }
   named.intro={};named.tower.beginReturn(5,false,false,name);named.tower.enter(TowerPhase::Dialogue);named.tower.line=3;
   loaded=saves::decode(saves::encode(named));
   check(std::string(loaded.tower.current().text).find(name)!=std::string::npos,"finale restored with the same name");
   named.tower={};check(developerStart(named.game,0,false),"named DEV session");
   named.game.xp=252;named.game.explosions.push_back({named.game.player,.1f,Spell::Fireball,.8f,.3f,true});
   loaded=saves::decode(saves::encode(named));
   check(loaded.game.xp==252&&loaded.game.heroName==name&&loaded.game.explosions.front().wraith,"DEV experience, name and wraith burst survive loading");
  }
  campaignSaveTests(root);
  snapshotSaveTests(root);
  std::ofstream report(root/"report.txt");report<<"PASS: "<<checks<<" persistence checks\nAudio device opened: no\n";std::cout<<"PASS: "<<checks<<" persistence checks; "<<root.string()<<'\n';return 0;
 }catch(const std::exception& e){std::cerr<<"FAIL after "<<checks<<" checks: "<<e.what()<<'\n';return 2;}
}
