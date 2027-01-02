#pragma once
template<class Check>inline void checkHighlandLegSeams(ridge_residents::Pose pose,Check check){
 using namespace ridge_residents;
 bool aligned=true,manifold=true;
 float maxStep=0;
 ridge_residents::Mesh m;
 constexpr int rings=int(std::size(highland_joints::Rim));
 for(int sample=0;sample<32;sample++){
  pose.yaw=2*PI*sample/32;pose.phase=(sample%8)/8.f;pose.gait=1;
  pose.attack=(sample%5)*.24f;pose.special=sample%3?float(sample%9)/8:-1;
  pose.flank=sample%2?1:-1;pose.fall=sample<16?0.f:float(sample-16)/15;
  pose.settle=track(highland_motion::ChestDrop,pose.fall);pose.bank=track(highland_motion::TipOver,pose.fall);
  pose.carry=track(highland_motion::ReleaseLive,pose.fall);
  build(m,pose);
  std::array<int,8> roots;roots.fill(-1);
  for(int n=0;n<int(m.vertices.size());n++){
   const auto uv=m.vertices[n].uv;
   if(std::abs(uv.y*HighlandAtlasHeight-1029.5f)>.05f)continue;
   const int slot=int(uv.x*1024)/128;if(roots[slot]<0)roots[slot]=n;
  }
  for(int slot=pose.kind==2?0:4;slot<(pose.kind==2?4:8);slot++){
   const int first=roots[slot],side=slot%2?-1:1;
   if(first<0){aligned=manifold=false;continue;}
   const auto site=highland_joints::Sites[slot/2];
   const auto bodyAt=[&](int i){
    auto pin=highland_joints::Rim[i];return HighlandDrawing::coatIndex(site,side,pin.row,pin.sector);
   };
   for(int i=0;i<rings;i++){
    const auto& a=m.vertices[bodyAt(i)];const auto& b=m.vertices[first+i];
    aligned&=a.xy.x==b.xy.x&&a.xy.y==b.xy.y&&a.depth==b.depth&&a.light==b.light;
    const auto& next=m.vertices[first+rings+i];
    maxStep=std::max(maxStep,std::hypot(next.xy.x-a.xy.x,next.xy.y-a.xy.y));
   }
   if(sample==0){
    const auto edgeUse=[&](int a,int b){
     int count=0;
     for(const auto& face:m.faces)for(int k=0;k<4;k++){
      const auto x=face[k],y=face[(k+1)%4];
      count+=(x==a&&y==b)||(x==b&&y==a);
     }
     return count;
    };
    for(int i=0;i<rings-1;i++)
     manifold&=edgeUse(bodyAt(i),bodyAt(i+1))==1&&edgeUse(first+i,first+i+1)==1;
   }
  }
 }
 check(aligned,"every shoulder and hip shares the exact position, depth and lighting of the coat around its whole opening");
 check(manifold,"each sewn edge has precisely one body face and one limb face, without a cap underneath");
 check(maxStep>0&&maxStep<3,"the fur leaves all four attachment rims gradually during turns, attacks and both falls");
}
template<class Check>inline void checkHighlandGait(int type,Check check){
 using namespace ridge_residents;
 const bool cat=type==FrostLynx;
 const float scale=cat?.87f:.85f,stride=(cat?LynxStridePixels:HedgeStridePixels)/scale;
 const float stance=cat?highland_gait::LynxStance:highland_gait::HedgeStance;
 const float hind=cat?highland_gait::LynxHindPhase:highland_gait::HedgeHindPhase;
 ridge_residents::Mesh m;
 Pose p;p.kind=cat?2:3;p.gait=1;
 bool grounded=true,connected=true;
 float drift=0,tilt=0,proportionError=0,highest[2]={},lastF[4]={},lastT[4]={};
 const auto length3=[](Pin a,Pin b){return std::hypot(std::hypot(a.f-b.f,a.s-b.s),a.h-b.h);};
 for(int i=0;i<=256;i++){
  p.phase=i/256.f;HighlandDrawing rig(m,p);int support=0;
  const Pin fore=rig.body.apply({25,0,35}),back=rig.body.apply({-25,0,35});
  tilt=std::max(tilt,std::abs(fore.h-back.h));
  proportionError=std::max(proportionError,std::abs(length3(fore,back)-50));
  for(int n=0;n<4;n++){
   const bool rear=n>=2;const int side=n%2?-1:1;
   const auto leg=rig.legPose(rear,side);
   const float t=HighlandDrawing::cycle(p.phase+(side<0?.5f:0.f)+(rear?hind:0.f));
   if(t<=stance){
    ++support;grounded&=std::abs(leg.paw.h-2)<.01f;
    if(i&&lastT[n]<t&&lastT[n]<=stance)
     drift=std::max(drift,std::abs(leg.paw.f-lastF[n]+stride/256));
   }
   highest[rear]=std::max(highest[rear],leg.paw.h);
   lastT[n]=t;lastF[n]=leg.paw.f;
   const float upper=cat?(rear?21.6f:22.9f):(rear?12.4f:11.6f);
   const float lower=cat?(rear?22.6f:23.7f):(rear?12.9f:12.2f);
   connected&=std::abs(std::hypot(leg.knee.f-leg.hip.f,leg.knee.h-leg.hip.h)-upper)<.20f;
   connected&=std::abs(std::hypot(leg.ankle.f-leg.knee.f,leg.ankle.h-leg.knee.h)-lower)<.20f;
  }
  grounded&=support>=2;
 }
 check(grounded&&drift<.035f,"the supporting pads stay planted in world space throughout a straight stride");
 check(highest[0]>(cat?12.f:6.f)&&highest[1]>(cat?14.f:7.f)&&connected,
       "fore and hind paws clear the terrain with constant-length joints through the step");
 check(tilt>(cat?4.f:2.f)&&proportionError<.001f,"forequarters and hips transfer weight independently without stretching the coat");
 p.phase=0;HighlandDrawing start(m,p);
 const Pin startFoot=start.legPose(false,1).paw,startHead=start.headFrame.apply({35,0,45});
 p.phase=1;HighlandDrawing wrapped(m,p);
 check(length3(startFoot,wrapped.legPose(false,1).paw)<.001f&&
       length3(startHead,wrapped.headFrame.apply({35,0,45}))<.001f,"head and paws close the walking loop in the same pose");
 p.phase=.81f;p.gait=0;
 p.strikePhase=.42f;HighlandDrawing windup(m,p);
 p.strikePhase=.58f;HighlandDrawing contact(m,p);
 p.strikePhase=1;HighlandDrawing rest(m,p);
 check(windup.load>.83f&&windup.drive<-.32f&&contact.drive>.93f&&std::abs(rest.drive)+rest.load<.001f,
       "a normal strike braces first, extends on the damaging frame and recovers fully");
 if(cat){
  p.strikePhase=0;p.special=.81f;HighlandDrawing landing(m,p);
  check(landing.legPose(false,1).paw.h<2.1f&&landing.legPose(true,1).paw.h>4,
        "the lynx receives its pounce on its forepaws before the hind feet settle");
 }else{
  p.strikePhase=0;p.special=.38f;HighlandDrawing brace(m,p);
  p.special=.46f;HighlandDrawing release(m,p);
  check(brace.volleyLoad>.9f&&brace.volley<-.7f&&release.volley>.66f,"the hedgehog braces and recoils across the release of its quills");
 }
 float reference=-1,blend=-1;bool stable=true;
 for(int hz:{30,60,120}){
  AnimationState a;const float dt=1.f/hz;
  for(int i=0;i<hz;i++)advanceHighlandGait(a,type,dt*1.3f,0,dt,true);
  if(reference<0)reference=a.phase;else stable&=std::abs(reference-a.phase)<.001f;
  const float before=a.phase;for(int i=0;i<hz/6;i++)advanceHighlandGait(a,type,0,0,dt,false);
  stable&=a.phase==before&&a.moveBlend>.13f&&a.moveBlend<.28f;
  if(blend<0)blend=a.moveBlend;else stable&=std::abs(blend-a.moveBlend)<.002f;
 }
 check(stable,"movement, braking and footfall phase agree at 30, 60 and 120 simulation steps per second");
}
template<class Check>inline void checkHighlandBeasts(const Game& baseline,Check check){
 for(int type:{FrostLynx,ShardHedgehog}){
  bool clear=true;
  for(const auto& e:baseline.enemies)if(e.type==type)clear&=baseline.walkable(e.home)&&ridge::margin(e.home)>e.radius();
  check(clear,"alpine dens have walkable ground and clearance at the map edge");
  for(int mode=0;mode<3;++mode){
   Game arena=baseline;arena.props.clear();arena.enemies.clear();arena.player=ridge::Arena+V{3,0};
   const V start=ridge::Arena;Enemy e{5100,type,start,start,400,400};e.boarChargeCd=e.abilityCd=0;
   arena.enemies={e};auto& beast=arena.enemies.front();const float health=arena.hp;
   const bool lynx=type==FrostLynx;
   const bool ready=lynx?arena.prepareCharge(beast,.02f,true,3):arena.prepareEnemyAbility(beast,.02f,true,3);
   if(mode==2)arena.props.push_back({start+V{1.5f,0},RidgeSchist,1});
   int hits=0;
   for(int f=0;f<145;++f){
    const float hp=arena.hp;
    if(lynx)arena.advanceCharge(beast,1.f/60,arena.player,arena.player,mode==1,0);
    else{
     // Released shards travel independently of their owner's animation.
     arena.updateVenomGlobs(1.f/60,arena.player,mode==1,0);
     arena.advanceEnemyAbility(beast,1.f/60,beast.pos,arena.player,mode==1,0);
    }
    hits+=hp>arena.hp;
   }
   check(ready&&hits==(mode?0:1)&&(mode?arena.hp==health:arena.hp<health),
         "alpine special resolves once and respects evasion and intervening terrain");
  }
  Enemy e{5100,type,ridge::Pass,ridge::Pass,380,380};e.animation.facingInitialized=true;
  e.animation.moveBlend=1;e.animation.phase=.32f;
  checkHighlandGait(type,check);
  checkHighlandLegSeams(ridge_residents::pose(e),check);
  if(type==FrostLynx){
   Enemy interrupted=e;interrupted.boarRush=LynxPounce.duration*.62f;
   const float flight=interrupted.ridgeSpecialPose();Game::finishCharge(interrupted);
   const float touchdown=interrupted.ridgeSpecialPose();interrupted.boarRecovery*=.5f;
   check(std::abs(flight-touchdown)<.0001f&&interrupted.ridgeSpecialPose()>touchdown,
         "an interrupted lynx pounce lands from its current pose and continues down");
  }
  ridge_residents::Mesh picture;std::vector<ridge_residents::Vertex> first,last;
  float jump=0,seam=0;bool same=true;
  for(int i=0;i<=180;++i){
   const float yaw=i*PI/90;e.animation.facingAngle=std::atan2(std::sin(yaw)*ActorGroundSquash,std::cos(yaw));
   ridge_residents::build(picture,ridge_residents::pose(e));
   if(!i)first=picture.vertices;
   same&=first.size()==picture.vertices.size();
   for(size_t n=0;same&&n<first.size();++n){
    const auto& v=picture.vertices[n];same&=v.uv.x==first[n].uv.x&&v.uv.y==first[n].uv.y;
    if(i)jump=std::max(jump,std::hypot(v.xy.x-last[n].xy.x,v.xy.y-last[n].xy.y));
    if(i==180)seam=std::max(seam,std::hypot(v.xy.x-first[n].xy.x,v.xy.y-first[n].xy.y));
   }
   last=picture.vertices;
  }
  check(same&&jump>0.1f&&jump<3&&seam<.002f,"new painted body keeps its material and continuous outline throughout a full turn");
  if(type==ShardHedgehog){
   using namespace ridge_residents;
   constexpr std::array minerals{Quartz,SmokyQuartz,CopperQuartz};
   std::array<int,3> roots{},tips{};
   for(const auto& vert:picture.vertices){
    const float x=vert.uv.x*1024,y=vert.uv.y*HighlandAtlasHeight;
    const int cell=int(x)/256+4*(int(y)/256);
    if(std::abs(std::fmod(x,256.f)-128.f)>.1f)continue;
    for(size_t i=0;i<minerals.size();++i)if(cell==int(minerals[i])%16){
     const float row=std::fmod(y,256.f);
     if(row<7)++tips[i];
     if(row>249)++roots[i];
    }
   }
   check(roots==tips&&std::all_of(roots.begin(),roots.end(),[](int count){return count>0;}),
         "all three quill paintings run from the shared root to the tip of both facets");
  }
  if(type==FrostLynx)e.boarRush=LynxPounce.duration*.48f;else e.abilityAge=.57f;
  const auto live=ridge_residents::pose(e);Game arena=baseline;arena.beginEnemyDeath(e,e.flash);
  e.alive=false;e.endAbility();e.boarRush=0;
  check(live==ridge_residents::pose(e),"even a fatal blow during the special begins in its exact articulated pose");
  e.deathElapsed=e.contactTime();ridge_residents::build(picture,ridge_residents::pose(e));last=picture.vertices;
  e.deathElapsed=-1;ridge_residents::build(picture,ridge_residents::pose(e));
  bool still=last.size()==picture.vertices.size();for(size_t n=0;still&&n<last.size();++n)
   still=last[n].xy.x==picture.vertices[n].xy.x&&last[n].xy.y==picture.vertices[n].xy.y;
  check(still,"ground contact and the lootable alpine body share precisely the same vertices");
 }
 auto old=baseline;old.enemies.erase(std::remove_if(old.enemies.begin(),old.enemies.end(),[](auto& e){return highlandBeast(e.type);}),old.enemies.end());
 const auto legacy=[&](Game g){
  saves::Snapshot s;s.game=std::move(g);saves::Archive data(false,{},46);data(s);
  std::string magic="EMBERFALL-SAVE";int version=46;size_t bytes=data.bytes.size();auto hash=saves::checksum(data.bytes);
  saves::Archive header(false);header(magic,version,bytes,hash);return saves::decode(header.bytes+data.bytes).game;
 };
 for(bool away:{false,true}){
  auto g=old;if(away)g.activateField(WorldLocation::Desert);
  try{
   g=legacy(g);if(away)g.activateField(WorldLocation::Ridge);
   const auto ok=[&](){return g.enemies.size()==17&&std::count_if(g.enemies.begin(),g.enemies.end(),[](auto& e){return e.type==CopperOwl&&e.id==5008;})==1;};
   check(ok(),"a v46 expedition receives the two new species on the active or stored ridge without changing the guardian ID");
   auto it=std::find_if(g.enemies.begin(),g.enemies.end(),[](const auto& e){return e.type==FrostLynx;});
   if(it==g.enemies.end()){check(false,"missing lynx after migration");continue;}
   const int id=it->id;g.hit(*it,10000);g.settleEnemyDeaths();
   saves::Snapshot saved;saved.game=g;g=saves::decode(saves::encode(saved)).game;
   check(ok()&&g.findCorpse(id),"reloading a migrated save does not duplicate encounters or revive a looted beast");
  }catch(const std::exception&){check(false,"legacy ridge population migration and save round trip");}
 }
}
inline bool captureHighlandBeasts(const Game& baseline,const fs::path& out){
 fs::create_directories(out);
 const auto target=LoadRenderTexture(WorldW,H);const auto previousMouse=mouse;
 const bool names=enemy_ability_art::showCastNames;enemy_ability_art::showCastNames=false;
 mouse={-1500,-1200};hovered={};bool ok=true;int count=0;
 constexpr float dt=1.f/60;
 const auto started=std::chrono::steady_clock::now();
 for(int type:{FrostLynx,ShardHedgehog,SlateIbex,EclipseMoth,CopperOwl}){
  const bool fresh=highlandBeast(type),owl=type==CopperOwl;
  const char* stem=type==FrostLynx?"rys":type==ShardHedgehog?"jez":type==SlateIbex?"koziorog":owl?"sowa":"cma";
  const auto folder=out/stem;fs::create_directories(folder);
  game=baseline;game.ridgeLight.arena=1;game.level=30;
  game.attributes[int(Attribute::Vitality)]=28;game.hp=float(game.maxHp());
  game.effects.clear();game.messageTime=0;
  game.player=ridge::Arena+V{3,4};const V center=ridge::Arena+V{1,1};
  const auto& info=enemyInfo(type);game.enemies={{owl?FirstSummonedEnemyId:5110,type,center,center,info.health,info.health}};
  game.developerSession=owl;
  auto& e=game.enemies[0];e.animation.facingInitialized=true;e.animation.facingAngle=e.animation.targetAngle=.72f;
  const int fatal=fresh?185:6,frames=fresh?216:44;
  const int lead=fresh?30:0;
  std::ofstream anchors(folder/"kotwice.tsv");
  for(int f=-lead;f<frames;++f){
   if(fresh&&f<67){
    const float a=std::max(f,0)*(2*PI/66);const V old=e.pos;
    e.pos=center+V{std::cos(a),f<0?f*(2*PI/66):std::sin(a)}*.59f;
    if(f==-lead){e.animation.faceAim(0,1,true);e.animation.facingAngle=e.animation.targetAngle;}
    else {const V step=e.pos-old;advanceHighlandGait(e.animation,type,step.x,step.y,2*dt,true);}
    game.time+=2*dt;
   }else if(fresh&&f<fatal){
    if(f==67){game.player=e.pos+V{.82f,-.76f};e.boarChargeCd=e.abilityCd=3;e.attack=0;}
    if(f==106){game.player=e.pos+V{2.9f,-.21f};e.attack=e.windup=e.strike=0;e.boarChargeCd=e.abilityCd=0;}
    if(f==174)game.hit(e,12,DamageType::Physical,false,normalized(e.pos-game.player));
    // Walk clear after the special so the hero leaves the fallen animal's face visible.
    const V sidestep=f>=149?V{.7071068f,-.7071068f}:V{};
    for(int sub=0;sub<2;++sub)game.update(dt,sidestep,false);
   }else{
    if(f==fatal)game.hit(e,10000,DamageType::Physical,false,{1,-.2f});
    if(!e.alive)for(int sub=0;sub<2;++sub)game.advanceEnemyDeaths(dt);
    game.time+=2*dt;
   }
   prepareLiveWorld();Image shot=marshReviewImage(target);if(!shot.data){ok=false;break;}
   const auto at=screen(e.pos);
   // Keep the entire wind-up and muzzle visible. A locked point covers the leap and the fan.
   const float wide=fresh?enemy_death::window(float(f),99,111)*(1-enemy_death::window(float(f),156,174)):0;
   const auto middle=screen(e.home+V{1.75f,.15f});
   const Vector2 focus{at.x+(middle.x-at.x)*wide,at.y+(middle.y-at.y)*wide};
   const int width=owl?276:fresh?int(174+120*wide):190;
   const int height=owl?256:fresh?int(width*.76f):156;
   const int x=std::clamp(int(std::round(focus.x-width*.5f)),0,shot.width-width);
   int top=int(std::round(focus.y-height*(fresh?.76f:owl?.86f:.79f)));
   if(owl){
    const auto body=ridge_art::owlDrawing(ridge_art::owlState(e));
    for(int i=0;i<body.count;++i)for(const auto uv:body.parts[i].cut->hull){
     const float edge=at.y-body.anchorY+ridge_art::owlPoint(body.parts[i],uv).y;
     top=std::min(top,int(std::floor(edge))-7);
    }
   }
   const int y=std::clamp(top,0,shot.height-height);
   ImageCrop(&shot,{float(x),float(y),float(width),float(height)});
   anchors<<f+lead<<'\t'<<at.x-x<<'\t'<<at.y-y<<'\n';
   ok=ExportImage(shot,(folder/TextFormat("%03d.png",f+lead)).string().c_str())&&ok;
   UnloadImage(shot);++count;
  }
  ok=ok&&!e.alive&&!e.dying()&&!game.dead();
 }
 const double seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-started).count();
 std::ofstream(out/"render.txt")<<"Frames "<<count<<"\nSeconds "<<seconds<<"\n";
 UnloadRenderTexture(target);game=baseline;enemy_ability_art::showCastNames=names;mouse=previousMouse;return ok;
}
