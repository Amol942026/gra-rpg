#include "../src/game.hpp"
#include <cstdlib>
#include <fstream>
#include <iostream>
using namespace ember;
int checks=0;
void check(bool b,const char* label){checks++;if(!b){std::cerr<<"FAIL: "<<label<<"\n";std::exit(1);}}
int total(const Game&g){int n=0;for(auto&i:g.bag)if(!i.empty())n+=i.count;for(auto&i:g.equipment)if(!i.empty())n+=i.count;for(auto&i:g.ground)if(!i.value.empty())n+=i.value.count;for(auto&e:g.enemies)for(auto&i:e.loot)if(!i.empty())n+=i.count;return n;}
#include "roll_tests.hpp"
#include "owl_storm_tests.hpp"
#include "audio_events_tests.hpp"
#include "spell_learning_tests.hpp"
#include "world_expansion_tests.hpp"
#include "combat_press_tests.hpp"
#include "play_clock_tests.hpp"
#include "crowd_combat_tests.hpp"
#include "progression_tests.hpp"
#include "corpse_tests.hpp"
#include "patrol_tests.hpp"
#include "pursuit_tests.hpp"
#include "performance_invariants.hpp"
#include "forest_loot_tests.hpp"
#include "mushroom_tests.hpp"
#include "bow_tests.hpp"
#include "ammunition_tests.hpp"
#include "speed_shrine_tests.hpp"
#include "power_attack_tests.hpp"
#include "spear_tests.hpp"
#include "intro_tests.hpp"
#include "forest_expansion_tests.hpp"
#include "tower_tests.hpp"
#include "skill_tests.hpp"
#include "tower_floors_tests.hpp"
#include "developer_tests.hpp"
#include "critical_healing_tests.hpp"
#include "tower_stairs_tests.hpp"
#include "desert_tests.hpp"
#include "sand_prison_tests.hpp"
#include "sprint_tests.hpp"
#include "sword_stow_tests.hpp"
#include "shadow_tests.hpp"
#include "rarity_loot_tests.hpp"
#include "trade_tests.hpp"
#include "trophy_tests.hpp"
#include "sword_pose_tests.hpp"
#include "hero_motion_tests.hpp"
#include "walk_tests.hpp"
#include "weapon_carry_tests.hpp"
#include "treasure_tests.hpp"
#include "combat_facing_tests.hpp"
#include "equipment_appearance_tests.hpp"
#include "loot_controls_tests.hpp"
#include "loot_all_tests.hpp"
#include "treant_tests.hpp"
#include "guardian_boulder_tests.hpp"
#include "guardian_gait_tests.hpp"
#include "expanded_loot_tests.hpp"
#include "performance_collision_tests.hpp"
#include "field_collision_tests.hpp"
#include "boar_charge_tests.hpp"
#include "volcano_tests.hpp"
#include "dialogue_context_tests.hpp"
#include "enemy_ability_tests.hpp"
#include "enemy_death_tests.hpp"
#include "realm_balance_tests.hpp"
#include "difficulty_tests.hpp"
#include "shield_guard_tests.hpp"
#include "combat_timing_tests.hpp"
#include "grimoire_tests.hpp"
int main(int argc,char** argv){
 grimoireTests();
 shieldGuardTests();
 combatTimingTests();
 combatOrderTests();
 combatChargeTests();
 overlappingAttacksTests();
 std::ofstream balanceReport;
 for(int i=1;i<argc;i++)if(std::string(argv[i])=="--balance-report"&&i+1<argc){
  balanceReport.open(argv[++i]);check(balanceReport.good(),"open realm balance report");
 }
 auto* results=balanceReport.is_open()?&balanceReport:nullptr;
 realmBalanceTests(results);
 realmBalanceTests(results,Difficulty::Easy);
 realmBalanceTests(results,Difficulty::Hard);
 difficultyTests(results);
 forestLootTests(results);
 trophyTests(results);
 if(results)balanceReport.close();
 spellLearningTests();
 enemyAbilityTests();
 owlStormTests();
 enemyDeathTests();
 dialogueContextTests();
 volcanoTests();
 boarChargeTests();
 playClockTests();
 cinderhornChargeTests();
 performanceCollisionTests();
 fieldCollisionTests();
 expandedLootTests();
 guardianGaitTests();
 guardianBoulderTests();
 treantTests();
 lootControlsTests();
 lootAllTests();
 equipmentAppearanceTests();
 combatFacingTests();
 treasureTests();
 heroMotionTests();
 walkTests();
 weaponCarryTests();
 swordPoseTests();
 tradeTests();
 shadowTests();
 rarityLootTests();
 sprintTests();
 swordStowTests();
 sandPrisonTests();
 desertTests();
 towerStairsTests();
 criticalHealingTests();
 developerTests();
 powerAttackTests();
 spearTests();
 towerFloorsTests();
 skillTests();
 towerTests();
 introTests();
 corpseTests();
 patrolTests();
 pursuitTests();
 scrollingSurfaceTests();
 routeIndexTests();
 forestExpansionTests();
 mushroomTests();
 bowTests();
 ammunitionTests();
 speedShrineTests();
 Game g;check(g.ground.empty(),"new game starts without any ground items");g.player={8,19}; // Local inventory fixture, independent of world arrival.
 g.addGround(item(Kind::Sword,1),{7.2f,18.2f});g.addGround(item(Kind::Health,0,2),{8.2f,18.1f});g.addGround(item(Kind::Helmet),{9,18.7f});
 int n=total(g);int id=g.ground[0].id,potionId=g.ground[1].id;
 check(g.transfer({Place::Ground,id},{Place::Bag,5}),"ground to backpack");check(total(g)==n,"item conservation");
 check(g.ground.size()==2&&!g.get({Place::Ground,id})&&g.bag[5].kind==Kind::Arrow&&
       g.bag[5].count==20&&g.bag[6].kind==Kind::Sword,"occupied pickup target keeps its arrows and stores the sword in the first hole");
 {
  Game pack=g;
  for(auto& slot:pack.bag)if(slot.empty())slot=item(Kind::Axe);
  const Slot helm{Place::Ground,pack.ground.back().id};
  check(!pack.planTransfer(helm,{Place::Bag,1}).allowed()&&!pack.transfer(helm,{Place::Bag,1})&&
        pack.message=="Brak miejsca w plecaku."&&pack.get(helm)->kind==Kind::Helmet&&pack.bag[1].kind==Kind::Mana,"full pack cannot exchange ground loot");
  check(!pack.takeGroundStack({Place::Ground,potionId},{Place::Bag,1},2)&&pack.bag[0].count==5,"full pack leaves the picked stack untouched");
  pack.bag[9]={};pack.bag[18]={};
  check(pack.transfer(helm,{Place::Bag,18})&&pack.bag[9].kind==Kind::Helmet&&pack.bag[18].empty(),"earliest empty slot wins even over another empty slot");
 }
 int oldDamage=g.damage();check(g.transfer({Place::Bag,6},{Place::Equip,0}),"equip weapon swap");check(g.damage()>oldDamage,"weapon changes damage");check(total(g)==n,"swap conservation");
 check(!g.transfer({Place::Bag,0},{Place::Equip,0}),"reject potion in weapon slot");check(total(g)==n,"rejection preserves inventory");
 g.addGround(item(Kind::Health),{25,25});check(!g.transfer({Place::Ground,g.ground.back().id},{Place::Bag,6}),"reject distant loot");
 check(g.transfer({Place::Ground,potionId},{Place::Bag,0}),"stack health potions by stable ID");check(g.bag[0].count==7,"stack count");
 check(g.ground.size()==2&&!g.get({Place::Ground,potionId}),"complete pickup removes only the emptied ground slot");
 g.hp=20;check(g.use({Place::Bag,0}),"use potion");check(g.hp==70&&g.bag[0].count==6,"heal and consume");check(!g.use({Place::Bag,0}),"potion cooldown");
 g.potionCd=0;g.hp=g.maxHp();check(!g.use({Place::Bag,0}),"no waste at full health");
 int oldTotal=total(g);check(g.drop({Place::Bag,2},g.player),"drop inventory item");check(total(g)==oldTotal,"drop conservation");
 check(!g.drop({Place::Bag,3},{0,0}),"reject invalid drop");
 g.player=g.enemies[0].pos;g.enemies[0].hp=1;size_t previousGround=g.ground.size();check(g.attack(),"attack triggers");check(!g.enemies[0].alive&&g.kills==1,"combat kill");check(g.ground.size()==previousGround&&g.findCorpse(g.enemies[0].id),"kill keeps loot in the body without scattering ground items");
 check(!g.attack(),"attack cooldown");g.learnedSpells=spellBit(Spell::Fireball);g.selectedSpell=Spell::Fireball;g.mana=100;check(g.spell(),"spell cast");check(g.mana==90,"spell mana cost");check(!g.spell(),"spell cooldown");
 g.hp=0;check(!g.use({Place::Bag,0}),"dead cannot consume");check(!g.attack(),"dead cannot attack");
 Game a,b;for(int i=0;i<60;i++)a.update(1.f/60,{1,0},false);for(int i=0;i<120;i++)b.update(1.f/120,{1,0},false);check(distance(a.player,b.player)<.002f,"movement independent of frame rate");
 for(int type=PeatToad;type<=BellKeeper;type++){
  float reference=-1;
  Game first;first.props.clear();first.enemies.clear();first.player={12,18};
  first.enemies.push_back({0,type,{15,15},{15,15},100,100});
  first.enemies.front().animation.direction=Direction::NE;
  first.update(1.f/60,{},false);
  const auto opening=actorFacing(first.enemies.front().animation.facingAngle);
  check(std::abs(std::remainder(std::atan2(opening.y,opening.x)+AnimationPi/4,2*AnimationPi))<.01f,
        "a newly alert marsh enemy turns from its visible resting pose");
  for(int fps:{30,60,120})for(float target:{0.f,AnimationPi*.5f}){
   Game scene;scene.props.clear();scene.enemies.clear();
   const V at{15,15};
   scene.player=at+(target==0?V{2,-2}:V{2,2});
   scene.enemies.push_back({0,type,at,at,100,100});
   auto& e=scene.enemies.front();
   e.windup=.8f; e.abilityCd=10;
   const float start=target+1.6f;
   e.animation.facingAngle=std::atan2(std::sin(start)*ActorGroundSquash,std::cos(start));
   e.animation.facingInitialized=true;
   for(int i=0;i<fps/5;i++)scene.update(1.f/fps,{},false);
   const auto axis=actorFacing(e.animation.facingAngle);
   const float travelled=std::remainder(start-std::atan2(axis.y,axis.x),2*AnimationPi);
   if(reference<0)reference=travelled;
   check(travelled>.25f&&travelled<.8f&&std::abs(travelled-reference)<.01f,
         "marsh enemy turns through equal ground bearings in equal time, including across the angle seam");
  }
 }
 Game c;c.bag[10]=item(Kind::Health,0,98);c.bag[11]=item(Kind::Health,0,8);check(c.transfer({Place::Bag,11},{Place::Bag,10}),"partial stack");check(c.bag[10].count==99&&c.bag[11].count==7,"stack limit preserves remainder");
 c.player=c.enemies.back().pos;c.enemies.back().hp=1;c.learnedSpells=spellBit(Spell::Fireball);c.selectedSpell=Spell::Fireball;c.spell();c.update(.01f,{},false);check(c.bossDead,"boss objective");
 const V directions[8]={{1,-1},{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1},{0,-1}};
 for(int d=0;d<8;d++){
  Game walk;walk.props.clear();walk.enemies.clear();walk.player={15,15};
  walk.update(.05f,directions[d],false);
  check(walk.animation.moving&&int(walk.animation.direction)==d,"player faces actual movement in eight screen directions");
  walk.update(.05f,{},false);
  check(!walk.animation.moving&&int(walk.animation.direction)==d,"player retains facing and stops walk cycle when idle");
  for(int type=0;type<EnemyTypeCount;type++){
   Game chase;chase.props.clear();chase.enemies.clear();
   chase.enemies.push_back({0,type,{15,15},{15,15},100,100});
   chase.player=V{15,15}+normalized(directions[d])*std::max(3.f,enemyInfo(type).attackReach+.8f);
   if(type==CopperOwl){
    auto& owl=chase.enemies[0];owl.owlCooldown=0;chase.update(.05f,{},false);
    check(owl.owlFlight==ridge::Flight::Rise&&distance(owl.owlTarget,chase.player)<.001f&&int(owl.animation.direction)==d,
          "the owl turns toward its fixed dive target from all eight bearings");
    continue;
   }
   chase.update(.05f,{},false);
   check(chase.enemies[0].animation.moving&&int(chase.enemies[0].animation.direction)==d,"every enemy type faces its actual chase direction");
   chase.player={1.6f,1.6f};chase.update(.05f,{},false);
   check(!chase.enemies[0].animation.moving&&int(chase.enemies[0].animation.direction)==d,"enemy retains direction while idle");
   chase.player=chase.enemies[0].pos+normalized(directions[d])*.8f;
   chase.update(.05f,{},false);
   check(chase.enemies[0].windup>0&&!chase.enemies[0].animation.moving&&int(chase.enemies[0].animation.direction)==d,"enemy turns toward attack without walking");
  }
 }
 Game blocked;blocked.props.clear();blocked.enemies.clear();blocked.player={1.6f,15};
 blocked.update(.05f,{-1,0},false);check(!blocked.animation.moving,"blocked character does not walk in place");
 AnimationState slow,fast;
 for(int i=0;i<60;i++)slow.advance(.03f,.01f,1.f/60);
 for(int i=0;i<120;i++)fast.advance(.015f,.005f,1.f/120);
 check(std::abs(slow.phase-fast.phase)<.0001f&&slow.direction==fast.direction,"animation phase is independent of FPS");
 for(int i=0;i<8;i++){AnimationState pose;pose.moving=true;pose.phase=i/8.f;check(pose.walkFrame()==i,"all eight walk keyframes are selectable");}
 rollTests();
 audioEventTests();
 worldExpansionTests();
 combatPressTests();
 crowdCombatTests();
 progressionTests();
 std::cout<<"PASS: "<<checks<<" gameplay and animation checks\n";
}

