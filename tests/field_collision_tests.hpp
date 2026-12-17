#pragma once
void combatObstacleTests(){
 // Isolate each fixture at its authored position, including already looted chests.
 for(auto realm:FieldRealms){
  Game g;g.activateField(realm);g.enemies.clear();g.props.clear();g.ridgeLight={true,true,true};
  auto shoot=[&](V center,float radius){
   V start=center-V{2,0};
   for(bool piercing:{false,true}){
    g.arrows.push_back({start,{12,0},8,10,piercing,piercing?3:1});g.updateArrows(.34f);
    check(g.arrows.empty(),"solid scenery stops ordinary and piercing arrows even in a long step");
   }
   for(auto spell:{Spell::Fireball,Spell::IceShard,Spell::LightningOrb}){
    g.explosions.clear();g.fireballs.push_back({start,{12,0},8,10,false,spell});g.updateFireballs(.34f);
    check(g.fireballs.empty()&&g.explosions.size()==1&&std::abs(g.explosions.front().pos.x-(center.x-radius-.18f))<.001f,
          "projectile spell explodes at the near side of the solid");
   }
   g.player=center+V{1.6f,0};
   g.venomGlobs.push_back({start,{6,0},7,10,700});g.updateVenomGlobs(.67f,g.player,false,0);
   g.cinders.push_back({start,{7.5f,0},7,10,701});g.updateVolcanoAttacks(.54f,g.player,false,0);
   check(g.hp==g.maxHp()&&g.venomGlobs.empty()&&g.cinders.empty(),"the same cover protects against venom and cinders");
  };
  for(auto& c:g.chests)if(c.location==realm){
   shoot(c.pos,ChestRadius);c.opened=true;shoot(c.pos,ChestRadius);
  }
  if(g.hasFountains())for(V f:g.fountains())shoot(f,FountainRadius);
  if(g.inRidge()){
   for(int k=0;k<3;k++){
    const auto& b=ridge::Barriers[k];
    for(bool open:{false,true}){
     g.ridgeLight={open,open,open};
     g.arrows.clear();g.arrows.push_back({b.center-b.forward*2,b.forward*10,8,7});g.updateArrows(.4f);
     check(g.arrows.empty()!=open,"ridge ice stops arrows only until melted");
    }
   }
   check(g.solidContact(ridge::refugePoint(66,737),{.5f,0},.06f)==0,"refuge wall at the outer corner blocks shots");
   check(g.solidContact(ridge::bridgePosts().front().center,{.5f,0},.06f)==0,"the bridge post is solid for projectiles");
  }
 }
 Game g;g.props.clear();g.enemies.clear();g.player={20,20};
 const V chest=g.chests[2].pos;
 check(g.solidContact(chest-V{2,0},{4,0},.06f)>1,"a chest on another map cannot stop a shot");
 g.props.push_back({{20.9f,20},1,1});
 g.enemies.push_back(g.makeEnemy(700,0,{21.92f,20}));
 auto& e=g.enemies.front();const float health=e.hp;
 check(g.walkable(g.player)&&g.enemyPositionClear(e.pos,e.radius())&&!g.canSeePlayer(e),"both fighters fit on opposite sides of the rock");
 check(g.attack({1,0})&&e.hp==health,"ordinary sword swing cannot cross rock");
 g.skillRanks={1,1,1};g.attackCd=0;
 check(g.strongCut({1,0})&&e.hp==health,"strong cut cannot cross rock");
 g.props.clear();g.attackCd=0;
 check(g.attack({1,0})&&e.hp<health,"the same swing lands without cover");

 // At the willow a sight ray misses a root by less than the width of a
 // strike. Cover must work both before the windup and on the impact frame.
 for(bool winding:{false,true})for(int hz:{20,60,120}){
  Game swamp(74209);swamp.activateField(WorldLocation::Swamp);
  swamp.player={53.6859f,25.1141f};
  const V start={52.1563f,25.1453f};
  swamp.enemies={swamp.makeEnemy(4009,MarshLight,start)};
  auto& light=swamp.enemies.front();
  light.abilityCd=30;
  if(winding)light.windup=.005f;
  const float before=light.hp;
  check(swamp.canSeePlayer(light)&&swamp.attack(start-swamp.player)&&light.hp==before,
        "root leaves the hero visible but stops the sword");
  const float hp=swamp.hp;
  swamp.update(1.f/hz,{},false);
  check(swamp.hp==hp&&light.windup<=0,"root blocks a new attack and an incoming blow");
  for(int i=1;i<3*hz&&swamp.hp==hp;i++)swamp.update(1.f/hz,{},false);
  check(swamp.hp<hp&&distance(light.pos,start)>.01f&&swamp.weaponContactBlock(light.pos-swamp.player,MeleeCoverPadding)>1,
        "enemy steps around the root and strikes from a clear position");
 }
}

