#pragma once
void spellLearningSaveTests(){
 auto bytes=saves::readBytes("art/gameplay/eldrin-spells-20261109/legacy-v14.efs");auto migrated=saves::decode(bytes);
 check(migrated.game.selectedSpell==Spell::None&&migrated.game.learnedSpells==0,"authentic v14 save applies the requested purchase gate without free legacy spells");
 check(migrated.game.hp==87&&migrated.game.mana==71&&migrated.game.gold==1420&&migrated.game.bag[9].count==100&&migrated.game.sounds.back().cue==Cue::BowDraw,"v14 migration preserves resources, bag money and old cue IDs");
 check(migrated.game.fireballs.size()==1&&migrated.game.fireballs[0].spell==Spell::Fireball&&migrated.game.fireballs[0].age==0&&migrated.game.explosions[0].spell==Spell::Fireball,"legacy in-flight fire and impact receive their original element safely");
 saves::Archive header(true,bytes);std::string magic;int version;size_t size;uint64_t hash;header(magic,version,size,hash);
 saves::Snapshot original;saves::Archive payload(true,bytes.substr(header.at),14);payload(original);
 verifyAndAlignWorldExpansion(original,migrated);original.game.volcanoSceneryVersion=migrated.game.volcanoSceneryVersion;
 check(version==14&&saves::encode(original)==saves::encode(migrated),"v14 payload preserves every field outside world expansion and the spell purchase gate");roundtrip(migrated);
 for(unsigned mask=0;mask<8;mask++){
  saves::Snapshot s;s.game.learnedSpells=mask;
  for(auto spell:{Spell::Fireball,Spell::IceShard,Spell::LightningOrb})if(mask&spellBit(spell)){
   s.game.selectedSpell=spell;s.game.spellCooldownTotal=spellDefinition(spell).cooldown;s.game.spellCd=s.game.spellCooldownTotal*.63f;
   s.game.fireballs.push_back({s.game.player,{1,2},4,float(s.game.spellDamage(spell)),true,spell,.27f});s.game.explosions.push_back({s.game.player,spellDefinition(spell).impactLife*.5f,spell});
  }
  s.game.gold=487;s.game.bag[9]=item(Kind::Gold,0,37);roundtrip(s);auto restored=saves::decode(saves::encode(s));
  check(restored.game.learnedSpells==mask&&restored.game.goldBalance()==524,"all eight independent learned-spell masks and payment balance survive reload");
  for(size_t i=0;i<s.game.fireballs.size();i++)check(restored.game.fireballs[i].spell==s.game.fireballs[i].spell&&restored.game.fireballs[i].age==.27f&&restored.game.explosions[i].spell==s.game.explosions[i].spell,"projectile element and Synfig phase persist independently from selected magic");
 }
 saves::Snapshot active;auto& mage=active.game;mage.learnedSpells=AllSpells;
 for(auto spell:{Spell::StoneSkin,Spell::Fury,Spell::FireRain}){
  mage.mana=mage.maxMana();check(mage.chooseSpell(spell)&&mage.spell({2,0}),"cast before saving");
 }
 mage.advanceAdvancedMagic(.64f);roundtrip(active);
 auto loaded=saves::decode(saves::encode(active)).game;
 check(loaded.advancedCooldowns==mage.advancedCooldowns&&loaded.rain.waveDamage==mage.rain.waveDamage&&
       loaded.selectedSpell==Spell::FireRain&&loaded.rainAge()==mage.rainAge(),"rain phase and enchantments survive reloading");
 loaded.sounds.clear();loaded.advanceAdvancedMagic(.33f);
 check(loaded.sounds.empty(),"no repeated hit on loading mid-rain");
 loaded.advanceAdvancedMagic(.2f);check(!loaded.sounds.empty()&&loaded.sounds.front().cue==Cue::FireRainWave,"next wave resumes correctly");
 for(int hz:{50,100,200}){
  saves::Snapshot storm;auto& actor=storm.game;actor.enemies.clear();actor.learnedSpells=AllSpells;
  check(actor.chooseSpell(Spell::FireRain)&&actor.spell({1,0}),"start fixed-clock storm");
  int pulses=0;
  for(int tick=1;tick<=3*hz;tick++){
   const bool due=pulses<RainWaves&&tick==std::lround(hz*rainHitTime(pulses));
   if(due)storm=saves::decode(saves::encode(storm));
   actor.sounds.clear();actor.advanceAdvancedMagic(1.f/hz);
   const auto waves=std::count_if(actor.sounds.begin(),actor.sounds.end(),[](auto& s){return s.cue==Cue::FireRainWave;});
   check(waves==int(due),"reloading before each strike keeps the original frame and does not repeat it");
   if(due){++pulses;storm=saves::decode(saves::encode(storm));}
   check(bool(actor.rain.waveDamage)==(tick*4<11*hz),"rain ends on the last effect frame");
  }
  check(pulses==RainWaves,"all four pulses after repeated saves");
 }
 saves::Snapshot bad;bad.game.learnedSpells=AllSpells+1;rejects([&]{saves::encode(bad);},"unknown ownership bits are rejected");
 bad={};bad.game.advancedCooldowns[2]=25;rejects([&]{saves::encode(bad);},"reject active unowned Fury");
 bad={};bad.game.learnedSpells=AllSpells;bad.game.advancedCooldowns[1]=46;rejects([&]{saves::encode(bad);},"reject out-of-range cooldown");
 bad={};bad.game.fireballs.push_back({bad.game.player,{1,0},0,12,false,Spell::StoneSkin});rejects([&]{saves::encode(bad);},"reject buffs encoded as missiles");
 bad={};bad.game.selectedSpell=Spell::IceShard;rejects([&]{saves::encode(bad);},"unowned selection cannot be smuggled through a save");
 bad={};bad.game.fireballs.push_back({bad.game.player,{8,0},4,28,false,Spell(42)});rejects([&]{saves::encode(bad);},"invalid projectile elements are rejected");
}
