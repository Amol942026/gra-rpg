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
// Float frame steps can leave a few microseconds on a full minute of a buff.
static double effectTimeLeft(double seconds){return seconds<.000005?0.:seconds;}
double enchantmentTime(Spell spell)const{
 if(!selfSpell(spell))return 0;
 return effectTimeLeft(spellRemaining(spell)-(spellDefinition(spell).cooldown-EnchantmentDuration));
}
double rainAge()const{return spellDefinition(Spell::FireRain).cooldown-spellRemaining(Spell::FireRain);}
double nextRainHit()const{
 if(rain.waveDamage>0)for(int wave=0;wave<RainWaves;wave++){
  const double due=advancedCooldowns.front()-(spellDefinition(Spell::FireRain).cooldown-rainHitTime(wave));
  if(due>0)return due;
 }
 return RainEnd;
}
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
  sound(Cue::FireRainCast,player);
 }else{
  sound(spell==Spell::StoneSkin?Cue::StoneSkinCast:Cue::FuryCast,player);
 }
}
void damageSpellArea(Spell spell,V center,float amount,bool critical,Cue contact,ImpactTime when={},
                     const Enemy* struck=nullptr){
 // One accent per burst, panned towards the nearest creature that actually lost HP.
 const float radius=spellDefinition(spell).radius;
 float nearest=-1;
 V target{};
 for(auto& enemy:enemies){
  if(!enemy.alive)continue;
  const V position=targetAt(enemy,when);
  const float d=distance(position,center);
  if(d>radius+enemy.radius()+ImpactEdge)continue;
  // A burst spreads out from its impact. Rain strikes from overhead and
  // can still reach the ground on the far side of the same obstacle.
  if(projectileSpell(spell)&&solidContact(center,position-center,0.f)<=1)continue;
  const float before=enemy.hp;
  // Only the creature actually struck saw the projectile approach.
  // Splash damage and rain do not reveal a caster behind cover.
  hit(enemy,amount,DamageType::Magic,critical,position-center,HitSource::Ordinary,Kind::None,when,
      &enemy==struck?&center:nullptr);
  if(enemy.hp<before&&(nearest<0||d<nearest)){nearest=d;target=position;}
 }
 if(nearest>=0)sound(contact,target);
}
void advanceAdvancedMagic(float dt,const CombatStep* combat=nullptr){
 auto& rainLeft=advancedCooldowns.front();
 const double before=rainLeft;
 for(auto& left:advancedCooldowns)left=effectTimeLeft(left-dt);
 if(!rain.waveDamage)return;
 if(inTower()||dead()){rain={};return;}
 if(dt<=0)return;
 for(int wave=0;wave<RainWaves;wave++){
  // Snap a near-zero remainder to the actual countdown mark. The strict
  // old-side comparison also preserves a pending pulse in older saves.
  const double mark=spellDefinition(Spell::FireRain).cooldown-rainHitTime(wave);
  if(before<=mark||effectTimeLeft(rainLeft-mark)>0)continue;
  rainLeft=std::min(rainLeft,mark);
  sound(Cue::FireRainWave,rain.center);
  damageSpellArea(Spell::FireRain,rain.center,rain.waveDamage,rain.critical,Cue::FireRainHit,
                  {combat,std::clamp(float(before-mark),0.f,dt)});
 }
 if(!effectTimeLeft(RainEnd-rainAge()))rain={};
}
