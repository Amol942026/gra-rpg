// Included in Game. The original three projectiles share their cast lock.
// Each advanced spell has its own clock, which keeps running when changing spells.
std::array<double,int(Spell::Count)-int(Spell::FireRain)> advancedCooldowns{};
struct RainCast {
 V center{};
 float waveDamage=0;
 bool critical=false;
} rain;

double spellRemaining(Spell spell)const{
 if(!validSpell(spell))return 0;
 return projectileSpell(spell)?spellCd:advancedCooldowns[int(spell)-int(Spell::FireRain)];
}
float cooldownFraction(Spell spell)const{
 const double left=spellRemaining(spell);
 if(left<=0)return 0;
 return float(left/(projectileSpell(spell)?spellCooldownTotal:spellDefinition(spell).cooldown));
}
double enchantmentTime(Spell spell)const{
 if(!selfSpell(spell))return 0;
 return std::max(0.,spellRemaining(spell)-(spellDefinition(spell).cooldown-EnchantmentDuration));
}
double rainAge()const{return spellDefinition(Spell::FireRain).cooldown-spellRemaining(Spell::FireRain);}
V rainTarget(V aim)const{
 const float range=spellDefinition(Spell::FireRain).range;
 return player+(length(aim)>range?normalized(aim)*range:aim);
}
void castAdvanced(Spell spell,V aim){
 if(spell<Spell::FireRain||spell>=Spell::Count)return;
 advancedCooldowns[int(spell)-int(Spell::FireRain)]=spellDefinition(spell).cooldown;
 if(spell==Spell::FireRain){
  // A fixed patch of ground. Creatures may leave it or step into later waves.
  if(length(aim)>.001f){facing=normalized(aim);animation.face(facing.x,facing.y);}
  rain={rainTarget(aim),float(spellDamage(spell))/RainWaves,rollCritical()};
  sound(Cue::FireballCast,player);
 }else{
  sound(spell==Spell::StoneSkin?Cue::LandStone:Cue::PowerAxe,player);
 }
}
void advanceAdvancedMagic(float dt){
 const double before=rainAge();
 for(auto& left:advancedCooldowns){
  left=std::max(0.,left-dt);
  if(left<.000005)left=0;
 }
 if(!rain.waveDamage)return;
 if(inTower()||dead()){rain={};return;}
 const double now=rainAge();
 for(int wave=0;wave<RainWaves;wave++){
  const double strike=rainHitTime(wave);
  if(before>=strike||now<strike)continue;
  sound(Cue::FireballImpact,rain.center);
  for(auto& enemy:enemies)
   if(enemy.alive&&distance(enemy.pos,rain.center)<=spellDefinition(Spell::FireRain).radius+enemy.radius())
    hit(enemy,rain.waveDamage,DamageType::Magic,rain.critical,enemy.pos-rain.center);
 }
 if(now>=RainEnd)rain={};
}
