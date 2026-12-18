#pragma once

// The same 50 ms of combat at multiple update rates. Use contacts on both
// sides of a single expiry, including two sources in one update.
void combatTimingTests(){
 Game base;
 base.enemies.clear();base.props.clear();base.forage.clear();base.ground.clear();base.shrines={};
 base.player={30,30};base.facing={1,0};base.equipment[2]=item(Kind::Shield);
 constexpr float early=.013f,expires=.032f,late=.042f;
 auto add=[](Game& g,int type,float x,float impact)->Enemy&{
  const V at=g.player+V{x,0};
  g.enemies.push_back({510+int(g.enemies.size()),type,at,at,300,300});
  auto& e=g.enemies.back();e.windup=impact;e.attack=1;e.abilityCd=2;return e;
 };
 auto near=[](float a,float b){return std::abs(a-b)<.001f;};
 for(int type:{FireImpType,AshWraithType,SandCobraType})for(bool close:{false,true}){
  auto g=enemyAbilityArena(type,close?(type==SandCobraType?1.1f:.65f):3.8f);
  auto& caster=g.enemies.front();
  if(type==SandCobraType){
   caster.abilityAge=caster.abilityProfile().windup-.01f;caster.abilityDirection={1,0};caster.abilityCd=4;
  }else{caster.windup=.01f;caster.attack=1;}
  const V input=close?V{}:V{0,1};
  auto split=g;g.update(.05f,input,false);split.update(.01f,input,false);split.update(.04f,input,false);
  if(close){
   check(g.hp<100&&near(g.hp,split.hp),"a newly launched shot can hit during the remainder of the same frame");
  }else if(type==SandCobraType){
   check(g.venomGlobs.size()==3&&split.venomGlobs.size()==3&&near(g.venomGlobs.front().remaining,6.76f)&&
         distance(g.venomGlobs.front().pos,split.venomGlobs.front().pos)<.001f,"venom travels for exactly the time since release");
  }else{
   check(g.cinders.size()==1&&split.cinders.size()==1&&near(g.cinders.front().remaining,6.7f)&&
         distance(g.cinders.front().velocity,split.cinders.front().velocity)<.001f,"fire uses the target at release and travels for the rest of the frame");
  }
 }
 auto enchant=[&](Game& g,Spell spell){
  g.advancedCooldowns[int(spell)-int(Spell::FireRain)]=spellDefinition(spell).cooldown-EnchantmentDuration+expires;
 };
 for(int steps:{1,2,3,6,10}){
  auto play=[steps](Game& g){for(int i=0;i<steps;i++)g.update(.05f/steps,{},false);};
  for(float at:{early,late}){
   const bool active=at<expires;
   for(int lock=0;lock<6;lock++){
    auto g=base;
    const auto& e=add(g,1,1.14f,at);
    const float unguarded=g.hp-g.incomingDamage(float(e.damage()),e.attackType());
    switch(lock){
    case 0:g.swing=expires;break;
    case 1:g.marshRootsRemaining=MarshRootsFade+expires;break;
    case 2:g.sandPrisonRemaining=expires;break;
    case 3:g.rollRemaining=expires;g.rollDirection={0,1};break;
    case 4:g.heroKnockdownRemaining=expires;break;
    case 5:g.meleeDuration=powerAttack(PowerStyle::Sword).duration;g.swing=expires*powerAttackRate(PowerStyle::Sword);break;
    }
    check(g.holdShield({1,0})&&!g.guarding(),"guard input waits for the current action to finish");
    play(g);
    check(g.guarding()&&near(g.hp,active?unguarded:100)&&g.equipment[2].shieldWear==int(!active),
          "the final part of a roll, attack, prison, roots or knockdown must not guard early");
   }
   for(int mask:{1,2,3}){
    auto g=base;
    g.attributes[int(Attribute::Defense)]=3;
    const auto& e=add(g,1,1.14f,at);
    const float normal=g.incomingDamage(float(e.damage()),e.attackType());
    if(mask&1)g.defenseSeconds=expires;
    if(mask&2)enchant(g,Spell::StoneSkin);
    const float reduced=g.incomingDamage(float(e.damage()),e.attackType());
    play(g);
    check(normal>reduced&&near(g.hp,100-(active?reduced:normal))&&g.defenseSeconds==0&&!g.enchantmentTime(Spell::StoneSkin),
          "armor gifts and stone skin expire at contact, including stacked bonuses");
    g=base;g.equipment[0]=item(Kind::Axe);
    auto& target=add(g,1,1.24f,.7f);
    if(mask&1)g.attackSeconds=expires;
    if(mask&2)enchant(g,Spell::Fury);
    const float factor=active?g.attackMultiplier():1;
    g.meleeDuration=AxeAttackDuration;g.swing=AxeAttackDuration-AxeImpactFrame/60.f+at;
    const float damage=damageAfterArmor(float(g.damage()),g.enemyDefense(target,DamageType::Physical));
    play(g);
    check(g.combatImpacts.size()==1&&g.combatImpacts[0].fury==bool(active&&(mask&2))&&
          near(300-target.hp,damage*factor*(g.combatImpacts[0].critical?CriticalMultiplier:1.f)),
          "axe impact and its flash use the same timed physical bonuses");
   }
   for(PowerStyle style:{PowerStyle::Axe,PowerStyle::Sword,PowerStyle::Dagger,PowerStyle::Spear}){
    auto g=base;const auto& power=powerAttack(style);
    g.equipment[0]=item(power.weapon);
    auto& target=add(g,1,1.20f,.7f);
    g.attackSeconds=expires;enchant(g,Spell::Fury);
    g.meleeDuration=power.duration;g.swing=power.duration-power.contact+at*powerAttackRate(style);
    const float damage=damageAfterArmor(g.damage()*power.multiplier,g.enemyDefense(target,DamageType::Physical));
    const float factor=active?g.attackMultiplier():1.f;
    play(g);
    check(g.combatImpacts.size()==1&&g.combatImpacts[0].fury==active&&
          near(300-target.hp,damage*factor*(g.combatImpacts[0].critical?CriticalMultiplier:1.f)),
          "charged melee hits sample both bonuses in real seconds, not authored animation seconds");
   }
  }
  {
   auto g=base;
   // Truncate the flight at its range before the step ends.
   const auto& target=add(g,1,1.8f,.7f);
   const V start=target.pos-V{target.radius()+.09f+12*early,0};
   g.arrows.push_back({start,{12,0},12*.017f,50});
   g.attackSeconds=expires;enchant(g,Spell::Fury);
   const float damage=damageAfterArmor(50,g.enemyDefense(target,DamageType::Physical))*g.attackMultiplier();
   play(g);
   check(g.arrows.empty()&&near(300-target.hp,damage)&&g.combatImpacts.size()==1&&g.combatImpacts[0].fury,
         "a short arrow flight uses its travel time rather than the whole frame for bonus expiry");
  }
  for(bool reversed:{false,true}){
   auto g=base;
   add(g,1,1.14f,late);add(g,2,-1.14f,early);
   auto broken=g;broken.equipment[2]={};
   const float expected=100-broken.incomingDamage(float(g.enemies[0].damage()),g.enemies[0].attackType());
   if(reversed)std::reverse(g.enemies.begin(),g.enemies.end());
   g.equipment[2].shieldWear=9;g.holdShield({1,0});play(g);
   check(g.equipment[2].empty()&&!g.guarding()&&near(g.hp,expected),
         "first contact takes the final block regardless of enemy order and next hit uses reduced armor");
   for(bool venom:{false,true}){
    g=base;const float arrowTime=reversed?early:late;
    const auto& attacker=add(g,1,1.14f,reversed?late:early);
    const V from=g.player-V{.42f+6*arrowTime,0};
    if(venom)g.venomGlobs.push_back({from,{6,0},3,42,99});
    else g.cinders.push_back({from,{6,0},3,42,99});
    const float loss=reversed?broken.incomingDamage(float(attacker.damage()),attacker.attackType()):broken.incomingDamage(42,DamageType::Magic);
    g.equipment[2].shieldWear=9;g.holdShield({1,0});play(g);
    check(g.equipment[2].empty()&&near(g.hp,100-loss)&&g.venomGlobs.empty()&&g.cinders.empty(),
          "melee, venom and fire compete for the last shield block in chronological order");
   }
  }
 }
}

