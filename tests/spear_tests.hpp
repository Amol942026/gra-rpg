#pragma once

void spearTests(){
 static_assert(FirstSpear==129&&SpearCount==5);
 auto arena=[]{
  Game g=emptyArena();g.enemies.clear();g.props.clear();g.equipment[0]=item(Kind::Spear);return g;
 };
 auto enemy=[](Game& g,int id,V offset){
  V p=g.player+offset;
  g.enemies.push_back({id,2,p,p,150,150});g.enemies.back().windup=3;
 };
 auto advance=[](Game& g,int frames){for(int i=0;i<frames;i++)g.update(1.f/60,{},false);};
 auto cue=[](const Game& g,Cue sound){return std::count_if(g.sounds.begin(),g.sounds.end(),[&](auto e){return e.cue==sound;});};
 Game g=arena();enemy(g,1,{1.45f,0});enemy(g,2,{2.39f,0});enemy(g,3,{1.45f,1.2f});enemy(g,4,{-1.4f,0});
 check(g.attack({1,0})&&g.spearActive()&&!g.attack({1,0}),"spear starts one timed thrust and respects cooldown");
 check(cue(g,Cue::SpearThrust)==1&&cue(g,Cue::Swing)==0,"spear uses a dedicated thrust sound");
 advance(g,SpearImpactFrame-1);
 check(g.enemies[0].hp==150&&cue(g,Cue::SpearImpact)==0,"spear windup does not hit early");
 advance(g,1);
 check(g.enemies[0].hp<150&&g.enemies[1].hp==150&&g.enemies[2].hp==150&&g.enemies[3].hp==150,
       "thrust hits the first enemy in its narrow forward line");
 float hp=g.enemies[0].hp;advance(g,24);
 check(g.enemies[0].hp==hp&&cue(g,Cue::SpearImpact)==1&&!g.spearActive(),"recovery never repeats damage or the impact sound");
 g=arena();enemy(g,1,{1.6f,0});g.props.push_back({g.player+V{.8f,0},3,1});
 check(g.attack({1,0}),"spear begins even when a prop obstructs the strike");advance(g,13);
 check(g.enemies[0].hp==150&&cue(g,Cue::SpearImpact)==1,"solid prop stops the thrust and has its own contact event");
 g=arena();enemy(g,1,{1.75f,0});g.chests[0].location=g.location;g.chests[0].pos=g.player+V{.9f,0};
 check(g.attack({1,0}),"spear begins with a chest between the hero and enemy");advance(g,SpearImpactFrame);
 check(g.enemies[0].hp==150&&cue(g,Cue::SpearImpact)==1,"chest stops the thrust before an enemy behind it");
 g=arena();enemy(g,1,{1.45f,1.25f});
 check(g.attack({1,0}),"spear can miss a target off the aim line");advance(g,13);
 check(g.enemies[0].hp==150&&cue(g,Cue::SpearImpact)==0,"a miss plays air movement without an impact");
 g=arena();enemy(g,1,{1.65f,0});g.bag[10]=item(Kind::Sword);
 check(g.attack({1,0})&&g.transfer({Place::Bag,10},{Place::Equip,0}),"weapon change during spear windup succeeds");
 advance(g,15);check(g.enemies[0].hp==150&&!g.spearActive(),"unequipping cancels an uncommitted strike");
 g=arena();enemy(g,1,{1.65f,0});check(g.attack({1,0})&&g.startRoll({0,-1}),"rolling cancels the spear windup");
 advance(g,14);check(cue(g,Cue::SpearImpact)==0,"roll does not trigger a delayed hit");
 constexpr int sources[]={6,7,8,16,18},rarities[]={0,1,1,2,3};
 constexpr Cue thrusts[]={Cue::SpearThrust,Cue::BriarSpearThrust,Cue::OasisSpearThrust,Cue::BasaltSpearThrust,Cue::DawnSpearThrust};
 constexpr Cue impacts[]={Cue::SpearImpact,Cue::BriarSpearImpact,Cue::OasisSpearImpact,Cue::BasaltSpearImpact,Cue::DawnSpearImpact};
 for(int i=0;i<SpearCount;i++){
  Kind kind=Kind(FirstSpear+i);
  check(archetype(kind)==Kind::Spear&&gearSlot(kind)==0&&!stackable(kind)&&
        int(itemRarity(kind))==rarities[i]&&lootChance(sources[i],item(kind))>0,"each spear is a single weapon with its own documented source");
  g=arena();g.equipment[0]=item(kind);enemy(g,1,{1.65f,0});
  check(g.attack({1,0})&&cue(g,thrusts[i])==1,"the equipped spear selects its own thrust bank");
  advance(g,SpearImpactFrame);
  check(g.enemies[0].hp<150&&cue(g,impacts[i])==1,"the equipped spear selects its own impact bank on contact");

  constexpr V headings[]={{1,-1},{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1},{0,-1}};
  for(V aim:headings)for(int attack=0;attack<3;attack++){
   g=arena();g.equipment[0]=item(kind);
   const bool charged=attack==1;
   if(charged){
    check(g.beginMeleeHold(aim),"charged spear test starts from the actual button hold");
    advance(g,34);
    check(g.releaseMeleeHold(aim),"charged spear test commits on release");
   }else if(attack==2){
    g.skillRanks[int(Skill::Skewer)]=1;
    check(g.useMeleeSkill(Skill::Skewer,aim),"Skewer uses the equipped spear contact");
   }else check(g.attack(aim),"ordinary spear test starts from a tap");
   const int contact=charged?int(std::ceil(powerAttack(PowerStyle::Spear).contact*60)):SpearImpactFrame;
   advance(g,contact-1);
   auto projected=g;advance(projected,1);
   const auto ray=projected.spearContact(charged).ray;
   const auto axis=normalized(ray);
   const float target=length(ray)+enemyInfo(2).radius;
   for(float separation:{-.025f,.025f}){
    auto attempt=g;enemy(attempt,1,axis*(target+separation));
    advance(attempt,1);
    check((attempt.enemies[0].hp<150)==(separation<0),
          "each spear uses its blade tip boundary in all eight directions and three attacks");
   }
  }
 }
 g=arena();g.equipment[0]=item(Kind::Dagger);
 enemy(g,1,{1.5f,0});enemy(g,2,{1.5f,1});enemy(g,3,{-1.1f,0});
 check(g.attack({1,0})&&!g.spearActive(),"dagger starts its own thrust");
 advance(g,DaggerImpactFrame-1);
 check(g.enemies[0].hp==150,"dagger windup does not damage the target");
 advance(g,1);
 check(g.enemies[0].hp<150&&g.enemies[1].hp==150&&g.enemies[2].hp==150,
       "dagger thrust hits only the first enemy on the aim line");
 g=arena();g.equipment[0]=item(Kind::Axe);
 enemy(g,1,{1.55f,.4f});enemy(g,2,{1.5f,-.45f});
 check(g.attack({1,0})&&!g.spearActive(),"axe starts its own windup");
 advance(g,AxeImpactFrame-1);
 check(g.enemies[0].hp==150&&g.enemies[1].hp==150,"axe winds up before damage");
 advance(g,1);
 check(g.enemies[0].hp<150&&g.enemies[1].hp<150,"axe impact preserves its area hit");
}
