#pragma once
template<class Check>inline void checkOwlStorm(const Game& baseline,Check check,std::ostream& log,const fs::path* review){
 using ridge::Flight;
 using namespace copper_owl_motion;
 check(Storm.front().stroke==Rise.back().stroke&&Storm.back().stroke==Settle.front().stroke&&
       Storm.front().height==Storm.back().height&&Settle.back().height==Beat.front().height&&
       StormSeconds<BeatSeconds*.6f,"the rapid hover loops seamlessly between climb and descent");
 try{
  // Exercise an actual pre-storm save, rather than a new archive with the version number changed.
  saves::Snapshot prior;prior.game=baseline;
  int version=49;saves::Archive payload(false,{},version);payload(prior);
  saves::Archive header(false);std::string magic="EMBERFALL-SAVE";size_t size=payload.bytes.size();
  auto sum=saves::checksum(payload.bytes);header(magic,version,size,sum);
  game=saves::decode(header.bytes+payload.bytes).game;
  auto& owl=game.enemies.back();
  check(owl.type==CopperOwl&&owl.owlStormCd==ridge::StormDelay&&owl.owlStormHit==0,"a v49 guardian gains the storm on its first combat timer");
  game.player=ridge::Arena+V{2,1};owl.owlStormCd=0;
  for(int n=0;n<100;n++)game.update(1.f/60,{},false);
  saves::Snapshot active;active.game=game;
  auto copy=saves::decode(saves::encode(active)).game;
  auto& restored=copy.enemies.back();
  check(owl.owlFlight==Flight::Storm&&owl.owlStormHit>0&&restored.owlClock==owl.owlClock&&
        restored.owlStormHit==owl.owlStormHit&&distance(restored.owlStormVelocity,owl.owlStormVelocity)<.00001f,
        "an active storm saves its flight, position, pursuit and contact timers");
  for(int n=0;n<80;n++){
   game.update(1.f/60,{1,-1},false);copy.update(1.f/60,{1,-1},false);
  }
  check(distance(owl.owlTarget,restored.owlTarget)<.001f&&game.hp==copy.hp&&restored.owlFlight==Flight::Storm,
        "resuming in mid-chase reproduces the same funnel and damage");
 }catch(const std::exception& e){check(false,e.what());}
 game=baseline;
 const auto guardian=baseline.enemies.back();
 game.developerSession=true;game.enemies={guardian};game.player=ridge::Arena+V{2,0};
 auto& summoned=game.enemies.front();summoned.id=FirstSummonedEnemyId;
 for(int n=0;n<1000&&summoned.owlFlight!=Flight::Storm;n++)game.update(1.f/60,{},false);
 check(summoned.owlFlight==Flight::Storm&&summoned.highOwl(),"a summoned owl also casts after its normal dives");
 game=baseline;
 if(!review)return;
 fs::create_directories(*review/"tornado");
 const auto target=LoadRenderTexture(WorldW,H);
 game.enemies={guardian};game.ridgeLight.arena=2;
 auto& owl=game.enemies.front();owl.owlStormCd=0;
 game.level=30;game.attributes[int(Attribute::Vitality)]=20;game.hp=float(game.maxHp());
 game.equipment[0]=item(Kind::Bow);game.bag[0]=item(Kind::Arrow,1,16);
 const V right{.707107f,-.707107f},down{.707107f,.707107f};
 const auto at=[&](float x,float y){return ridge::Arena+right*x+down*y;};
 game.player=at(-3.15f,2.4f);
 const float hp=game.hp;
 bool framed=true;
 int frames=0,active=0;double render=0;
 bool exported=true,fixed=true,turned=false;
 float left=0,rightmost=0;
 const Vector2 cursor=mouse;mouse={-20,-20};
 for(int n=0;n<840;n++){
  constexpr float dt=1.f/72;const float t=n*dt;
  const V goal=t<2.1f?game.player:t<3.6f?at(3.2f,2.6f):t<4.6f?at(2.4f,.1f):
               t<6.45f?at(-3.1f,1.8f):t<7.6f?at(-2.2f,3.8f):t<9.f?at(2.7f,3.f):at(3.2f,.5f);
  if(n==24)game.beginBow(owl.pos-game.player);
  if(game.bowDrawing)game.aimBow(owl.pos-game.player,&owl);
  if(n==91)game.releaseBow();
  if(n==154||n==555)game.startRoll(right);
  game.update(dt,distance(game.player,goal)>.10f?normalized(goal-game.player):V{},false);
  if(owl.owlFlight==Flight::Storm){
   ++active;fixed&=owl.highOwl()&&distance(owl.pos,ridge::Arena)<.0001f;
   const float x=std::sin(ridge_art::owlState(owl).yaw);
   left=std::min(left,x);rightmost=std::max(rightmost,x);
   turned|=left<-.45f&&rightmost>.45f;
  }
  if(n%3)continue;
  const auto start=std::chrono::steady_clock::now();
  prepareLiveWorld();BeginTextureMode(target);ClearBackground(Ink);
  native_world::beginOpaqueFrame();drawWorld();native_world::finishOpaqueBackground();actor_art::finishShadowFrame();
  drawImpactBursts();EndTextureMode();
  Image frame=LoadImageFromTexture(target.texture);
  if(!frame.data){exported=false;break;}
  ImageFlipVertical(&frame);
  const auto pos=screen(owl.pos);
  const auto drawing=ridge_art::owlDrawing(ridge_art::owlState(owl));
  for(int i=0;i<drawing.count;++i)for(auto uv:drawing.parts[i].cut->hull){
   const auto at=ridge_art::owlPoint(drawing.parts[i],uv);
   framed&=pos.y-drawing.anchorY+at.y>0&&drawing.anchorY-at.y<349;
  }
  ImageCrop(&frame,{pos.x-279,pos.y-350,558,494});
  exported&=ExportImage(frame,(*review/"tornado"/TextFormat("%03d.png",frames++)).string().c_str());
  UnloadImage(frame);
  render+=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
 }
 mouse=cursor;UnloadRenderTexture(target);
 log<<"StormRenderSeconds "<<render<<" Frames "<<frames<<" ActiveTicks "<<active
    <<" Heading "<<left<<" "<<rightmost<<" HeroDamage "<<hp-game.hp<<" OwlDamage "<<guardian.hp-owl.hp<<'\n';
 check(framed,"wing tips stay inside the native viewport and the review throughout the full cast");
 check(exported&&frames==280&&active==720&&fixed&&turned&&hp>game.hp&&guardian.hp>owl.hp&&!game.dead(),
       "live storm captures the pursuit, aerial bow hit, turning on the spot, contact and recovery");
 game=baseline;
}