// Preserve each side of a control change, including the result if a fatal
// return shot would otherwise erase a hit from earlier in the frame.
void combatOrderTests(){
 Game base;
 base.enemies.clear();base.props.clear();base.forage.clear();base.ground.clear();base.shrines={};
 base.player={30,30};base.facing={1,0};
 base.location=base.fieldLocation=WorldLocation::Desert;
 auto add=[](Game& g,int type,float x,float impact)->Enemy&{
  const V at=g.player+V{x,0};
  g.enemies.push_back({99+int(g.enemies.size()),type,at,at,300,300});
  auto& e=g.enemies.back();e.windup=impact;e.attack=1;e.abilityCd=2;return e;
 };
 for(int steps:{1,2,3,6,10}){
  auto play=[steps](Game& g,V direction=V{}){for(int i=0;i<steps;i++)g.update(.05f/steps,direction,false);};
  for(bool fire:{false,true}){
   auto g=base;g.sandPrisonRemaining=.032f;
   if(fire)g.cinders.push_back({g.player-V{.42f+.013f*7.5f,0},{7.5f,0},.0135f*7.5f,25,100});
   else g.venomGlobs.push_back({g.player-V{.42f+.013f*6,0},{6,0},.0135f*6,25,100});
   play(g,{1,0});
   check(g.hp==75&&g.player.x>30.06f,"movement after a hold cannot retroactively outrun a short-ranged bolt");
  }
  for(bool reverse:{false,true}){
   auto g=base;g.equipment[2]=item(Kind::Shield);g.swing=.0205f;g.holdShield({1,0});
   for(float angle:{-.28f,0.f,.28f})
    g.venomGlobs.push_back({g.player-V{.54f,0},rotateAbilityDirection({1,0},angle)*6.f,7,25,100});
   if(reverse)std::swap(g.venomGlobs[0],g.venomGlobs[1]);
   play(g);
   check(g.hp==75&&g.equipment[2].shieldWear==0&&g.venomGlobs.empty(),
         "only the first arrival from a venom fan counts, including the centre shot just before guard");
   for(bool guard:{false,true})for(float contact:{.013f,.032f,.042f}){
    g=base;
    if(guard){g.equipment[2]=item(Kind::Shield);g.holdShield({1,0});}
    else g.startRoll({0,1});
    add(g,DesertBossType,-3,.5f).sandPrisonCd=.032;
    add(g,1,1.14f,contact);
    if(reverse)std::reverse(g.enemies.begin(),g.enemies.end());
    play(g);
    const bool protectedHit=contact<=.032f;
    check((g.hp==100)==protectedHit&&g.sandTrapped()&&!g.rolling()&&
          (!guard||g.equipment[2].shieldWear==int(protectedHit))&&std::abs(g.player.y-(guard?30.f:30.224f))<.002f&&
          std::abs(g.sandPrisonRemaining-(SandPrisonDuration-.018f))<.0001f,
          "sand interrupts a roll or block only for later hits, independent of enemy order");
   }
  }
  for(bool bow:{false,true}){
   auto g=base;
   add(g,DesertBossType,-3,.5f).sandPrisonCd=.013;
   add(g,1,1.16f,.6f);
   if(bow){
    g.equipment[0]=item(Kind::Bow);
    check(g.beginBow({1,0})&&g.releaseBow(),"queue a real quick shot before the trap");
    g.bowDrawTime=BowMinDrawTime-.035f;
   }else{
    g.equipment[0]=item(Kind::Axe);
    g.meleeDuration=AxeAttackDuration;g.swing=AxeAttackDuration-AxeImpactFrame/60.f+.035f;
   }
   play(g);
   check(g.sandTrapped()&&!g.bowDrawing&&g.arrows.empty()&&g.ammoCount()==base.ammoCount()&&
         g.enemies[1].hp==300&&g.swing==0,"a trap cancels later axe and queued bow strikes without spending ammunition");
  }
  {
   auto g=base;g.location=g.fieldLocation=WorldLocation::Swamp;
   auto& keeper=add(g,BellKeeper,-3,0);
   keeper.keeperRootsCasting=true;keeper.keeperRootsTarget=g.player;keeper.keeperRootsCd=4;
   keeper.abilityAge=MarshRoots.windup-.018f;
   g.equipment[2]=item(Kind::Shield);g.holdShield({1,0});add(g,1,1.14f,.036f);
   play(g,{1,0});
   check(g.rootBound()&&g.hp<100&&g.equipment[2].shieldWear==0&&std::abs(g.player.x-30.0684f)<.001f&&
         distance(g.player,g.marshRootsAnchor)<.0001f,"roots anchor the moving hero and stop guard before a later blow");
  }
  const float reach=enemyInfo(1).attackReach+.35f;
  for(int mode=0;mode<3;mode++){
   auto g=base;
   if(mode==0){g.rollDirection={1,0};g.rollRemaining=.021f;}
   if(mode==1)g.sandPrisonRemaining=.032f;
   if(mode==2)g.heroKnockdownRemaining=.032f;
   add(g,1,reach+(mode==0?.05f:.01f),.015f);
   play(g,{mode==0?-1.f:1.f,0});
   check((g.hp<100)==(mode==0),"a reversal after a roll or walk after a hold cannot move an earlier contact");
  }
  for(bool early:{false,true})for(bool lethal:{false,true})for(int kind=0;kind<3;kind++){
   auto g=base;
   g.location=g.fieldLocation=WorldLocation::Forest;
   auto& target=add(g,1,1.20f,early?.013f:.041f);target.hp=1;g.hp=lethal?1:80;
   const float start=g.hp;
   if(kind==0){
    g.equipment[0]=item(Kind::Axe);g.meleeDuration=AxeAttackDuration;g.swing=AxeAttackDuration-AxeImpactFrame/60.f+.035f;
   }else if(kind==1)g.arrows.push_back({target.pos-V{target.radius()+.09f+.035f*12,0},{12,0},7,50});
   else g.fireballs.push_back({target.pos-V{target.radius()+.18f+.035f*8,0},{8,0},7,50,false,Spell::Fireball});
   play(g);
   check((g.hp<start)==early&&g.dead()==(lethal&&early)&&target.alive==(lethal&&early),
         "a lethal axe, arrow or fireball cannot undo an earlier enemy hit or go off after death");
  }
  for(bool fire:{false,true})for(bool early:{false,true}){
   auto g=base;
   if(fire)g.location=g.fieldLocation=WorldLocation::Volcano;
   auto& target=add(g,fire?FireImpType:SandCobraType,1.20f,.6f);target.hp=1;
   const float when=early?.013f:.043f;
   if(fire)g.cinders.push_back({g.player+V{.42f+7.5f*when,0},{-7.5f,0},7,23,target.id});
   else g.venomGlobs.push_back({g.player+V{.42f+6*when,0},{-6,0},7,23,target.id});
   g.arrows.push_back({target.pos-V{target.radius()+.09f+.035f*12,0},{12,0},7,50});
   play(g);
   check(!target.alive&&g.hp==(early?77:100)&&g.venomGlobs.empty()&&g.cinders.empty(),
         "killing a caster cancels only bolts that were still flying at death");
  }
  {
   auto g=base;g.location=g.fieldLocation=WorldLocation::Forest;
   add(g,1,1.14f,.011f);g.equipment[2]=item(Kind::Shield);g.equipment[2].shieldWear=9;
   g.holdShield({1,0});
   const V dest=g.player-V{.1f,0};
   g.boulders.push_back({dest-V{2,0},dest,dest-V{.18f,0},.182f,.2f,2,100,30,123});
   play(g);
   check(g.knockedBack()&&g.equipment[2].empty()&&std::abs(100-g.hp-g.incomingDamage(30,DamageType::Physical))<.001f,
         "a guardian boulder landing after the final block sees the loss of passive armor");
  }
 }
}

