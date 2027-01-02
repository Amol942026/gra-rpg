// Included inside Game; native third-field state and local combat.
FieldState& storedField(WorldLocation realm){return realm==WorldLocation::Ridge?ridgeState:realm==WorldLocation::Swamp?marshState:realm==WorldLocation::Volcano?volcanoState:realm==WorldLocation::Desert?desertState:forestState;}
static bool retiredVolcanoBridgeProp(const Prop& p){
 // These two silhouettes covered the deck of the first crossing.
 return (p.type==17&&distance(p.pos,{30.58011f,50.88041f})<.02f)||
        (p.type==14&&distance(p.pos,{21.01995f,46.48085f})<.02f);
}
static bool volcanoPropCoversBridge(const Prop& prop){
 if(prop.type<14||prop.type>17)return false;
 // Bounds of visible pixels across the eight painted variants, in world
 // sprite pixels relative to the ground anchor. The vent includes its steam.
 struct Bounds {float halfWidth,top,bottom;};
 static constexpr Bounds bounds[]={{60,-153,17},{57,-165,14},{57,-147,18},{57,-171,13}};
 const auto shape=bounds[prop.type-14];
 const float rise=terrain_height::pixels(WorldLocation::Volcano,prop.pos);
 const float span=VolcanoBridgeHalfSpan,depth=VolcanoBridgeHalfDepth;
 for(size_t i=0;i<VolcanoBridges.size();i++){
  float y=VolcanoBridges[i].y;
  V delta=prop.pos-V{lavaCenter(VolcanoBridgeRivers[i],y),y};
  float u=(delta.x-delta.y)*40,v=(delta.x+delta.y)*20-rise;
  float left=u-shape.halfWidth*prop.size,right=u+shape.halfWidth*prop.size;
  float top=v+shape.top*prop.size,bottom=v+shape.bottom*prop.size;
  if(left>(span+depth)*40||right<-(span+depth)*40||top>(span+depth)*20||bottom<-(span+depth)*20)continue;
  if(left/80+top/40>span||right/80+bottom/40<-span||-right/80+top/40>depth||-left/80+bottom/40<-depth)continue;
  return true;
 }
 return false;
}
void appendVolcanoScenery(std::vector<Prop>& result,const std::vector<Enemy>& inhabitants,bool extension,bool protectPlayer=false)const{
 // Deterministic gap placement. The legacy pass keeps its original candidate
 // space and road layout; the new pass continues the same spacing beyond it.
 struct Candidate{Prop prop;float gap=10000;};std::vector<Candidate> candidates;candidates.reserve(8192);
 const int extent=extension?MapSize:PreviousMapSize;
 const size_t roadCount=extension?VolcanoRoads.size():9;
 for(int n=0;n<8192;n++){
   unsigned h=hash(n+941+(extension?14219:0),271);
   V p{3.5f+float(h&65535)/65535.f*(extent-7),3.5f+float(h>>16)/65535.f*(extent-7)};
   if(extension&&p.x<PreviousMapSize-.5f&&p.y<PreviousMapSize-.5f)continue;
   int roll=hash(n,734)%100,type;
   if(p.x<24)type=roll<53?15:roll<87?14:16;
   else if(p.x>51)type=roll<53?17:roll<83?14:16;
   else type=roll<38?14:roll<70?16:17;
   const float radius=propRadius(type);
   if(caldera_rifts::blocked(p,radius+.32f)||volcanoLava(p,radius+.8f)||nearVolcanoFountain(p,3)||nearTreasure(p,WorldLocation::Volcano)||distance(p,VolcanoArrival)<6||distance(p,VolcanoPortal)<4||distance(p,VolcanoBossHome)<8||nearFieldSite(WorldLocation::Volcano,p,2.4f))continue;
   const Prop prop{p,type,.74f+float(hash(n,519)%25)*.01f};
   if(extension&&volcanoPropCoversBridge(prop))continue;
   bool clear=true;
   for(size_t road=0;road<roadCount&&clear;road++)for(int i=1;i<6;i++)
    if(desertSegmentDistance(p,VolcanoRoads[road][i-1],VolcanoRoads[road][i])<1.7f+radius)clear=false;
   if(!clear)continue;
   for(const auto& e:inhabitants)if(distance(p,e.home)<e.radius()+2.5f||distance(p,e.pos)<e.radius()+1.2f){clear=false;break;}
   if(protectPlayer&&distance(p,player)<radius+1.2f)clear=false;
   for(const auto& drop:ground)if(drop.location==WorldLocation::Volcano&&distance(p,drop.pos)<radius+1.2f)clear=false;
   if(!clear)continue;
   float gap=10000;
   for(const auto& old:result)gap=std::min(gap,distance(old.pos,p));
   candidates.push_back({prop,gap});
 }
 for(int placed=0;placed<208;placed++){
  int best=-1;float gap=4.4f;
  for(int i=0;i<int(candidates.size());i++)if(candidates[i].gap>gap){gap=candidates[i].gap;best=i;}
  if(best<0)break;
  Prop chosen=candidates[best].prop;result.push_back(chosen);
  for(auto& candidate:candidates)candidate.gap=std::min(candidate.gap,distance(candidate.prop.pos,chosen.pos));
 }
}
static void clearVolcanoBridgeProps(std::vector<Prop>& scenery){
 scenery.erase(std::remove_if(scenery.begin(),scenery.end(),[](const Prop& prop){
  return retiredVolcanoBridgeProp(prop)||volcanoPropCoversBridge(prop);
 }),scenery.end());
}
void upgradeVolcanoScenery(std::vector<Prop>& scenery,const std::vector<Enemy>& inhabitants,bool retain,bool protectPlayer){
 if(!retain){
  scenery.clear();
  appendVolcanoScenery(scenery,inhabitants,false,protectPlayer);
  scenery.push_back({VolcanoPortal,13,1});
 }
 clearVolcanoBridgeProps(scenery);
 appendVolcanoScenery(scenery,inhabitants,true,protectPlayer);
}
void addVolcanoLandmarks(std::vector<Prop>& scenery,const std::vector<Enemy>& inhabitants,bool protectPlayer)const{
 if(std::any_of(scenery.begin(),scenery.end(),[](const Prop& prop){return volcanoLandmark(prop.type);}))return;
 // Places of interest are spread across the four corners and old mining routes.
 struct Placement{V around;int design;};
 static constexpr Placement placements[]={
  {{17,29},0},{{55,69},0},{{91,89},0},{{130,121},0},
  {{14,49},1},{{34,94},1},{{85,114},1},{{132,28},1},
  {{14,102},2},{{40,19},2},{{81,132},2},{{132,100},2},
  {{14,63},3},{{40,76},3},{{93,54},3},{{115,67},3}
 };
 const auto clear=[&](V p,float radius){
  if(p.x<4||p.y<4||p.x>MapWalkMax-3||p.y>MapWalkMax-3||
     distance(p,VolcanoArrival)<4||distance(p,VolcanoPortal)<3.4f||distance(p,VolcanoBossHome)<9||
     nearFieldSite(WorldLocation::Volcano,p,2.75f)||nearTreasure(p,WorldLocation::Volcano,3.6f)||
     caldera_rifts::blocked(p,radius+.6f)||volcanoLava(p,radius+1.4f)||nearVolcanoFountain(p,3.4f)||volcano_roads::distanceTo(p)<2.55f+radius||
     (protectPlayer&&distance(p,player)<radius+1.4f))return false;
  for(size_t i=0;i<VolcanoBridges.size();i++){
   const float y=VolcanoBridges[i].y;
   if(distance(p,{lavaCenter(VolcanoBridgeRivers[i],y),y})<8.6f)return false;
  }
  for(const auto& prop:scenery){
   const float gap=volcanoLandmark(prop.type)?5.5f:radius+propRadius(prop.type)+1.05f;
   if(distance(p,prop.pos)<gap)return false;
  }
  for(const auto& enemy:inhabitants){
   const float gap=radius+enemy.radius()+1.f;
   if(distance(p,enemy.home)<gap||distance(p,enemy.pos)<gap)return false;
  }
  for(const auto& drop:ground)if(drop.location==WorldLocation::Volcano&&distance(p,drop.pos)<radius+1.4f)return false;
  return true;
 };
 for(size_t i=0;i<std::size(placements);i++){
  const auto& plan=placements[i];
  const int type=VolcanoLandmarkStart+plan.design;
  const float phase=float(hash(int(i),812)%360)*AnimationPi/180;
  for(int attempt=0;attempt<=96;attempt++){
   const float reach=1.25f*((attempt+11)/12),angle=phase+attempt*(2*AnimationPi/12);
   const V p=plan.around+V{std::cos(angle),std::sin(angle)}*reach;
   if(!clear(p,propRadius(type)))continue;
   scenery.push_back({p,type,.91f+float(hash(int(i),512)%15)*.01f});
   break;
  }
 }
}
void refreshVolcanoScenery(){
 if(!volcanoCreated||volcanoSceneryVersion>=VolcanoSceneryRevision)return;
 const bool active=fieldLocation==WorldLocation::Volcano;
 auto& scenery=active?props:volcanoState.props;
 // Move an idle guardian with his arena, never a body or an active attack.
 auto& locals=active?enemies:volcanoState.enemies;
 for(auto& e:locals)if(e.id==VolcanoBossId&&e.type==VolcanoBossType&&distance(e.home,{60,15})<.01f){
  if(e.alive&&e.behavior!=EnemyBehavior::Chase&&e.windup<=0&&e.strike<=0&&e.eruptionWindup<=0&&
     distance(e.pos,e.home)<.1f&&(!inVolcano()||distance(player,VolcanoBossHome)>e.radius()+HeroBodyRadius)&&
     std::none_of(locals.begin(),locals.end(),[&](const Enemy& other){
      return other.alive&&other.id!=e.id&&distance(other.pos,VolcanoBossHome)<other.radius()+e.radius();
     }))e.pos=VolcanoBossHome;
  e.home=VolcanoBossHome;
 }
 scenery.erase(std::remove_if(scenery.begin(),scenery.end(),[](const Prop& p){
  return p.type>=14&&p.type<=17&&distance(p.pos,VolcanoBossHome)<VolcanoSealRadius+propRadius(p.type)+.45f;
 }),scenery.end());
 if(volcanoSceneryVersion<6)upgradeVolcanoScenery(scenery,active?enemies:volcanoState.enemies,volcanoSceneryVersion>=5,inVolcano());
 else clearVolcanoBridgeProps(scenery);
 addVolcanoLandmarks(scenery,active?enemies:volcanoState.enemies,inVolcano());
 volcanoSceneryVersion=VolcanoSceneryRevision;
}
void buildVolcano(){
 enemies.clear();props.clear();forage.clear();
 for(size_t i=0;i<VolcanoSpawns.size();i++){
  auto spawn=VolcanoSpawns[i];float radius=enemyInfo(spawn.type).radius;
  while(volcanoLava(spawn.pos,radius+.15f))spawn.pos.x-=.25f;
  enemies.push_back(makeEnemy(2000+int(i)+(i>=99),spawn.type,spawn.pos));enemies.back().patrolWait=.6f+(hash(int(i),301)%1200)*.001f;
 }
 enemies.push_back(makeEnemy(VolcanoBossId,VolcanoBossType,VolcanoBossHome));
 upgradeVolcanoScenery(props,enemies,false,false);
 const size_t guardianIndex=enemies.size()-1;
 addRegionalEnemies(WorldLocation::Volcano,enemies,props,forage);
 std::rotate(enemies.begin()+guardianIndex,enemies.begin()+guardianIndex+1,enemies.end());
 volcanoCreated=true;volcanoSceneryVersion=VolcanoSceneryRevision;
 addRealmDecorations(WorldLocation::Volcano);
 addVolcanoLandmarks(props,enemies,false);
}
bool canTravelVolcano()const{return mageReachable()&&desertBossDead;}
void resetFieldArrival(V arrival){
 // A pursuer can still occupy the arrival point when the field resumes.
 // Leave the encounter intact and land on the same side of walls and banks.
 player=arrival;travelRemainder={};
 const bool open=walkable(arrival);
 repairFooting(player,[&](V at){
  for(const auto& e:enemies)if(e.alive&&!e.owlOverhead()&&
       distance(at,e.pos)<HeroBodyRadius+e.radius()+.025f)return false;
  return walkable(at)&&(!open||distance(at,arrival)<.001f||clearEnemySegment(arrival,at,HeroBodyRadius));
 });
 facing={1,0};animation={};animation.face(1,0);cancelBow();closeCorpse();openedChest=-1;
 rollRemaining=rollCd=swing=attackCd=spellCd=hurt=stepDistance=0;
 arrows.clear();fireballs.clear();explosions.clear();effects.clear();combatImpacts.clear();pierceFlashes.clear();healingPulse=0;cinders.clear();fissures.clear();
}
bool travelToVolcano(){
 if(!canTravelVolcano())return false;activateField(WorldLocation::Volcano);resetFieldArrival(VolcanoArrival);
 say(volcanoBossDead?"Kaldera Popiołu. Brama Eldrina prowadzi do wieży.":"Kaldera Popiołu. Za rzekami lawy, przy Tronie Serca Kaldery, czeka Varkhor.");sound(Cue::TeleportArrival,player);return true;
}
bool useVolcanoPortal(){
 if(!inVolcano()||!canUseFieldObject())return false;
 if(!portalReachable(VolcanoPortal)){say("Podejdź do Bramy Eldrina (E / PPM).");return false;}
 enterMageTower();sound(Cue::TeleportArrival,player);dawnQuest=DawnQuest::AtTower;say("Eldrin może ponownie otworzyć drogę do Kaldery Popiołu.");return true;
}
static bool volcanoRanged(int type){return type==14||type==15;}
static void advanceVolcanoAnimation(Enemy& e,V movement,float dt,bool faceMovement){
 const float phase=e.animation.phase;
 const float previousAngle=e.animation.facingAngle;
 const bool plantedTurn=(e.type==SlagCrawlerType||e.type==FireImpType)&&e.animation.facingInitialized;
 const float maxTurnRate=smoothEnemyTurn(e.type)?7.f:0.f;
 e.animation.advance(movement.x,movement.y,dt,false,faceMovement,true,maxTurnRate,
                     e.type==VolcanoBossType?TurnPlane::Ground:TurnPlane::Screen);
 if(plantedTurn){
  const float arc=std::abs(std::remainder(e.animation.facingAngle-previousAngle,2*AnimationPi));
  e.animation.pivotPhase=std::fmod(e.animation.pivotPhase+arc*(1.9f/AnimationPi),1.f);
 }
 const float screenX=(movement.x-movement.y)*40,screenY=(movement.x+movement.y)*20;
 // Contact curves use ground distances, independent of camera foreshortening.
 const float strideY=(e.type==EmberDrakeType||e.type==VolcanoBossType)?screenY/ActorGroundSquash:screenY;
 e.animation.phase=std::fmod(phase+std::hypot(screenX,strideY)/VolcanoStrides[e.type-VolcanoFirstType],1.f);
}
void cancelVolcanoAttacks(){
 cinders.clear();fissures.clear();for(auto& e:enemies){if(e.eruptionWindup>0)e.eruptionCd=std::max(e.eruptionCd,VarkhorFirstDelay);e.eruptionWindup=0;}
}
bool prepareEruption(Enemy& e,float dt,bool visible,bool* queued=nullptr){
 if(e.type!=VolcanoBossType||(!inVolcano()&&!testSummon(e.id)))return false;
 if(visible||e.eruptionWindup>0)tickActionTimer(e.eruptionCd,dt);
 if(e.eruptionWindup>0){
  e.animation.face(player.x-e.pos.x,player.y-e.pos.y);
  // The central fissure and the caster count the same interval in
  // opposite directions. A rounding tail must not hold his next stride.
  e.eruptionWindup-=dt;
  if(e.eruptionWindup<=ContactEpsilon)e.eruptionWindup=0;
  return true;
 }
 if(dt>0&&visible&&e.eruptionCd<=.00001f&&e.windup<=0&&e.attack<=0&&fissures.size()<=9){
  if(queued)*queued=true;
  else startEruption(e);
  return true;
 }
 return false;
}
void startEruption(Enemy& e){
  constexpr float flankDelay=VarkhorFirstFissure+.23f;
  // Even a late dodge on a flank can recover before the next fist lands.
  const float grace=difficulty==Difficulty::Easy?.36f:difficulty==Difficulty::Hard?.06f:.20f;
  e.attack=flankDelay+RollCooldown+grace-meleeWindup(e.type);
  e.eruptionCd=6.f;e.eruptionWindup=VarkhorFirstFissure;e.eruptions++;sound(Cue::VarkhorEruption,e.pos);
  V side=normalized(V{player.y-e.pos.y,e.pos.x-player.x});
  if(length(side)<.5f)side={1,0};
  // A roll from the centre used to end inside the next plume. Rotate the
  // flanks around cover while keeping the entire landing circle safe.
  constexpr float gap=RollDuration*RollSpeed+VarkhorFissureReach+.15f;
  // At range, follow the chord of a circle around the caster. A straight
  // tangent used to leave both warnings outside a moving archer's path.
  // Keep the original radius, centre, warning time and safe roll landing.
  const float range=distance(e.pos,player);
  const float ranged=std::clamp((range-2.6f)*.8f,0.f,1.f);
  const float inward=ranged*std::min(.5f,gap/std::max(2*range,1.f));
  const V flank=side*std::sqrt(1-inward*inward);
  const V toward=V{side.y,-side.x}*inward;
  V left=player;
  for(int n=-1;n<=1;n++){
   V target=player;
   if(n){
    bool placed=false;
    for(float radius:{gap,gap+.65f}){
     for(int k:{0,1,-1,2,-2,3,-3,4,-4,5,-5,6,-6}){
      const V candidate=player+rotateAbilityDirection(flank*n+toward,k*AnimationPi/12.f)*radius;
      if(distance(candidate,left)<gap-.001f||!walkable(candidate)||!clearEnemySegment(player,candidate,0))continue;
      target=candidate;placed=true;break;
     }
     if(placed)break;
    }
    if(!placed)continue;
    if(n<0)left=target;
   }
   fissures.push_back({target,0,n?flankDelay:VarkhorFirstFissure,e.damage()*1.15f,e.id,false});
  }
}
void setCinderLaunch(CinderBolt& b,const Enemy& owner,V aim){
 if(owner.type!=FireImpType&&owner.type!=AshWraithType)return;
 const float angle=int(owner.animation.direction)*AnimationPi/4;
 if(owner.type==FireImpType)b.aimRange=std::clamp(distance(aim,owner.pos),.01f,7.f);
 b.castFacing=owner.animation.facingInitialized?owner.animation.facingAngle:std::atan2(.5f*std::sin(angle),std::cos(angle));
}
void launchCinder(const Enemy& e,V velocity={}){
 if(cinders.size()>=MaxHostileShots)return;
 // Crossing the caster during its windup can put both centres at the same
 // point. Keep the shot live and let the normal contact/roll rules resolve it.
 V aim=player-e.pos;
 const float range=length(aim);
 if(range>0){
  if(range>2.f){
   const V guided=leadAlongArc(aim,velocity,0.59f*(range/CinderSpeed)*ridge::stairBlend(2.f,3.8f,range),0.36f);
   if((guided.x!=aim.x||guided.y!=aim.y)&&clearIncomingRay(e.pos,e.pos+guided,CinderSpeed,CinderRadius))aim=guided;
  }
  aim=aim*(1/range);
 }
 else{
  const auto forward=actorFacing(e.animation.facingInitialized?e.animation.facingAngle:int(e.animation.direction)*AnimationPi/4);
  aim=normalized(V{forward.x+forward.y,forward.y-forward.x});
 }
 CinderBolt bolt{e.pos,aim*CinderSpeed,HostileFlight,float(e.damage()),e.id};
 setCinderLaunch(bolt,e,player);
 cinders.push_back(bolt);sound(enemyAttackCue(e.type),e.pos);
}
void updateVolcanoAttacks(float dt,V heroBefore,bool wasRolling,float rollAge,CombatStep* combat=nullptr){
 if((cinders.empty()&&fissures.empty())||dt<=0)return;
 for(size_t i=0;i<cinders.size();){
  auto& b=cinders[i];
  const auto [step,speed,obstacle,contact,heroTravel]=incomingFlight(b,heroBefore,dt,CinderRadius,combat);
  const bool hit=contact<=1&&contact<=obstacle;
  const float fraction=std::min({1.f,contact,obstacle});
  b.flight.advanceTime(b.pos,b.remaining,b.velocity,speed,step*fraction);
  const bool dodged=hit&&wasRolling&&rollProtects(rollAge+step*contact);
  if(hit){
   const V at=heroBefore+heroTravel*contact;
   if(dodged){sound(Cue::Dodge,at);effects.push_back({at,"UNIK",.65f,3});}
   else enemyContact(combat,{step*contact,b.damage,at,.22f,b.velocity,DamageType::Magic,DamageSource::Monster});
  }
  if((hit||obstacle<=1)&&!dodged){
   const auto* owner=findEnemy(b.owner);
   if(owner&&owner->type==FireImpType){
    if(b.aimRange<=0)setCinderLaunch(b,*owner,player);
    explosions.push_back({b.pos,spellDefinition(Spell::Fireball).impactLife,Spell::Fireball,b.handWeight(),b.castFacing});
    sound(Cue::ImpBurst,b.pos);
   }else if(owner&&owner->type==AshWraithType){
    // Use the last orb position, including the remaining release animation.
    const float weight=std::clamp(1.f-b.flown()/2.8f,0.f,1.f);
    explosions.push_back({b.pos,spellDefinition(Spell::Fireball).impactLife,Spell::Fireball,weight,b.castFacing,true});
    sound(Cue::WraithBurst,b.pos);
   }
  }
  if(hit||obstacle<=1||step<dt||b.remaining<=.00001f||b.pos.x<MapWalkMin||b.pos.y<MapWalkMin||b.pos.x>MapWalkMax||b.pos.y>MapWalkMax)
   cinders.erase(cinders.begin()+i);
  else ++i;
 }
 for(auto& f:fissures){
  float before=f.age;f.age+=dt;
  if(!f.struck&&f.age+ContactEpsilon>=f.delay){
   // A contact within rounding tolerance is already visible and spent.
   // Keep its saved clock on the same side of the impact as its flag.
   f.age=std::max(f.age,f.delay);
   f.struck=true;float t=std::clamp((f.delay-before)/dt,0.f,1.f);V at=heroBefore+(player-heroBefore)*t;
   if(distance(at,f.pos)<=VarkhorFissureReach+ImpactEdge&&clearEnemySegment(f.pos,at,0)&&!dead()){
    if(wasRolling&&rollProtects(rollAge+dt*t)){sound(Cue::Dodge,at);effects.push_back({at,"UNIK",.65f,3});}
    else{
     const V away=at-f.pos;
     enemyContact(combat,{dt*t,f.damage,at,.3f,length(away)>.001f?away:facing*-1,DamageType::Magic,DamageSource::Boss});
    }
   }sound(Cue::VarkhorFissure,f.pos);
  }
 }
 fissures.erase(std::remove_if(fissures.begin(),fissures.end(),[](const auto& f){return f.age>f.delay+.65f;}),fissures.end());
}