void spellCoverTests(){
 // Both victims fit within the blast. The rock only shields the far one.
 for(Spell s:{Spell::Fireball,Spell::LightningOrb}){
  Game g;g.enemies.clear();g.props={{{30,30},1,1}};g.player={26.5f,30};g.learnedSpells=AllSpells;
  const V face{30-propRadius(1)-.18f,30};
  const V farSide{30+propRadius(1)+enemyInfo(0).radius+.016f,30};
  const V exposed=face+V{0,enemyInfo(0).radius+.31f};
  for(auto p:{farSide,exposed})g.enemies.push_back(g.makeEnemy(410+int(g.enemies.size()),0,p));
  auto& covered=g.enemies.front();auto& flank=g.enemies.back();
  check(g.enemyPositionClear(farSide,covered.radius())&&g.enemyPositionClear(exposed,flank.radius())&&
        distance(face,farSide)<spellDefinition(s).radius+covered.radius(),"splash reaches both positions without cover");
  check(g.chooseSpell(s)&&g.spell({1,0}),"launch towards the rock");
  g.updateFireballs(.7f);
  check(covered.hp==covered.maxHp&&flank.hp<flank.maxHp&&g.combatImpacts.size()==1,
        "only the exposed victim receives damage and impact feedback");
  check(g.chooseSpell(Spell::FireRain)&&g.spell(farSide-g.player),"rain targets the far side directly");
  g.advanceAdvancedMagic(.5f);
  check(covered.hp<covered.maxHp,"overhead strikes still reach the ground behind the rock");
 }
 for(int hz:{144,198,234,327})for(auto spell:{Spell::Fireball,Spell::IceShard,Spell::LightningOrb}){
  Game g;g.enemies.clear();g.props.clear();g.player={30,30};g.learnedSpells=AllSpells;
  const auto& d=spellDefinition(spell);
  check(g.chooseSpell(spell)&&g.spell({1,0}),"cast into open terrain");
  const int end=int(std::ceil(double(d.range)*hz/d.speed));
  for(int n=1;n<end;n++)g.updateFireballs(1.f/hz);
  check(g.fireballs.size()==1&&g.explosions.empty(),"projectile survives until its last step");
  g.updateFireballs(1.f/hz);
  check(g.fireballs.empty()&&g.explosions.size()==1&&std::abs(distance(g.player,g.explosions[0].pos)-d.range)<.001f,
        "the blast happens at the range limit without an extra step");
 }
}

void venomRangeTests(){
 for(bool guarding:{false,true})for(bool moving:{false,true})for(bool inRange:{false,true}){
  Game g;g.props.clear();g.enemies.clear();g.equipment[2]=item(Kind::Shield);
  const V before={20,20};g.player=before-V{moving?.21f:0.f,0};
  if(guarding)check(g.holdShield({-1,0}),"guard before venom impact");
  g.venomGlobs.push_back({before-V{.6f,0},{6,0},inRange?.21f:.02f,10,700});
  g.updateVenomGlobs(.05f,before,false,0);
  check(g.venomGlobs.empty()&&(g.hp<g.maxHp())==(inRange&&!guarding),"venom only hits during its remaining flight");
  check(shieldDurability(g.equipment[2])==10-int(guarding&&inRange),"expired venom never costs a shield use");
 }
}

