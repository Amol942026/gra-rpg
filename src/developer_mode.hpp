#pragma once
#include "game.hpp"
#include <cctype>
#include <limits>
namespace ember {
struct DeveloperDestination {const char* id;const char* name;WorldLocation location;V spawn;int floor;};
inline constexpr auto DeveloperDestinations=[] {
 std::array<DeveloperDestination,std::size(FieldSites)+TowerFloorCount> result{};
 // Keep the old destination IDs and indices, including command-line shortcuts.
 size_t next=0;
 for(size_t i=0;i<8;i++){
  const auto& site=FieldSites[i];
  const V spawn=i==4?ForestRitualApproach:site.position;
  result[next++]={site.id,site.name,site.realm,spawn,0};
 }
 constexpr const char* towerIds[]={"tower-1","tower-2","tower-3","tower-4","tower-5"};
 for(int floor=0;floor<TowerFloorCount;floor++)result[next++]={towerIds[floor],TowerFloors[floor].name,WorldLocation::MageTower,{12,14},floor};
 for(size_t i=8;i<std::size(FieldSites);i++){
  const auto& site=FieldSites[i];
  // The marker is at the centre, but a warp must land clear of the boss.
  const V spawn=site.realm==WorldLocation::Volcano&&site.position.x==VolcanoBossHome.x&&site.position.y==VolcanoBossHome.y?
      V{VolcanoBossHome.x+3.9f,VolcanoBossHome.y+.2f}:site.position;
  result[next++]={site.id,site.name,site.realm,spawn,0};
 }
 return result;
}();
inline constexpr int DeveloperDestinationCount=int(DeveloperDestinations.size());
inline int developerDestination(std::string id){
 for(char& c:id)c=char(std::tolower(static_cast<unsigned char>(c)));
 if(id=="gran")id="ridge";if(id=="sowa")id="ridge-boss";
 if(id=="bagna")id="swamp";
 if(id=="tower")id="tower-1";if(id=="boss")id="ruins";
 if(id=="kaldera"||id=="caldera")id="volcano";if(id=="varkhor")id="volcano-boss";
 for(int i=0;i<DeveloperDestinationCount;i++)if(id==DeveloperDestinations[i].id)return i;return -1;
}
struct DeveloperLaunch {bool enabled=false;int destination=-1;std::string error;};
inline bool parseDeveloperArgument(const std::string& arg,int& i,int argc,char** argv,DeveloperLaunch& launch){
 if(arg=="--dev"){launch.enabled=true;return true;}
 if(arg!="--start"&&arg.rfind("--start=",0)!=0)return false;
 launch.enabled=true;std::string id;
 if(arg=="--start"){if(i+1<argc&&std::string(argv[i+1]).rfind("--",0)!=0)id=argv[++i];}
 else id=arg.substr(8);
 int destination=developerDestination(id);
 if(destination<0){launch.destination=-1;launch.error=id.empty()?"Brakuje lokacji po --start. Wybierz ją z listy.":"Nieznana lokacja: "+id+". Wybierz ją z listy.";}
 else{launch.destination=destination;launch.error.clear();}return true;
}
inline constexpr int DeveloperLevel=100;
struct DeveloperSupply {Kind kind;int minimum;};
inline constexpr auto DeveloperSupplies=[]{
 std::array<DeveloperSupply,AmmoTypes.size()+std::size(PotionTypes)> supplies{};
 for(size_t i=0;i<AmmoTypes.size();i++)supplies[i]={AmmoTypes[i].kind,i==0?100:50};
 for(size_t i=0;i<std::size(PotionTypes);i++)supplies[i+AmmoTypes.size()]={PotionTypes[i].kind,50};
 return supplies;
}();
constexpr int DeveloperMaxSummon=999;
inline int summonDeveloperItem(Game& g,Kind kind,int count,int fragment=1){
 if(!g.developerSession||kind<=Kind::None||kind>=Kind::Count||count<1||count>DeveloperMaxSummon)return -1;
 if(kind==Kind::DawnShard&&(fragment<1||fragment>5))return -1;
 Item pending=item(kind,kind==Kind::DawnShard?fragment+1:0,count);
 auto result=g.bag;
 Game::packItems(result,pending);
 if(!pending.empty())return -1; // Refuse the entire order, including partial stacks.
 size_t i=0;
 while(i<g.bag.size()&&g.bag[i].count==result[i].count)++i;
 g.bag.swap(result);
 return int(i);
}
inline bool giveDeveloperItem(Game& game,Item value){
 auto slot=std::find_if(game.bag.begin(),game.bag.end(),[](Item i){return i.empty();});
 if(slot==game.bag.end())return false;
 *slot=value;
 return true;
}
inline void replenishDeveloperItems(Game& game){
 game.consolidateMaterials();
 std::array<bool,ItemKindCount> owned{};
 for(const auto& value:game.bag)if(!value.empty())owned[int(value.kind)]=true;
 for(const auto& value:game.equipment)if(!value.empty())owned[int(value.kind)]=true;
 // A complete test copy never changes the quest flags or consumes a shard.
 if(!owned[int(Kind::DawnHeart)])giveDeveloperItem(game,item(Kind::DawnHeart));
 for(int slot=0;slot<EquipSize;slot++)for(int id=1;id<ItemKindCount;id++){
  const Kind kind=Kind(id);
  if(!owned[id]&&gearSlot(kind)==slot)giveDeveloperItem(game,item(kind));
 }
 for(int id=1;id<ItemKindCount;id++){
  const Kind kind=Kind(id);
  // Fragments must still be collected from their guardians to test the quest.
  if(!owned[id]&&gearSlot(kind)<0&&!dawnArtifact(kind)&&!isAmmo(kind)&&potionSlotFor(kind)<0)
   giveDeveloperItem(game,item(kind));
 }
}
inline void replenishDeveloperSupplies(Game& game){
 std::array<int,DeveloperSupplies.size()> missing{};
 for(std::size_t i=0;i<DeveloperSupplies.size();i++){
  auto [kind,minimum]=DeveloperSupplies[i];
  int available=game.bagCount(kind);
  // Older saves can contain oversized stacks. Keep them intact.
  if(available>=minimum&&std::any_of(game.bag.begin(),game.bag.end(),[kind](const Item& value){
    return value.kind==kind&&value.count>99;
  }))continue;
  int remaining=std::max(minimum,available);
  // Reuse existing stacks and consolidate small stacks before taking new slots.
  for(auto& stack:game.bag){
   if(stack.kind!=kind||stack.empty())continue;
   int count=std::min(remaining,99);
   if(count>0)stack.count=count;
   else stack={};
   remaining-=count;
  }
  missing[i]=remaining;
 }
 for(std::size_t i=0;i<DeveloperSupplies.size();i++){
  Kind kind=DeveloperSupplies[i].kind;
  int remaining=missing[i];
  while(remaining>0){
   int added=std::min(remaining,99);
   if(!giveDeveloperItem(game,item(kind,0,added)))break;
   remaining-=added;
  }
 }
}
inline void refreshDeveloperLoadout(Game& game){
 // Keep older oversized inventories intact if the tail still holds items.
 if(game.bag.size()<DeveloperBagLimit||
    (game.bag.size()>MaxDeveloperBagSlots&&std::all_of(game.bag.begin()+DeveloperBagLimit,game.bag.end(),[](Item v){return v.empty();})))
  game.bag.resize(DeveloperBagLimit);
 for(int& rank:game.skillRanks)rank=std::max(rank,1);
 game.learnedSpells=AllSpells;
 if(!game.knowsSpell(game.selectedSpell))game.chooseSpell(Spell::Fireball);
 replenishDeveloperSupplies(game);
 replenishDeveloperItems(game);
 for(const auto& profile:SkillProfiles){
  if(gearSlot(profile.weapon)!=0)continue;
  int freeSlot=-1;bool bound=false;
  for(int i=0;i<WeaponWheelSize;i++){
   const Slot source=game.weaponSource(i);
   if(source.place==Place::None&&freeSlot<0)freeSlot=i;
   if(source.place!=Place::None&&archetype(game.weaponWheel[i].kind)==profile.weapon)bound=true;
  }
  if(!bound&&freeSlot>=0){
   const auto weapon=std::find_if(game.bag.begin(),game.bag.end(),[&](const Item& value){
    return !value.empty()&&archetype(value.kind)==profile.weapon;
   });
   if(weapon!=game.bag.end())game.weaponWheel[freeSlot]={weapon->kind,weapon->tier};
   else if(archetype(game.equipment[0].kind)==profile.weapon)
    game.weaponWheel[freeSlot]={game.equipment[0].kind,game.equipment[0].tier};
  }
 }
}
inline bool developerSpawnSafe(const Game& g,V pos){
 if(!g.walkable(pos))return false;
 if(!g.inTower())for(const auto& enemy:g.enemies)if(enemy.alive&&distance(enemy.pos,pos)<enemy.radius()+.75f)return false;
 return true;
}
inline bool findDeveloperLanding(const Game& g,V target,const FieldSite* site,V& landing,int rings=16,float spacing=.25f){
 for(int ring=0;ring<=rings;ring++)for(int angle=0;angle<(ring?24:1);angle++){
  const float a=angle*2.f*AnimationPi/24;
  const V p=target+V{std::cos(a),std::sin(a)}*(ring*spacing);
  if(developerSpawnSafe(g,p)&&(!site||&fieldRegion(g.location,p)==site)){landing=p;return true;}
 }
 return false;
}
inline bool jumpToDeveloperSite(Game& g,const FieldSite& site){
 if(!g.developerSession||g.location!=site.realm||g.inTower()||g.dead()||g.storyBlocked())return false;
 const int destination=developerDestination(site.id);
 V landing{};
 int gift=-1;
 for(int k=0;k<Game::ShrineCount;k++)if(std::string(site.id)==Game::ShrineTypes[k].id)gift=k;
 if(gift>=0){
  const auto* s=g.shrine(gift);
  if(!s||s->spent||distance(site.position,s->pos)>.01f)return false;
  // A pursuer can still occupy the arrival spot after the player leaves.
  // Try the far side before searching the whole interaction area, so
  // that a pursuer at the usual landing cannot immediately close the gap.
  // Leave a margin for float rounding at the interaction radius.
  constexpr int rings=10;
  constexpr V offset{1.25f,1.25f};
  if(!findDeveloperLanding(g,s->pos+offset,nullptr,landing,2)&&
     !findDeveloperLanding(g,s->pos-offset,nullptr,landing,2)&&
     !findDeveloperLanding(g,s->pos,nullptr,landing,rings,(Game::ShrineRange-.001f)/rings))return false;
 }else if(destination<0||!findDeveloperLanding(g,DeveloperDestinations[destination].spawn,&site,landing,32))return false;
 // A lifted boulder follows the player until release. A map jump must
 // not steer it across the whole realm. Leave airborne rocks on course.
 for(auto& e:g.enemies)if(e.boulderWindup>0&&distance(e.pos,landing)>BoulderMaxRange){
  e.boulderWindup=0;
  e.boulderCd=std::max(e.boulderCd,double(BoulderFirstDelay));
 }
 g.resetShieldGuard();g.cancelBow();g.cancelMeleeHold();g.clearHeroKnockback();g.clearHeroHitReaction();g.clearSandPrison();g.clearMarshRoots();
 g.closeCorpse();g.rollRemaining=g.swing=g.stepDistance=0;
 g.animation.stopSprint();g.animation.moving=false;g.animation.moveBlend=0;
 g.player=landing;g.travelRemainder={};
 return true;
}
inline bool summonDeveloperEnemy(Game& game,int type){
 if(!game.developerSession||game.inTower()||game.dead()||game.storyBlocked()||type<0||type>=EnemyTypeCount)return false;
 const auto& info=enemyInfo(type);
 int id=FirstSummonedEnemyId;
 for(const auto& enemy:game.enemies)if(summonedEnemyId(enemy.id)){
  if(enemy.id==std::numeric_limits<int>::max())return false;
  id=std::max(id,enemy.id+1);
 }
 const V forward=normalized(length(game.facing)>.001f?game.facing:V{1,1});
 // A large body can see through a gap without being able to leave it.
 // Prefer an open approach, keeping the first legal detour as a fallback.
 const bool wide=Game::largeMeleeBoss(type);
 const bool heavy=wide||type==BellKeeper;
 const float reach=wide?Game::LargeBossWindupRange:info.attackReach;
 std::vector<V> detours;
 const bool deck=game.inRidge()&&ridge::bridgeDeck(game.player);
 const V span=ridge::BridgeB-ridge::BridgeA;
 const V center=ridge::BridgeA+span*ridge::along(game.player,ridge::BridgeA,ridge::BridgeB);
 const float offset=distance(center,game.player);
 V chosen{};
 bool found=false;
 auto consider=[&](V pos){
  if(!game.enemyPositionClear(pos,info.radius)||!game.clearEnemySegment(game.player,pos,0))return false;
  for(const auto& e:game.enemies)if(distance(e.pos,pos)<e.radius()+info.radius+.2f)return false;
  if(!found){chosen=pos;found=true;}
  if(heavy||deck){
   const V end=game.player+normalized(pos-game.player)*(reach-.01f);
   if(!game.clearEnemySegment(pos,end,info.radius)){
    if(heavy)detours.push_back(pos);
    if(!deck||offset>=reach-.01f)return false;
    const V axis=normalized(span)*(ridge::dot(pos-center,span)<0?-1.f:1.f);
    const V stop=center+axis*std::sqrt((reach-.01f)*(reach-.01f)-offset*offset);
    if(!game.clearEnemySegment(pos,stop,info.radius)||!game.clearEnemySegment(stop,game.player,0))return false;
   }
  }
  chosen=pos;
  return true;
 };
 const float first=std::max(3.f,info.radius+HeroBodyRadius+.5f);
 bool ready=false;
 for(float range=first;range<=6.f&&!ready;range+=.5f){
  for(int step=0;step<24&&!ready;step++){
   const int direction=step%2?(step+1)/2:-step/2;
   ready=consider(game.player+rotateAbilityDirection(forward,direction*AnimationPi/12)*range);
  }
  if(!ready&&deck){
   // A dune has only 0.01 tile of lateral slack. The two exact deck
   // positions between the regular directions still obey all collisions.
   const V along=normalized(span)*std::sqrt(range*range-offset*offset)*(ridge::dot(forward,span)<0?-1.f:1.f);
   ready=consider(center+along)||consider(center-along);
  }
 }
 if(!found)return false;
 // The ring of columns in the heart of the forest leaves no straight
 // approach. A wide boss still needs a way round even when its spells
 // are cooling down. Prefer the first reachable spot to a trapped one.
 if(!ready)for(V pos:detours){
  std::vector<V> turns;
  const Enemy test=game.makeEnemy(id,type,pos);
  if(game.planLocalRoute(test,game.player,reach-.001f,turns,{},true)&&!turns.empty()&&
     distance(turns.front(),game.player)<reach&&game.clearStrikeLane(test,turns.front(),game.player)){
   chosen=pos;
   break;
  }
 }
 Enemy enemy=game.makeEnemy(id,type,chosen);
 const V toward=game.player-chosen;
 if(smoothEnemyTurn(type))enemy.animation.faceAim(toward.x,toward.y,true);
 else enemy.animation.face(toward.x,toward.y);
 enemy.behavior=EnemyBehavior::Chase;
 game.enemies.push_back(enemy);
 return true;
}
inline bool developerStart(Game& current,int destination,bool reset,unsigned seed=12593){
 if(destination<0||destination>=DeveloperDestinationCount)return false;
 Game candidate=reset?Game(seed,current.difficulty):current;const auto& target=DeveloperDestinations[destination];
 if(reset)candidate.equipment[4]=item(Kind::ScoutBoots); // DEV also has the complete equipment catalogue.
 if(target.location==WorldLocation::MageTower){candidate.enterMageTower();candidate.towerFloor=target.floor;candidate.dawnQuest=DawnQuest::AtTower;}
 else{candidate.activateField(target.location);candidate.towerFloor=0;if(target.location==WorldLocation::Ridge){candidate.collectedFragments=std::max(4,candidate.collectedFragments);candidate.bossDead=candidate.desertBossDead=candidate.volcanoBossDead=candidate.marshBossDead=true;candidate.dawnQuest=DawnQuest::AtTower;}
 if(target.location==WorldLocation::Swamp){candidate.collectedFragments=std::max(3,candidate.collectedFragments);candidate.desertBossDead=candidate.volcanoBossDead=true;candidate.dawnQuest=DawnQuest::AtTower;}if(target.location==WorldLocation::Desert||target.location==WorldLocation::Volcano){candidate.collectedFragments=std::max(target.location==WorldLocation::Volcano?2:1,candidate.collectedFragments);candidate.dawnQuest=DawnQuest::AtTower;if(target.location==WorldLocation::Volcano)candidate.desertBossDead=true;}if(candidate.storyBlocked())candidate.dawnQuest=DawnQuest::AtTower;}
 V spawn{};
 const FieldSite* site=target.location==WorldLocation::MageTower?nullptr:&fieldRegion(target.location,target.spawn);
 if(!findDeveloperLanding(candidate,target.spawn,site,spawn))return false;
 candidate.cancelEnemyAttacks();candidate.clearSandPrison();
 candidate.player=spawn;candidate.travelRemainder={};candidate.facing={0,-1};candidate.animation={};candidate.animation.face(0,-1);
 candidate.resetShieldGuard();candidate.cancelBow();candidate.closeCorpse();candidate.openedChest=-1;candidate.towerReturnPending=false;
 candidate.rollRemaining=candidate.rollCd=candidate.spellGesture=candidate.swing=candidate.attackCd=candidate.spellCd=candidate.potionCd=candidate.strongCutCd=candidate.piercingArrowCd=candidate.healingCd=candidate.healingPulse=candidate.hurt=candidate.stepDistance=0;
 candidate.meleeDuration=SwingDuration;candidate.swingStrong=candidate.lastBowPiercing=false;candidate.manaRegenTime=0;
 candidate.weaponSkillCds={};
 candidate.rain={};candidate.arrows.clear();candidate.fireballs.clear();candidate.explosions.clear();candidate.effects.clear();candidate.combatImpacts.clear();candidate.duneDust.clear();candidate.pierceFlashes.clear();candidate.sounds.clear();
 if(!candidate.developerSession||candidate.level<DeveloperLevel){
  candidate.level=DeveloperLevel;
  candidate.xp=0;
 }
 candidate.allocationRequired=false;
 candidate.developerSession=true;
 candidate.hp=float(candidate.maxHp());candidate.mana=float(candidate.maxMana());
 candidate.skillAssigned.fill(true);
 refreshDeveloperLoadout(candidate);
 if(reset){
  // The catalogue includes a spendable sample coin. Count it in the budget.
  int budget=0;
  for(int cost:BagUpgradePrices)budget+=cost;
  candidate.gold=std::max(0,budget-candidate.bagCount(Kind::Gold));
 }
 candidate.say(std::string("DEV — ")+target.name);
 current=std::move(candidate);return true;
}
}