// Check both the approach and the retreat, then which side gets the hit
// first. A dead runner must stop exactly where the arrow or axe struck.
void combatChargeTests(){
 Game base;
 base.enemies.clear();base.props.clear();base.forage.clear();base.ground.clear();base.shrines={};
 base.level=60; // Avoid levelling during a fatal contact.
 for(int type:{BoarType,CinderhornType,SlateIbex,FrostLynx}){
  base.location=base.fieldLocation=enemyInfo(type).realm;
  base.player=base.inRidge()?ridge::Arrival:base.inVolcano()?VolcanoArrival:V{30,30};
  const auto& charge=chargeProfile(type);
  for(int steps:{1,3,6,10,50})for(int mode=0;mode<8;mode++){
   auto g=base;
   const bool retreat=mode==1||mode==3;
   const float heroContact=mode%2?.043f:.012f;
   const float start=mode<4?2.65f:enemyInfo(type).radius+HeroBodyRadius+charge.speed*heroContact;
   const V origin=g.player+V{start,0};
   g.enemies.push_back(g.makeEnemy(731,type,origin));
   auto& e=g.enemies.front();
   e.boarRush=charge.duration;e.boarDirection={retreat?1.f:-1.f,0};e.boarAim=g.player;e.boarChargeCd=charge.cooldown;
   const float gap=retreat?.30f:.66f;
   const float startHp=e.hp;
   if(mode<2)g.arrows.push_back({origin-V{e.radius()+.09f+gap,0},{12,0},.48f,25});
   else if(mode<4)g.fireballs.push_back({origin-V{e.radius()+.55f+gap,0},{12,0},.48f,25,false,Spell::IceShard});
   else{
    e.hp=1;g.facing={1,0};
    if(mode<6){
     g.equipment[0]=item(Kind::Axe);g.meleeDuration=AxeAttackDuration;
     g.swing=AxeAttackDuration-AxeImpactFrame/60.f+.035f;
    }else g.arrows.push_back({g.player,{12,0},7,45});
   }
   for(int i=0;i<steps;i++)g.update(.05f/steps,{},false);
   if(mode<4){
    check((e.hp<startHp)==!retreat,"a short ranged shot and a rushing body meet only when their paths coincide");
   }else{
    const float impact=mode<6?.035f:(start-e.radius()-.09f)/(12+charge.speed);
    const float travel=charge.speed*(type==BoarType?impact:std::min(heroContact,impact));
    check(!e.alive&&(g.hp<100)==(heroContact<impact),"only a charge reaching the hero before a fatal hit can hurt");
    check(distance(e.pos,origin-V{travel,0})<.001f,"stop a charge at the contact, including the final position of the body");
   }
  }
 }
}

