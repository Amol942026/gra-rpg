#pragma once

// Called only by the hidden, silent borders-and-magma test.
template<class Check>
inline void calderaDetailsQA(const fs::path& out,RenderTexture2D target,std::ofstream& log,Check check){
 namespace rig=volcano_actors::basalt;
 check(rig::art.id&&rig::mask.id&&rig::alpha.size()==rig::Width*rig::Height,
       "Varkhor has the same six wear groups in the new art and picking mask");
 check(varkhor_death_art::phaseLocation>=0&&varkhor_death_art::viewLocation>=0,"helmet and dissolution share the same directional material");
 check(volcano_art::lavaClock>=0&&volcano_art::lavaRock>=0&&volcano_art::channelWall.id,
       "the lava material samples both banks");
 check(volcano_art::cracks.id&&volcano_art::chasms.id&&volcano_art::widePatches.size()==caldera_rifts::sites.size(),
       "both feathered fault atlases and all impassable fissures loaded");
 if(!rig::art.id)return;
 AnimationState state{};state.facingInitialized=true;state.motionInitialized=true;state.moveBlend=1;
 int contacts=0,poses=0;
 for(int i=0;i<360;i++){
  const float a=i*PI/180;
  state.facingAngle=std::atan2(std::sin(a)*ActorGroundSquash,std::cos(a));
  state.phase=i/360.f;
  const auto body=rig::pose(state,-1,-1,nullptr,{},1.85f);
  contacts+=body.contains({0,-54})&&!body.contains({0,-120});
  poses+=body.count>=14&&body.count<=int(body.tiles.size())&&body.cape.opacity==1;
 }
 check(contacts==360&&poses==360,"chest stays selectable across 360 bearings and a full stride");
 // Reference points are independent of sprite ordering. Exercise both arms,
 // the return from a punch, and the two clasp vertices through a complete turn.
 const auto error=[](Vector2 a,Vector2 b){return std::hypot(a.x-b.x,a.y-b.y);};
 float gap=0,slip=0,twist=0;
 int bound=0,coherent=0,examined=0,emitters=0;
 for(int n=0;n<4;n++)for(int i=0;i<360;i++){
  const float a=i*PI/180,phase=(i%60)/59.f;
  state.facingAngle=std::atan2(std::sin(a)*ActorGroundSquash,std::cos(a));
  state.phase=i/360.f;
  const auto body=rig::pose(state,n==1||n==2?phase:-1,n==3?phase:-1,nullptr,
                    volcano_actors::varkhor_punch::Target{{std::cos(a)*93,-70+std::sin(a)*48},n==1?4:5},1.85f);
  const auto& chest=body.frame;
  const auto facing=actorFacing(state.facingAngle);
  if(!n)twist=std::max(twist,std::abs(chest.x*facing.y-chest.z*facing.x));
  bool chestPlate=false,looseGem=false;
  for(int j=0;j<body.count;j++){
   const auto& t=body.tiles[j];
   looseGem|=t.id==11;
   chestPlate|=t.id==9&&error(chest.center,t.center)<.001f&&std::abs(t.turn-chest.roll)<.001f;
  }
  bound+=chestPlate&&!looseGem;
  const auto& rect=rig::clips[9];
  const auto gem=chest.gem();
  const auto local=volcano_actors::varkhor_punch::Arm::rotate(
      {gem.x-chest.center.x,gem.y-chest.center.y},-chest.roll*DEG2RAD);
  const int sx=int(rect.x+rect.width*(.5f+local.x/chest.width()));
  const int sy=int(rect.y+rect.height*(.5f+local.y/51));
  const bool seated=rig::alpha[sy*rig::Width+sx]>200&&body.contains(gem);
  emitters+=chest.z<=0?chest.gemExposure()==0:seated;
  for(int k=0;k<2;k++){
   const int side=k*2-1;
   const auto pin=body.cape.nodes[1][k?10:2];
   gap=std::max(gap,error(chest.mount(side*15,-12.1f,-15),pin));
   const auto& arm=body.arms[k];
   if(!n)slip=std::max(slip,error(arm.shoulder,chest.mount(side*22.5f,0,-10)));
   bool shoulder=false,hand=false,upper=false;
   for(int j=0;j<body.count;j++){
    const auto& t=body.tiles[j];
    const int part=t.id-(4+k)*3;
    if(part==0)shoulder|=error(t.center,arm.shoulder)<2.5f;
    if(part==1)upper|=error(rig::offset(t.center,0,-(t.h-9)*.5f,t.turn),arm.shoulder)<.001f;
    if(part==2)hand|=error(rig::offset(t.center,0,(t.h-9)*.43f,t.turn),arm.fist)<.001f;
   }
   coherent+=shoulder&&upper&&hand;
  }
  examined++;
 }
 log<<"Varkhor poses "<<examined<<" clasp gap "<<gap<<" shoulder gap "<<slip<<" walking yaw sine "<<twist<<'\n';
 check(bound==examined&&varkhor_death_art::torsoLocation>=0,
       "jewel belongs to the directional cuirass for walk, both punches and eruption");
 check(emitters==examined,"eruption glow is bound to the visible side of the chest");
 check(gap<.001f,"both brass pins follow the back across all poses");
 check(slip<.001f&&twist>.11f&&coherent==2*examined,
       "both shoulder arcs, sleeves and gauntlets stay on their joints");
 if(!std::getenv("EMBERFALL_CALDERA_DETAILS"))return;
 game=Game(12593);game.activateField(WorldLocation::Volcano);game.messageTime=0;
 const auto photo=[&](const std::string& file,Vector2 center,int width,int height){
  prepareLiveWorld();
  Image image=marshReviewImage(target);if(!image.data)return false;
  const Rectangle rect{std::clamp(std::floor(center.x-width/2),0.f,float(image.width-width)),
                       std::clamp(std::floor(center.y-height/2),0.f,float(image.height-height)),
                       float(width),float(height)};
  ImageCrop(&image,rect);
  const bool ok=ExportImage(image,(out/file).string().c_str());UnloadImage(image);
  return ok;
 };
 const double start=GetTime();
 bool captures=true;
 for(int n=0;n<2;n++){
  V p={lavaCenter(n,41),41};
  game.player=p+V{-5,2};game.time=2.7f;
  captures&=photo("Lawa-"+std::to_string(n)+".png",screen(p),670,420);
 }
 for(int n=0;n<4;n++){
  V p=caldera_rifts::sites[n].center;
  game.player=p+V{-4,2};
  captures&=photo("Szczelina-"+std::to_string(n)+".png",screen(p),578,364);
 }
 game.player=VolcanoBossHome+V{3,-3};
 game.enemies={game.makeEnemy(VolcanoBossId,VolcanoBossType,VolcanoBossHome)};
 auto& e=game.enemies.front();
 constexpr int lap=96,hit=24;
 const auto center=screen(VolcanoBossHome);
 for(int i=0;i<lap+hit;i++){
  const float angle=2*PI*std::min(i,lap)/lap;
  const float walk=std::min(1.f,float(i)/lap);
  e.pos=VolcanoBossHome+V{(std::sin(angle)-std::cos(angle))*.69f,
                          (-std::cos(angle)-std::sin(angle))*.69f};
  e.animation=state;
  e.animation.facingAngle=e.animation.targetAngle=std::atan2(std::sin(angle)*ActorGroundSquash,std::cos(angle));
  e.animation.direction=directionAtScreenAngle(e.animation.facingAngle);
  e.animation.phase=std::fmod(walk*6,1.f);
  e.animation.moveBlend=std::clamp((lap+4-i)*.25f,0.f,1.f);
  game.time=i/24.f;
  if(i>=lap){
   const float phase=(i-lap+.5f)/hit;
   e.windup=std::max(0.f,1-phase/.45f)*meleeWindup(e.type);
   e.strike=phase<.45f?0.f:(1-phase)/.55f*meleeRecovery(e.type);
   e.varkhorPunch.arm=5;e.varkhorPunch.target=e.pos+V{1.4f,-1.4f};
  }
  captures&=photo("Varkhor-"+std::to_string(1000+i)+".png",{center.x,center.y-90},316,284);
 }
 // Inspect the opposite fist at contact and the mantle during an eruption.
 e.pos=VolcanoBossHome;
 for(int i=0;i<8;i++){
  const float a=PI*(i%4+.5f)*.5f;
  e.animation.facingAngle=e.animation.targetAngle=std::atan2(std::sin(a)*ActorGroundSquash,std::cos(a));
  e.animation.direction=directionAtScreenAngle(e.animation.facingAngle);
  const V aim{std::cos(a)+std::sin(a),std::sin(a)-std::cos(a)};
  e.varkhorPunch={e.pos+aim*1.4f,aim.x<aim.y?4:5};
  e.windup=0;
  e.strike=i<4?meleeRecovery(e.type):0.f;
  e.eruptionWindup=i<4?0.f:VarkhorFirstFissure-.42f*VarkhorEruptionGesture;
  captures&=photo("Cuirass-"+std::to_string(i)+".png",{center.x,center.y-90},316,284);
 }
 log<<"Render Caldera with PNG readback seconds: "<<GetTime()-start<<'\n';
 check(captures,"gameplay views of both lava channels, four fissures and Varkhor");
}
