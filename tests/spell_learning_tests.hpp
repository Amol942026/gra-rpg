#pragma once
Game lessonTower(){Game g;g.bossDead=true;g.enterMageTower();g.dawnQuest=DawnQuest::AtTower;g.player=MagePosition;g.gold=10000;return g;}
void sharedSpellClockTests(){
 // A scarab rounding a palm splits the frame into several movement slices.
 // The player can recast as soon as the displayed 3.5 seconds have elapsed.
 Game field(12593);field.activateField(WorldLocation::Desert);
 const V from{98.32342529f,129.9754333f};
 field.player={95.35569763f,135.3197174f};
 field.enemies={field.makeEnemy(8035,CopperScarabType,from)};
 field.learnedSpells=AllSpells;field.selectedSpell=Spell::LightningOrb;
 check(field.crossingFireLane(field.enemies.front(),{})&&field.spell(field.player-from),"lightning orb cast during pursuit around cover");
 for(int hz:{20,60,148,196,236,288,360}){
  Game g=field;
  for(int n=1;n<7*hz/2;++n)g.update(1.f/hz,{},false);
  g.chooseSpell(Spell::Fireball);
  check(!g.spell({1,0})&&g.mana==65,"switching projectiles one frame early still respects the shared cooldown");
  g.update(1.f/hz,{},false);
  check(g.spell({1,0})&&g.mana==55,"first press at the shared cooldown boundary succeeds independently of combat substeps");
 }
}
void spellLearningTests(){
 sharedSpellClockTests();
 Game fresh;check(fresh.selectedSpell==Spell::None&&fresh.learnedSpells==0,"fresh expedition starts without purchased magic");
 for(auto spell:{Spell::Fireball,Spell::IceShard,Spell::LightningOrb}){
  check(!fresh.knowsSpell(spell)&&!fresh.chooseSpell(spell),"every spell requires a lesson, including the old fireball");
  fresh.selectedSpell=spell;auto mana=fresh.mana;check(!fresh.spell({1,0})&&fresh.mana==mana&&fresh.fireballs.empty(),"manually selecting an unlearned spell cannot bypass purchase");
 }
 for(auto invalid:{Spell::None,Spell::Fireball,Spell::Count})fresh.castAdvanced(invalid,{});
 check(!fresh.rain.waveDamage&&fresh.advancedCooldowns==decltype(fresh.advancedCooldowns){},"only advanced spell IDs can start their clocks");
 Game gate=lessonTower();gate.bossDead=false;auto balance=gate.goldBalance();
 check(gate.learnSpell(Spell::Fireball)==LearnSpellResult::Unavailable&&gate.goldBalance()==balance&&gate.learnedSpells==0,"Eldrin lessons stay locked until the first guardian dies");
 gate.bossDead=true;gate.towerFloor=1;check(gate.learnSpell(Spell::Fireball)==LearnSpellResult::Unavailable,"a different tower floor cannot buy a lesson");
 gate.towerFloor=0;gate.player={2,2};check(gate.learnSpell(Spell::Fireball)==LearnSpellResult::Unavailable,"learning requires speaking within Eldrin reach");
 gate.player=MagePosition;gate.gold=599;auto bag=gate.bag;check(gate.learnSpell(Spell::Fireball)==LearnSpellResult::NotEnoughGold&&gate.gold==599&&gate.bag[0].count==bag[0].count&&!gate.knowsSpell(Spell::Fireball),"insufficient payment preserves resources and ownership");
 gate.gold=580;gate.bag[8]=item(Kind::Gold,0,25);check(gate.learnSpell(Spell::Fireball)==LearnSpellResult::Success&&gate.goldBalance()==5&&gate.gold==0&&gate.bag[8].count==5,"a lesson atomically combines wallet and bag coins");
 auto rng=gate.rng,combatRng=gate.combatRng;balance=gate.goldBalance();
 check(gate.learnSpell(Spell::Fireball)==LearnSpellResult::AlreadyKnown&&gate.goldBalance()==balance&&gate.selectedSpell==Spell::Fireball&&gate.rng==rng&&gate.combatRng==combatRng,"duplicate lesson never charges twice or consumes combat randomness");
 check(gate.learnSpell(Spell::None)==LearnSpellResult::Invalid&&gate.goldBalance()==balance,"invalid lessons cannot charge money");
 Game all=lessonTower();for(auto spell:{Spell::Fireball,Spell::IceShard,Spell::LightningOrb})check(all.learnSpell(spell)==LearnSpellResult::Success,"all three elemental lessons can be bought independently");
 check(all.gold==4900&&all.learnedSpells==7,"expensive lessons charge exactly 600, 1500 and 3000 gold");
 check(all.spellDamage(Spell::Fireball)<all.spellDamage(Spell::IceShard)&&all.spellDamage(Spell::IceShard)<all.spellDamage(Spell::LightningOrb),"ice is stronger than fire and lightning is strongest");
 for(int i=1;i<3;i++)check(Spells[i].mana>Spells[i-1].mana&&Spells[i].cooldown>Spells[i-1].cooldown&&Spells[i].price>Spells[i-1].price,"spell power has strictly increasing mana, cooldown and price");
 for(auto spell:{Spell::Fireball,Spell::IceShard,Spell::LightningOrb})for(int fps:{30,60,120}){
  Game g=emptyArena();g.learnedSpells=7;g.chooseSpell(spell);const auto& definition=spellDefinition(spell);
  float mana=g.mana;check(g.spell({1,0})&&g.mana==mana-definition.mana&&g.fireballs.back().spell==spell&&g.spellCd==definition.cooldown,"cast snapshots its own element, exact mana and cooldown");
  auto shot=g.fireballs.front();g.chooseSpell(spell==Spell::Fireball?Spell::LightningOrb:Spell::Fireball);check(!g.spell({1,0})&&g.fireballs.size()==1,"changing selected magic cannot bypass the running cooldown");
  for(int n=0;n<fps/4;n++)g.updateFireballs(1.f/fps);
  check(g.fireballs.size()==1&&std::abs(g.fireballs.front().pos.x-(15+definition.speed*float(fps/4)/fps))<.003f&&g.fireballs.front().spell==spell,"each projectile moves at its own speed at 30, 60 and 120 Hz");
  g.enemies.push_back({710,0,{19,15},{19,15},1000,1000});
  for(int n=0;n<fps;n++)g.updateFireballs(1.f/fps);
  float expected=1000-shot.damage*(shot.critical?CriticalMultiplier:1.f);
  check(std::abs(g.enemies[0].hp-expected)<.01f&&g.fireballs.empty()&&!g.explosions.empty()&&g.explosions.back().spell==spell,"typed impact damages once and retains its own visual element after selection changes");
  g=emptyArena();g.learnedSpells=7;g.chooseSpell(spell);g.mana=definition.mana-1;
  check(!g.spell({1,0})&&g.fireballs.empty()&&g.mana==definition.mana-1&&g.spellCd==0,"each spell rejects insufficient mana without starting cooldown");
 }
 for(auto spell:{Spell::FireRain,Spell::StoneSkin,Spell::Fury}){
  Game lesson=lessonTower();auto def=spellDefinition(spell);
  lesson.gold=def.price-1;
  check(lesson.learnSpell(spell)==LearnSpellResult::NotEnoughGold&&!lesson.knowsSpell(spell),"advanced lessons require full payment");
  lesson.gold++;
  check(lesson.learnSpell(spell)==LearnSpellResult::Success&&lesson.gold==0&&lesson.selectedSpell==spell&&
        lesson.learnSpell(spell)==LearnSpellResult::AlreadyKnown&&!lesson.spell(),"one payment, auto-select, no combat in tower");
  Game g=emptyArena();g.selectedSpell=spell;
  check(!g.spell()&&!g.spellRemaining(spell),"unlearned advanced spell cannot be cast");
  g.learnedSpells=spellBit(spell);g.mana=def.mana-1;
  check(!g.spell()&&!g.spellRemaining(spell)&&g.mana==def.mana-1,"reject advanced spells without mana");
  g.mana++;check(g.spell()&&!g.mana&&g.spellRemaining(spell)==def.cooldown,"advanced spell spends exact mana");
 }
 for(int fps:{30,60,120}){
  Game g=emptyArena();g.learnedSpells=AllSpells;
  float armor=g.defense();int resist=g.magicDefense();
  check(g.chooseSpell(Spell::StoneSkin)&&g.spell()&&g.chooseSpell(Spell::Fury)&&g.spell()&&
        g.chooseSpell(Spell::Fireball)&&g.spell({1,0}),"two enchantments and a projectile use independent clocks");
  check(std::abs(g.defense()-armor*1.2f)<.001f&&g.magicDefense()==resist&&g.attackMultiplier()==1.2f,"buffs raise physical stats only");
  Enemy target{710,0,{18,15},{18,15},1000,1000};
  g.hit(target,50);g.hit(target,50,DamageType::Physical,false,{},HitSource::BowArrow);
  g.hit(target,50,DamageType::Magic);
  check(std::abs(target.hp-830)<.01f,"Fury adds exactly 20 percent to melee and arrows but not magic");
  check(g.combatImpacts.size()==3&&g.combatImpacts[0].fury&&g.combatImpacts[1].fury&&!g.combatImpacts[2].fury,
        "Fury shows claws for boosted hits only");
  g.attackSeconds=g.defenseSeconds=50;
  check(std::abs(g.defense()-armor*1.5f)<.001f&&std::abs(g.attackMultiplier()-1.5f)<.001f,"shrines stack additively");
  g.attackSeconds=g.defenseSeconds=0;g.chooseSpell(Spell::Fury);g.mana=100;
  for(int n=0;n<fps*15-1;n++)g.advanceAdvancedMagic(1.f/fps);
  check(g.defense()>armor&&g.attackMultiplier()>1&&!g.spell(),"enchantments last 15 seconds");
  g.advanceAdvancedMagic(1.f/fps);
  check(g.defense()==armor&&g.attackMultiplier()==1&&!g.spell(),"both buffs expire without clearing cooldown");
  g.hit(target,50);check(!g.combatImpacts.back().fury,"a normal hit after Fury has no claws");
  for(int n=0;n<fps*30-1;n++)g.advanceAdvancedMagic(1.f/fps);
  check(!g.spell()&&g.mana==100,"early recast does not consume mana");
  g.advanceAdvancedMagic(1.f/fps);
  check(g.spell()&&g.chooseSpell(Spell::StoneSkin)&&g.spell(),"ready to recast at 45 seconds");
 }
 {
  Game g=emptyArena();g.learnedSpells=AllSpells;
  for(int i=0;i<3;i++){V p{25.f,15.f+2.f*i};g.enemies.push_back({710+i,0,p,p,1000,1000});}
  check(g.chooseSpell(Spell::FireRain)&&g.spell({24,0})&&distance(g.rain.center,{25,15})<.001f,"ground aim clamps to range");
  const float wave=g.rain.waveDamage*(g.rain.critical?CriticalMultiplier:1.f);
  check(g.rain.waveDamage*RainWaves==2*g.spellDamage(Spell::LightningOrb),"rain has twice the total power of lightning");
  g.advanceAdvancedMagic(.49f);
  check(g.enemies[0].hp==1000,"no damage during rain telegraph");
  g.advanceAdvancedMagic(.02f);
  check(g.enemies[0].hp==1000-wave&&g.enemies[1].hp==1000-wave&&g.enemies[2].hp==1000,"first wave hits both enemies within radius");
  std::swap(g.enemies[1].pos,g.enemies[2].pos);g.player={11,12};g.chooseSpell(Spell::StoneSkin);
  g.advanceAdvancedMagic(2.5f);
  check(!g.rain.waveDamage&&g.enemies[0].hp==1000-4*wave&&g.enemies[1].hp==1000-wave&&g.enemies[2].hp==1000-3*wave,
        "four fixed ground pulses check enemies entering and leaving, even across a long step");
 }
 for(auto mode:{Difficulty::Easy,Difficulty::Normal,Difficulty::Hard}){
  Game hero(951,mode);
  const float armor=hero.defense(),magic=hero.incomingDamage(24,DamageType::Magic);
  hero.learnedSpells=spellBit(Spell::StoneSkin);hero.chooseSpell(Spell::StoneSkin);
  check(hero.spell(),"stone skin can be learned alone");
  hero.equipment[2]=item(Kind::Shield);
  const float expected=(armor+power(hero.equipment[2]))*1.2f;
  hero.enemyAbilityDamage(24,DamageType::Physical,hero.player,false,0,0);
  check(std::abs(100-hero.hp-(24-expected*.45f)*difficultyRules(mode).damagePercent*.01f)<.001f&&
        hero.incomingDamage(24,DamageType::Magic)==magic,"new armor counts towards mitigation without changing magical resistance");
 }
 {
  Game g=emptyArena();g.learnedSpells=AllSpells;g.chooseSpell(Spell::FireRain);
  g.enemies.push_back({711,CopperOwl,g.player,g.player,1000,1000});
  auto& owl=g.enemies.front();owl.owlFlight=ridge::Flight::Storm;owl.owlTarget=g.player;
  g.enemies.push_back({712,0,g.player,g.player,1,1000});
  g.xp=experienceForLevel(1)-1;
  check(g.enemies[0].highOwl()&&g.spell(),"rain cast at feet under a high owl");
  g.advanceAdvancedMagic(.51f);
  check(g.enemies[0].hp==1000&&!g.enemies[1].alive&&g.level==2&&g.allocationRequired,"rain awards kills and respects high flight immunity");
  const auto elapsed=g.rainAge();g.update(.05f,{},false);
  check(g.rainAge()==elapsed,"the level-up pause freezes the next wave");
 }
 for(Kind kind:{Kind::Axe,Kind::Spear,Kind::Dagger}){
  Game g=emptyArena();g.learnedSpells=AllSpells;g.chooseSpell(Spell::FireRain);
  g.equipment[0]=item(kind);g.xp=experienceForLevel(1)-1;
  const V distant=g.player+V{-7,0},close=g.player+V{1.1f,0};
  g.enemies.push_back({713,1,distant,distant,1,1000});
  g.enemies.push_back({714,1,close,close,1000,1000});
  const int impact=kind==Kind::Axe?AxeImpactFrame:kind==Kind::Dagger?DaggerImpactFrame:SpearImpactFrame;
  const int rainFrame=int(RainFirstHit*60);
  check(g.spell(distant-g.player),"rain targets a distant enemy before swinging at the nearer one");
  for(int n=0;n<rainFrame;n++){
   if(n==rainFrame-impact)check(g.attack({1,0}),"time the strike to coincide with the rain");
   check(g.enemies[1].hp==1000&&!g.allocationRequired,"neither contact happens early");
   g.update(1.f/60,{},false);
  }
  const float after=g.enemies[1].hp;
  check(g.allocationRequired&&!g.enemies[0].alive&&after<1000,"a level-up on the contact frame preserves the committed hit");
  Attributes attributes{};attributes[0]=g.attributePoints;
  SkillRanks skills{};skills[int(Skill::StrongCut)]=g.skillPoints;
  check(g.distribute(attributes)&&g.trainSkills(skills),"finish both level-up panels");
  g.update(1.f/60,{},false);
  check(g.enemies[1].hp==after,"resuming after the contact never repeats damage");
 }
 Game full=lessonTower();for(auto& item:full.bag)item=ember::item(Kind::Crystal,0,99);
 check(full.learnSpell(Spell::IceShard)==LearnSpellResult::Success&&full.knowsSpell(Spell::IceShard)&&full.bag[0].count==99,"knowledge can be learned with a full bag without discarding loot");
}
