#include "../src/developer_mode.hpp"

// Run real movement on the generated maps. The hero is visible at first,
// then sprints behind the shrine. Lose the hero after the first attack
// and require a return around the same base followed by a new patrol.
void shrinePursuitTests(){
 Game g(91338);
 for(auto realm:FieldRealms){
  g.activateField(realm);
  int type=-1;
  for(int t=0;t<EnemyTypeCount;t++)if(t!=CopperOwl&&enemyInfo(t).realm==realm&&
     (type<0||enemyInfo(t).radius>enemyInfo(type).radius))type=t;
  check(type>=0,"each field has a ground pursuer");
  for(int k=0;k<Game::ShrineCount;k++){
   const auto* shrine=g.shrine(k);
   check(shrine!=nullptr,"shrine present on generated patrol map");
   const V center=shrine->pos;
   const float offset=Game::ShrineRadius+enemyInfo(type).radius+.08f;
   const V from=center-V{offset,0};
   g.enemies={g.makeEnemy(339,type,from)};
   auto& e=g.enemies.front();
   e.boarChargeCd=e.boulderCd=e.abilityCd=e.eruptionCd=e.keeperRootsCd=e.sandPrisonCd=99;
   g.player=center+V{1.35f,1.98f};
   if(k==Game::AttackGift){g.attackSeconds=0;check(g.useShrine(k),"pursuit past a spent shrine");}
   check(g.enemyPositionClear(from,e.radius())&&g.walkable(g.player)&&g.canSeePlayer(e),
         "pursuer starts on legal ground with a clear view");
   bool hidden=false,clear=true,chasing=true;
   for(int f=0;f<600&&e.windup==0;f++){
    g.update(1.f/60,f&&g.player.y>center.y+.05f?V{0,-1}:V{},false,true);
    hidden|=!g.canSeePlayer(e);
    chasing&=e.behavior==EnemyBehavior::Chase&&!e.detour.unreachable;
    clear&=g.enemyPositionClear(e.pos,e.radius(),0);
   }
   check(hidden&&chasing&&clear&&e.windup>0&&g.canSeePlayer(e),"round the shrine and attack after regaining sight");
   for(const auto& site:FieldSites)if(site.realm==realm&&distance(site.position,center)>17){g.player=site.position;break;}
   bool home=false,patrol=false;
   for(int f=0;f<900&&!patrol;f++){
    g.update(1.f/60,{},false);
    clear&=g.enemyPositionClear(e.pos,e.radius(),0);
    home|=distance(e.pos,e.home)<.30f;
    patrol=home&&e.behavior==EnemyBehavior::Patrol&&distance(e.pos,e.home)>.35f;
   }
   check(home&&patrol&&clear,"return around the shrine and resume patrol on clear ground");
  }
 }
 // Two ibex used to shuffle in the same gap indefinitely after one reached
 // the hero. Reproduce the approach across the pass at the original rate.
 Game pair;
 pair.activateField(WorldLocation::Ridge);
 pair.ridgeLight={true,true,true};
 const V c=pair.attackShrine()->pos;
 const V a=normalized(V{-1,-1}),b{-a.y,a.x};
 pair.hp=1000; // Keep the hero alive while the second pursuer comes around.
 pair.player=c+a*1.55f+b*1.89f;
 pair.enemies={pair.makeEnemy(344,SlateIbex,c-a*1.95f),pair.makeEnemy(246,SlateIbex,c-a*1.5f+b*1.67f)};
 for(auto& e:pair.enemies)e.boarChargeCd=e.abilityCd=99;
 bool hit[2]{},clear=true;
 for(int f=0;f<360&&!(hit[0]&&hit[1]);f++){
  const V to=c+a*1.55f-b*.8f-pair.player;
  pair.update(1.f/30,f&&length(to)>.075f&&ridge::dot(to,b)<0?normalized(to):V{},false,true);
  for(int j=0;j<2;j++){
   const auto& e=pair.enemies[j];
   hit[j]|=e.windup>0&&pair.canSeePlayer(e);
   clear&=e.behavior==EnemyBehavior::Chase&&pair.enemyPositionClear(e.pos,e.radius(),0);
  }
  clear&=separatedEnemies(pair);
 }
 check(clear&&hit[0]&&hit[1],"both pursuers find room to attack around a single shrine");
}

