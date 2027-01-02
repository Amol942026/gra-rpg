#pragma once
template<class Check>inline void checkRidgeRenderedEdges(Check check){
 auto target=LoadRenderTexture(206,184);
 for(int type:{int(SlateIbex),int(EclipseMoth),int(FrostLynx),int(ShardHedgehog),int(SandCobraType)}){
  Enemy subject{5110,type,ridge::Pass,ridge::Pass,200,200};
  subject.animation.facingInitialized=true;subject.animation.facingAngle=.65f;
  subject.animation.moveBlend=.9f;subject.animation.phase=.27f;
  double center[2]{};bool coverage=true,skinHit=false;
  for(int step=0;step<2;step++){
   const float x=101+step*.5f;
   BeginTextureMode(target);ClearBackground(BLANK);native_world::beginOpaqueFrame();
   actor_art::drawEnemy(subject,x,146);native_world::finishOpaqueBackground();EndTextureMode();
   Image frame=LoadImageFromTexture(target.texture);
   if(!frame.data){coverage=false;continue;}
   ImageFlipVertical(&frame);ImageFormat(&frame,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
   const auto* pixels=static_cast<Color*>(frame.data);int solid=0,partial=0;double mass=0;
   for(int y=1;y<frame.height-1;y++)for(int i=1;i<frame.width-1;i++){
    const int at=y*frame.width+i,alpha=pixels[at].a;solid+=alpha>235;partial+=alpha>20&&alpha<230;
    center[step]+=(i+.5)*alpha;mass+=alpha;
    if(!step&&!skinHit&&alpha>245&&pixels[at-1].a>245&&pixels[at+frame.width].a>245){
     const Vector2 probe{i+.5f,y+.5f};skinHit=actor_art::drawEnemy(subject,x,146,BLANK,&probe);
    }
   }
   coverage=coverage&&solid>110&&partial>18&&mass>0;
   if(mass)center[step]/=mass;
   UnloadImage(frame);
  }
  check(coverage&&skinHit&&std::abs(center[1]-center[0]-.5)<.22,
        type==SlateIbex?"ibex native outline and picking follow a half-pixel translation":
        type==EclipseMoth?"moth native outline and picking follow a half-pixel translation":
        highlandBeast(type)?"alpine resident silhouette and picking follow subpixel translation":
                          "the cobra still resolves its original native edge coverage");
 }
 UnloadRenderTexture(target);
}
template<class Check>inline void checkRidgeResidents(const Game& baseline,Check check){
 for(int type:{SlateIbex,EclipseMoth,FrostLynx,ShardHedgehog})
  check(std::count_if(baseline.enemies.begin(),baseline.enemies.end(),[&](const Enemy& e){return e.type==type;})==4,
        "four residents of this native species on the campaign route");
 for(int type:{SlateIbex,EclipseMoth,FrostLynx,ShardHedgehog}){
  const auto& loot=enemyLootTable(type);
  check(lootChance(type,item(Kind::Crystal))>0&&std::none_of(loot.begin(),loot.end(),[](const DropRule& r){
      return r.kind==Kind::WolfFur||r.kind==Kind::WolfFang||r.kind==Kind::BoneShard;
  }),"resident loot comes from the ridge instead of the wolf or skeleton");
 }
 auto atSite=[&](){Game g=baseline;g.props.clear();g.enemies.clear();g.player=ridge::Arena;g.hp=float(g.maxHp());return g;};
 auto charge=atSite();
 Enemy ibex{5000,SlateIbex,charge.player-V{3,0},charge.player-V{3,0},340,340};
 ibex.boarChargeCd=0;charge.enemies.push_back(ibex);auto& ram=charge.enemies[0];
 const float before=charge.hp;
 check(charge.prepareCharge(ram,.02f,true,3)&&ram.boarWindup>0,"ibex lowers its horns before charging");
 for(int i=0;i<100;i++)charge.advanceCharge(ram,.02f,charge.player,charge.player,false,0);
 check(charge.hp<before&&ram.boarCharges==1&&ram.boarChargeCd>0,"the ibex rush makes contact once and then recovers");
 charge.ridgeLight.steps=false;
 ram.pos=ridge::Barriers[0].center-ridge::Barriers[0].forward*2.35f;
 check(charge.chargeObstacleTime(ram,ridge::Barriers[0].forward*4.5f)<.6f,"a charge stops at a frozen gate");
 for(int trial=0;trial<3;trial++){
  auto encounter=atSite();
  Enemy moth{5001,EclipseMoth,encounter.player-V{4.25f,0},encounter.player-V{4.25f,0},394,394};
  moth.abilityCd=0;const float hp=encounter.hp;
  check(encounter.prepareEnemyAbility(moth,.02f,true,4.25f)&&moth.activeAbility()==EnemyAbility::LunarPollen,"the moth telegraphs its two pollen patches");
  if(trial==1)encounter.player.y+=1.9f;
  bool roll=trial==2;
  encounter.advanceEnemyAbility(moth,LunarPollen.windup-.02f,moth.pos,encounter.player,false,0);
  encounter.advanceEnemyAbility(moth,.05f,moth.pos,encounter.player,roll,0);
  const float after=encounter.hp;
  encounter.advanceEnemyAbility(moth,.10f,moth.pos,encounter.player,false,0);
  check(encounter.hp==after&&(trial?after==hp:after<hp),"pollen impact respects its marked area, dodge and single-hit timing");
 }
 auto saved=baseline;
 auto& m=saved.enemies[1];m.abilityAge=.24f;m.abilityDirection={1,0};m.abilityCasts=1;
 try{
  saves::Snapshot s;s.game=saved;
  auto restored=saves::decode(saves::encode(s)).game;
  check(restored.enemies[0].type==SlateIbex&&restored.enemies[1].activeAbility()==EnemyAbility::LunarPollen&&restored.enemies[1].abilityAge==.24f,"resident slots and a pending pollen cast survive loading");
 }catch(const std::exception&){check(false,"resident save round trip");}
#ifndef EMBERFALL_PLAYER_BUILD
 saved=baseline;saved.developerSession=true;saved.player=ridge::Arena+V{2,2};
 check(summonDeveloperEnemy(saved,SlateIbex)&&summonDeveloperEnemy(saved,EclipseMoth)&&summonDeveloperEnemy(saved,FrostLynx)&&summonDeveloperEnemy(saved,ShardHedgehog),"developer bestiary creates all four ordinary ridge species");
#endif
 for(int k=0;k<2;k++){
  const auto& material=ridge_residents::material;
  check(material.paint.id&&material.mask.id&&material.shader.id&&material.paint.mipmaps>1,
        "painted parts, filtered silhouette and depth cutout are loaded");
  const auto& track=k?ridge_tracks::Wing:ridge_tracks::HoofForward;
  check(std::abs(track[0]-track[64])<.00001f&&std::abs(track[0]-track[32])>.3f,"cyclic Blender tracks close exactly");
  Enemy subject{5110,k?EclipseMoth:SlateIbex,ridge::Pass,ridge::Pass,200,200};
  subject.animation.facingInitialized=true;subject.animation.moveBlend=.9f;subject.animation.phase=.27f;
  ridge_residents::Mesh out;std::vector<ridge_residents::Vertex> first,previous;
  float largestStep=0,seam=0;bool constantPigment=true;
  for(int n=0;n<=360;n++){
   const float yaw=PI/2-n*2*PI/360;
   subject.animation.facingAngle=std::atan2(std::sin(yaw)*ActorGroundSquash,std::cos(yaw));
   ridge_residents::build(out,ridge_residents::pose(subject));
   if(!n)first=out.vertices;
   constantPigment=constantPigment&&first.size()==out.vertices.size();
   for(size_t i=0;i<out.vertices.size()&&constantPigment;i++){
    const auto& v=out.vertices[i];constantPigment=v.uv.x==first[i].uv.x&&v.uv.y==first[i].uv.y;
    if(n){const auto& p=previous[i].xy;largestStep=std::max(largestStep,std::hypot(v.xy.x-p.x,v.xy.y-p.y));}
    if(n==360)seam=std::max(seam,std::hypot(v.xy.x-first[i].xy.x,v.xy.y-first[i].xy.y));
   }
   previous=out.vertices;
  }
  check(constantPigment&&largestStep>0.1f&&largestStep<2&&seam<.001f,
        "every material landmark moves continuously through 360 one-degree samples, including the wrap");
  auto gait=ridge_residents::pose(subject);gait.yaw=.61f;gait.gait=1;
  float loopError=0,bodySlip=0;std::vector<ridge_residents::Vertex> cycleStart;
  for(int n=0;n<=96;n++){
   gait.phase=float(n)/96;ridge_residents::build(out,gait);
   if(!n)cycleStart=out.vertices;
   Vector2 offset{};bool anchored=false;
   for(size_t i=0;i<out.vertices.size();i++){
    const auto& v=out.vertices[i];const auto& a=cycleStart[i];
    const Vector2 delta{v.xy.x-a.xy.x,v.xy.y-a.xy.y};
    if(n==96)loopError=std::max(loopError,std::hypot(delta.x,delta.y));
    const int part=int(v.uv.x*4)+4*int(v.uv.y*4);
    if(part!=(k?ridge_residents::MothBody:ridge_residents::Barrel))continue;
    if(!anchored){offset=delta;anchored=true;}
    bodySlip=std::max(bodySlip,std::hypot(delta.x-offset.x,delta.y-offset.y));
   }
  }
  check(loopError<.001f&&bodySlip<.001f,"over a full stride or wingbeat, rigid torso pigment keeps its spacing and the cycle closes");
  if(!k){
   float slip=0;const float start=ridge_residents::hoofAdvance(0)*ridge_residents::IbexScale;
   for(int f=1;f<=59;f++){
    const float phase=f*.01f;
    slip=std::max(slip,std::abs(IbexStridePixels*phase+ridge_residents::hoofAdvance(phase)*ridge_residents::IbexScale-start));
   }
   check(slip<.035f,"the planted hoof cancels the real distance travelled throughout the support interval");
  }
  if(k){
   auto cast=subject;const float start=cast.lunarWingPhase(137.081f);cast.abilityAge=0;
   const bool begins=cast.lunarWingPhase(137.081f)==start;cast.endAbility();
   check(begins&&cast.lunarWingPhase(137.081f)==start,"pollen cannot restart the wing stroke at either cast boundary");
  }
  subject.boarWindup=k?0:.18f;subject.abilityAge=k?.24f:-1.f;
  const auto standing=ridge_residents::pose(subject);
  game.beginEnemyDeath(subject,subject.flash);subject.alive=false;subject.endAbility();subject.boarWindup=0;
  const auto hit=ridge_residents::pose(subject);
  check(hit==standing,
        "the lethal hit retains the actual attack, wingbeat, direction and foot phase");
  float fallStep=0;
  for(int n=0;n<=120;n++){
   subject.deathElapsed=enemy_death::groundContactTime(subject.type)*n/120.f;
   ridge_residents::build(out,ridge_residents::pose(subject));
   for(size_t i=0;i<out.vertices.size();i++){
    const auto& v=out.vertices[i];constantPigment=constantPigment&&v.uv.x==first[i].uv.x&&v.uv.y==first[i].uv.y;
    if(n)fallStep=std::max(fallStep,std::hypot(v.xy.x-previous[i].xy.x,v.xy.y-previous[i].xy.y));
   }
   previous=out.vertices;
  }
  check(constantPigment&&fallStep>.2f&&fallStep<5.f,"the articulated fall retains every painted landmark from impact to contact");
  const auto resting=ridge_residents::pose(subject);subject.deathElapsed=-1;
  subject.deathMotion={};
  check(resting==ridge_residents::pose(subject)&&resting.settle==1,
        "ground contact and the persistent loot body use precisely the same exposure");
  if(const auto dir=std::getenv("EMBERFALL_RIDGE_REVIEW")){
   const float scale=k?ridge_residents::MothScale:ridge_residents::IbexScale;
   std::ofstream metrics(fs::path(dir)/(k?"cma-ruch.txt":"koziorog-ruch.txt"));
   metrics<<"Landmarks "<<first.size()<<"\nTurnMaxStepPxPerDegree "<<largestStep*scale
          <<"\nTurnSeamPx "<<seam*scale<<"\nGaitSeamPx "<<loopError*scale
          <<"\nTorsoSlipPx "<<bodySlip*scale<<"\nFallMaxStepPxPerSample "<<fallStep*scale<<'\n';
  }
 }
 check(ridge_art::stairArt.id&&ridge_art::stairArt.width==1024,"stone, ice and carved posts are loaded");
 check(ridge_art::stairFlight.id&&ridge_art::stairFlight.width>1300&&ridge_art::stairFlight.mipmaps>1,"painted landings span the true stair incline and have a mip chain");
 for(int i=0;i<4;i++)check(!baseline.walkable(ridge::stairPost(i)),"stone post and movement share a ground anchor");
 const V bridgeMid=(ridge::BridgeA+ridge::BridgeB)*.5f;
 check(baseline.walkable(bridgeMid)&&ridge::landMargin(bridgeMid)<-2.f,"the traversable suspended bridge has open sky underneath");
}

template<class Check>inline void checkRidgeWaypoints(const Game& baseline,Check check){
 const Vector2 previous=mouse;
 for(auto realm:{WorldLocation::Forest,WorldLocation::Desert,WorldLocation::Volcano,WorldLocation::Swamp,WorldLocation::Ridge}){
  game=Game(12593);game.activateField(realm);game.developerSession=true;
  const size_t population=game.enemies.size();const auto quest=game.dawnQuest;
  const float hp=game.hp,mana=game.mana;
  for(const auto& site:FieldSites)if(site.realm==realm){
   waypointClicks={};game.player={1,1};mouse=fieldMinimapPoint(minimapRect(),site.position);
   leftClickGameplay({},1);const bool oneClick=distance(game.player,{1,1})<.001f;
   leftClickGameplay({},1.18);
#ifndef EMBERFALL_PLAYER_BUILD
   check(oneClick&&developerSpawnSafe(game,game.player)&& &fieldRegion(realm,game.player)==&site&&distance(game.player,site.position)<9,
         site.name);
   const V landing=game.player;game.player={1,1};leftClickGameplay({},1.25);
   check(distance(game.player,{1,1})<.001f&&distance(landing,site.position)<9,"a third click starts a fresh pair");
#else
   // Standalone graphics tests may compile without the developer UI.
   check(oneClick&&distance(game.player,{1,1})<.001f,"a disabled developer interface cannot teleport");
#endif
  }
  check(game.hp==hp&&game.mana==mana&&game.enemies.size()==population&&game.dawnQuest==quest,"teleport preserves health, mana, encounter and quest");
 }
 game=baseline;game.developerSession=true;
 const auto& a=FieldSites[std::size(FieldSites)-7];const auto& b=FieldSites[std::size(FieldSites)-1];
 const V start=game.player;
 auto press=[&](const FieldSite& site,double t){mouse=fieldMinimapPoint(minimapRect(),site.position);leftClickGameplay({},t);};
 waypointClicks={};press(a,1);press(b,1.10);check(distance(start,game.player)<.001f,"clicks on different names cannot teleport");
 waypointClicks={};press(a,2);press(a,3);check(distance(start,game.player)<.001f,"expired double click cannot teleport");
 waypointClicks={};press(a,4);waypointClicks.moved({mouse.x+20,mouse.y});press(a,4.2);check(distance(start,game.player)<.001f,"a drag cancels the waypoint pair");
 waypointClicks={};press(a,4.3);rightClickWorldOrInventory();press(a,4.45);
 check(distance(start,game.player)<.001f,"an intervening right click cancels the waypoint pair");
 waypointClicks={};mouse={minimapRect().x+8,minimapRect().y+8};leftClickGameplay({},4.7);leftClickGameplay({},4.8);
 check(distance(start,game.player)<.001f,"double clicking the empty map does nothing");
 waypointClicks={};game.developerSession=false;press(a,5);press(a,5.1);
 check(distance(start,game.player)<.001f,"named minimap points remain read-only during a normal campaign");
 game=baseline;waypointClicks={};mouse=previous;
}

inline bool captureRidgeResidents(const Game& baseline,RenderTexture2D target,const fs::path& out){
 game=baseline;game.player=ridge::Arena+V{4.6f,8.f};game.enemies.clear();game.messageTime=0;game.ridgeLight.arena=1;
 const auto hero=screen(game.player);
 const V a=toWorld({hero.x-107,hero.y-153}),b=toWorld({hero.x+106,hero.y-160});
 game.enemies.push_back({5000,SlateIbex,a,a,340,340});game.enemies.push_back({5001,EclipseMoth,b,b,394,394});
 bool ok=true;
 constexpr int fps=60,turn=175,death=210,frames=307;
 const auto start=std::chrono::steady_clock::now();
 for(int f=0;f<frames;f++){
  game.time=1+f/float(fps);
  for(auto& e:game.enemies){
   auto& m=e.animation;const bool goat=e.type==SlateIbex;
   if(f<death){
    const float spin=goat?1.f:-1.f;
    const float angle=(goat?-.98f:2.1f)+spin*std::min(f,turn)*(2*PI/turn);
    // The projected heading is the tangent of the actual little circle.
    const V radial{std::cos(angle),std::sin(angle)},velocity{-spin*radial.y,spin*radial.x};
    const V from=e.pos;e.pos=e.home+radial*.55f;
    if(!f){
     m.facingInitialized=true;m.facingAngle=m.targetAngle=std::atan2(.5f*(velocity.x+velocity.y),velocity.x-velocity.y);
     m.direction=directionAtScreenAngle(m.facingAngle);m.moveBlend=1;
    }else{
     const auto step=e.pos-from;
     desert_motion::advance(m,step.x,step.y,1.f/fps,true,goat?IbexStridePixels:54.f,goat?4.3f:4.9f,TurnPlane::Ground);
    }
    if(f>=turn&&goat){e.boarWindup=IbexCharge.windup*(1-(f-turn)/43.f);e.boarDirection=velocity;e.boarAim=e.pos+velocity*2;}
    if(f>=turn&&!goat){e.abilityAge=LunarPollen.windup*(f-turn)/42.f;e.abilityDirection=velocity;e.abilityCasts=1;}
   }else{
    if(f==death){game.beginEnemyDeath(e,e.flash);e.alive=false;e.hp=0;e.boarWindup=0;e.endAbility();}
    e.deathElapsed=(f-death)/float(fps);
   }
  }
  prepareLiveWorld();
  const bool names=enemy_ability_art::showCastNames;enemy_ability_art::showCastNames=false;
  Image full=marshReviewImage(target);
  enemy_ability_art::showCastNames=names;
  if(!full.data)return false;
  ImageCrop(&full,{hero.x-208,hero.y-305,416,197});
  ok=ExportImage(full,(out/("mieszkancy-"+std::to_string(100+f)+".png")).string().c_str())&&ok;
  UnloadImage(full);
 }
 std::ofstream timing(out/"mieszkancy-czas.txt");
 timing<<"Frames "<<frames<<"\nSamplesPerSecond "<<fps<<"\nRenderAndExportSeconds "
       <<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<'\n';
 game=baseline;return ok;
}