// One target is about to die. Only the shot that actually reached it
// should be spent. A later one still has its range and a second target.
void overlappingAttacksTests(){
 enum class Attack { Arrow, Fire, Rain, Axe };
 Game base;
 base.enemies.clear();base.props.clear();base.forage.clear();base.ground.clear();base.shrines={};
 base.level=60;base.player={30,30};base.facing={1,0};base.learnedSpells=AllSpells;
 base.equipment[0]=item(Kind::Axe);
 for(int i=0;i<2;i++){
  auto e=base.makeEnemy(810+i,1,base.player+V{i?3.55f:1.48f,0});
  e.windup=.6f;e.attack=1;e.hp=e.maxHp=i?500:1;base.enemies.push_back(e);
 }
 for(int steps:{1,3,6,10,50})for(bool reverse:{false,true}){
  for(const auto& pair:{
   std::pair{Attack::Rain,Attack::Fire},std::pair{Attack::Rain,Attack::Arrow},
   std::pair{Attack::Fire,Attack::Arrow},std::pair{Attack::Axe,Attack::Fire},
   std::pair{Attack::Rain,Attack::Axe},std::pair{Attack::Fire,Attack::Fire}}){
   auto g=base;
   const auto& target=g.enemies.front();
   auto schedule=[&](Attack kind,float t,float amount){
    switch(kind){
    case Attack::Arrow:
     g.arrows.push_back({target.pos-V{target.radius()+.09f+12*t,0},{12,0},7,amount});
     break;
    case Attack::Fire:
     g.fireballs.push_back({target.pos-V{target.radius()+.18f+8*t,0},{8,0},7,amount,false,Spell::Fireball});
     break;
    case Attack::Rain:
     g.rain={target.pos,amount,false};
     g.advancedCooldowns[0]=spellDefinition(Spell::FireRain).cooldown-rainHitTime(0)+t;
     break;
    case Attack::Axe:
     g.meleeDuration=AxeAttackDuration;g.swing=AxeAttackDuration-AxeImpactFrame/60.f+t;
     break;
    }
   };
   const auto first=reverse?pair.second:pair.first,second=reverse?pair.first:pair.second;
   schedule(first,.013f,40);schedule(second,.037f,45);
   if(reverse&&g.fireballs.size()==2)std::reverse(g.fireballs.begin(),g.fireballs.end());
   for(int n=0;n<steps;n++)g.update(.05f/steps,{},false);
   const bool physical=first==Attack::Arrow||first==Attack::Axe;
   check(!target.alive&&g.kills==1&&!g.combatImpacts.empty()&&
         g.combatImpacts.front().type==(physical?DamageType::Physical:DamageType::Magic),
         "the first real contact gets the killing blow, including collisions during rain");
   const bool fire=second==Attack::Fire,arrow=second==Attack::Arrow;
   check(g.arrows.size()==size_t(arrow)&&g.fireballs.size()==size_t(fire)&&(!fire||g.fireballs[0].damage==45),
         "a missile arriving after a fatal hit continues past the body regardless of processing order");
   const float hp=g.enemies[1].hp;
   for(int n=0;n<6;n++)g.update(.05f,{},false);
   check((g.enemies[1].hp<hp)==(fire||arrow)&&g.arrows.empty()&&g.fireballs.empty(),
         "only a surviving projectile reaches the next target");
  }
 }
}