void speedShrineTests(){
 shrinePursuitTests();
 std::array<std::array<V,FieldRealms.size()>,Game::ShrineCount> first{};
 const V offset{1.6f,0};
 for(unsigned trial=0;trial<40;trial++){
  Game g(91337+trial);
  for(auto realm:FieldRealms){
   const int index=regionIndex(realm);
   check(g.activateField(realm),"enter the field with all shrines");
   for(int k=0;k<Game::ShrineCount;k++){
    const auto* s=g.shrine(k);
    check(s&&!s->spent,"one fresh shrine of each kind per field");
    const V site=s->pos;
    for(int other=0;other<k;other++)
     check(distance(site,g.shrine(other)->pos)>=14.f,"gifts have separate interaction and minimap zones");
    if(!trial)first[k][index]=site;
    else check(distance(site,first[k][index])>.001f,"new expeditions shuffle each kind of shrine");
    check(!g.walkable(site)&&!g.enemyPositionClear(site,.25f)&&!g.clearEnemySegment(site-offset,site+offset,.25f),"shrine collision for hero and pathfinding");
    const float body=g.shrineLaneBody(),lane=Game::ShrineRadius+body+.08f;
    V previous=site+V{lane,0};
    for(int i=1;i<=16;++i){
     const float angle=2*AnimationPi*i/16;
     const V direction{std::cos(angle),std::sin(angle)};
     const V next=site+direction*lane;
     check(g.enemyPositionClear(next,body)&&g.clearEnemySegment(previous,next,body),
           "largest local creature has a continuous path around the shrine");
     previous=next;
     check(g.walkable(site+direction*1.6f)&&g.walkable(site+direction*2.05f)&&g.walkable(site+direction*Game::ShrineRange),"clear interaction ring in all directions");
    }
    g.player=site+offset*2;
    check(!g.useShrine(k)&&!s->spent,"out-of-reach shrine stays intact");
    g.player=site+offset;
    auto& timer=g.*Game::ShrineTypes[k].timer;
    if(timer>0)check(!g.useShrine(k)&&!s->spent,"active blessing preserves next shrine");
    timer=0;
    check(g.nearbyShrine()==k&&g.useShrine(g.nearbyShrine())&&timer==60&&s->spent,"activate a shrine once");
    timer=33+k;
   }
   check(g.speedSeconds==33&&g.attackSeconds==34&&g.defenseSeconds==35,"three gifts work independently");
  }
  g.enterMageTower();
  for(int k=0;k<Game::ShrineCount;k++)check(!g.shrine(k)&&!g.useShrine(k),"tower has no field shrine");
  for(auto realm:FieldRealms){
   g.activateField(realm);
   for(int k=0;k<Game::ShrineCount;k++){
    g.*Game::ShrineTypes[k].timer=0;
    g.player=g.shrine(k)->pos+offset;
    check(g.shrine(k)->spent&&!g.useShrine(k),"returning to a field cannot renew any shrine");
   }
  }
 }
 Game g;
 g.enemies.clear();g.props.clear();g.player=g.speedShrine()->pos+V{1.6f,0};
 check(g.useSpeedShrine(),"activate timed speed test");
 g.player=g.attackShrine()->pos+V{1.6f,0};
 check(g.useShrine(Game::AttackGift),"activate timed attack test");
 g.player=g.defenseShrine()->pos+offset;
 const float originalDefense=g.defense();
 check(g.useShrine(Game::DefenseGift)&&std::abs(g.defense()-originalDefense*1.3f)<.0001f,"activate timed armor boost");
 g.allocationRequired=true;g.update(.05f,{},false);
 check(g.defenseSeconds==60&&g.attackSeconds==60&&g.speedSeconds==60,"paused simulation does not consume blessing");
 g.allocationRequired=false;
 // Measure horizontal displacement on flat ground, away from slope corrections.
 g.player={4,4};
 g.shrines[Game::SpeedGift][0].pos={2.4f,4};
 for(bool boots:{false,true})for(bool run:{false,true}){
  Game slow=g;
  if(boots)slow.equipment[4]=item(Kind::Boots);
  slow.speedSeconds=0;slow.animation.runBlend=run?1.f:0.f;
  Game fast=slow;fast.speedSeconds=g.speedSeconds;
  const V start=slow.player;
  slow.update(.05f,{1,0},false,run);fast.update(.05f,{1,0},false,run);
  check(distance(slow.player,start)>.01f&&std::abs(distance(fast.player,start)-1.3f*distance(slow.player,start))<.00005f,"30 percent faster with and without boots, walking or running");
 }
 Game roll=g;roll.speedSeconds=0;
 check(roll.startRoll({1,0})&&g.startRoll({1,0}),"roll while blessed");
 roll.update(.05f,{1,0},false);g.update(.05f,{1,0},false);
 check(distance(roll.player,g.player)<.00001f,"roll speed unchanged");
 for(int n=1;n<1199;++n)g.update(.05f,{},false);
 check(g.defenseSeconds>.049&&g.defenseSeconds<.051&&g.attackSeconds>.049&&g.attackSeconds<.051&&g.speedSeconds>.049&&g.speedSeconds<.051,"blessing holds through the last second");
 g.update(.05f,{},false);
 g.player={4,4};
 check(!g.defenseSeconds&&g.defense()==originalDefense&&!g.attackSeconds&&!g.speedSeconds&&!g.useSpeedShrine(),"expires at 60 seconds and cannot be renewed");
 const V start=g.player;
 g.speedSeconds=.025;g.update(.05f,{1,0},false);
 check(std::abs(distance(start,g.player)-WalkSpeed*.05f*1.15f)<.00005f,"last partial tick prorated");
 // Defense scales the armor stat, with fractional points retained until impact.
 for(auto mode:{Difficulty::Easy,Difficulty::Normal,Difficulty::Hard}){
  Game hero(951,mode);
  const float scale=difficultyRules(mode).damagePercent*.01f;
  const float base=hero.defense(),magic=hero.incomingDamage(24,DamageType::Magic);
  hero.defenseSeconds=60;
  check(std::abs(hero.defense(5)-(base+5)*1.3f)<.0001f,"stat preview multiplies allocated defense points");
  check(hero.incomingDamage(24,DamageType::Magic)==magic,"magic resistance unchanged");
  for(bool shield:{false,true}){
   hero.equipment[2]=shield?item(Kind::Shield):Item{};
   float expected=(base+power(hero.equipment[2]))*1.3f;
   check(std::abs(hero.defense()-expected)<.0001f,"changing equipment recomputes active protection");
   hero.hp=100;
   hero.enemyAbilityDamage(24,DamageType::Physical,hero.player,false,0,0);
   check(std::abs(100-hero.hp-(24-expected*.45f)*scale)<.001f,"physical hit resolves fractional defense before difficulty");
   check(std::abs(hero.incomingDamage(1,DamageType::Physical)-2.f*scale)<.0001f,"protection respects damage floor");
  }
 }
 // Compare real HP changes, not only the rounded attack number in the HUD.
 for(bool critical:{false,true})for(auto mode:{Difficulty::Easy,Difficulty::Normal,Difficulty::Hard}){
  Game duel(951,mode);duel.enemies.clear();duel.props.clear();duel.player={7,7};
  auto loss=[&](double timer,int test){
   duel.attackSeconds=timer;
   Enemy target=duel.makeEnemy(44,StoneGuardianType,{8.4f,7});
   target.hp=target.maxHp=1000;
   duel.enemies={target};
   if(test==2){
    duel.arrows.push_back({duel.player,{20,0},4,duel.arrowDamage(1),false,1,{},critical,true});
    duel.updateArrows(.12f);
   }else duel.hit(duel.enemies[0],42,test==1?DamageType::Magic:DamageType::Physical,critical);
   return 1000-duel.enemies[0].hp;
  };
  for(int test=0;test<3;test++){
   const float base=loss(0,test),boost=loss(30,test);
   check(base>0&&std::abs(boost-base*(test==1?1.f:1.3f))<.001f,"30 percent after armor on physical hits including arrows and criticals, no change to spells");
  }
  for(Kind kind:{Kind::Sword,Kind::Axe,Kind::Dagger,Kind::Spear,Kind::Bow}){
   duel.equipment[0]=item(kind);
   duel.attackSeconds=0;const int base=duel.displayedAttack();
   duel.attackSeconds=60;
   check(duel.displayedAttack()==int(std::lround(1.3f*base))&&duel.displayedAttack(2)==int(std::lround(1.3f*(base+4))),"HUD and stat preview include the bonus once");
  }
 }
}