void fieldCollisionTests(){
 combatObstacleTests();
 spellCoverTests();
 venomRangeTests();
 for(auto realm:{WorldLocation::Forest,WorldLocation::Desert,WorldLocation::Volcano,WorldLocation::Swamp,WorldLocation::Ridge}){
  Game field;field.activateField(realm);
  for(const auto& e:field.enemies)for(const auto& chest:field.chests)if(chest.location==realm){
   check(distance(e.home,chest.pos)>=e.radius()+ChestRadius,"patrol anchors keep the whole body clear of treasure");
  }
  field.ridgeLight={true,true,true};
  for(auto& chest:field.chests)if(chest.location==realm){
   for(bool opened:{false,true}){
    chest.opened=opened;
    const V c=chest.pos;
    check(!field.enemyPositionClear(c,.4f)&&!field.clearEnemySegment(c-V{1.5f,0},c+V{1.5f,0},.4f),
          "closed and open chests block both AI placement and paths");
    int approaches=0;
    for(V dir:{V{1,0},V{-1,0},V{0,1},V{0,-1}}){
     Enemy e=field.makeEnemy(300,0,c+dir*1.6f);
     if(!field.enemyPositionClear(e.pos,e.radius())||!field.walkable(e.pos))continue;
     ++approaches;
     field.player=e.pos;
     field.move(dir*-3.2f);
     check(field.walkable(field.player)&&distance(field.player,c)>=ChestRadius+HeroBodyRadius&&
           distance(field.player,e.pos)<1.f,"a long movement cannot skip a chest or put the hero's feet inside");
     field.enemies={e};
     for(int frame=0;frame<8;++frame){
      field.moveEnemies(.05f,{dir*-3.f});
      check(distance(field.enemies[0].pos,c)>=ChestRadius+e.radius(),"ordinary enemy movement stops at the chest");
     }
    }
    check(approaches>0,"test reaches each actual chest");
   }
  }
  if(field.inDesert()){
   auto charger=field.makeEnemy(301,BoarType,DesertOasis-V{4,0});
   field.enemies.clear();
   check(field.chargeObstacleTime(charger,{8,0})<.15f,"charge stops at the near bank of the oasis");
   charger.pos=DesertFountains[0]-V{3,0};
   check(field.chargeObstacleTime(charger,{6,0})<.25f,"charge stops before the desert fountain");
  }
  if(field.inMarsh()){
   for(const auto& p:field.props)if(p.type==MarshFishingHut||p.type==MarshPropStart+5){
    const auto& supports=marsh_footprints::profiles[p.type-MarshPropStart];
    for(int i=0;i<supports.count;i++){
     const auto f=supports.feet[i];
     const float scale=p.type==MarshFishingHut?marsh::hutArtSize(p.size):p.size;
     const float u=(f.x-90)*scale/40,v=(f.y-208)*scale/20;
     const V foot=p.pos+V{u+v,v-u}*.5f;
     check(!field.walkable(foot)&&!field.enemyPositionClear(foot,.4f),"painted piles and net posts are solid at ground level");
     check(field.solidContact(foot,{.1f,0},.06f)==0,"offset marsh support also blocks projectiles");
    }
   }
   const V dir=normalized({1,-1});
   auto large=field.makeEnemy(302,7,marsh::MillSluice);
   large.pos=marsh::MillSluice+dir*(propRadius(MarshSluice)+large.radius()+.055f);
   check(field.enemyPositionClear(large.pos,large.radius()),"large creature can stand on the dry side of the sluice");
   field.enemies={large};
   for(int step=0;step<24;step++){
    field.moveEnemies(1.f/120,{dir*-3.2f});
    const V at=field.enemies.front().pos;
    check(!marsh::deep(at,large.radius())&&distance(at,marsh::MillSluice+V{.5f,-1.3f})>=large.radius()+.1f,
          "the sluice cannot displace an enemy into the pond or trap it inside a pier");
   }
  }
  if(field.inMarsh()||field.inRidge()){
   // A resting monster is pressed against a real bank / cliff by its neighbour.
   const V edge=field.inMarsh()?V{18,5.92786f}:V{105.6f,19};
   const V push=field.inMarsh()?V{0,1}:V{-1,0};
   auto a=field.makeEnemy(303,0,edge);
   auto b=field.makeEnemy(304,0,edge-push*(2*a.radius()+.003f));
   check(field.enemyPositionClear(a.pos,a.radius())&&field.enemyPositionClear(b.pos,b.radius()),"crowd starts on solid ground");
   field.enemies={a,b};
   for(int frame=0;frame<10;frame++){
    field.moveEnemies(.05f,{{},push*3});
    for(auto& e:field.enemies)check(field.enemyPositionClear(e.pos,e.radius(),0),"crowd cannot push a monster over an edge");
    check(distance(field.enemies[0].pos,field.enemies[1].pos)>=a.radius()+b.radius()-.001f,"neighbour yields at the edge");
   }
  }
 }
}
