#pragma once
#include "sprint_qa.hpp"
#include "fallen_qa.hpp"
#include <set>

struct LeechReviewStep {
 float phase=0.f,heading=0.f;
 ActorFacing point{};
 marsh_leech::Grip grip{};

 void step(int frame,int frames){
  const float angle=frame*(2.f*PI/frames);
  const float nextPhase=std::fmod(frame*(7.f/frames),1.f);
  const float nextHeading=std::atan2(ActorGroundSquash*std::sin(angle),std::cos(angle));
  const float radius=7.f*MarshLeechCrawlCycle/(2.f*PI);
  const ActorFacing next{radius*std::sin(angle),-ActorGroundSquash*radius*std::cos(angle)};
  marsh_leech::advance(grip,phase,nextPhase,heading,nextHeading,{next.x-point.x,next.y-point.y},true,4.f/frames);
  phase=nextPhase;heading=nextHeading;point=next;
 }

 marsh_leech::Spine spine()const{
  const auto axis=actorFacing(heading);
  return marsh_leech::follow(grip,phase,std::atan2(axis.y,axis.x));
 }

 ActorFacing anchor(ActorFacing local)const{
  return {point.x+grip.offset.x+local.x,point.y+grip.offset.y+local.y};
 }
};

inline AnimationState keeperFrontMotion(float phase,bool walking){
 AnimationState motion{};
 motion.direction=Direction::S;
 motion.facingInitialized=motion.motionInitialized=true;
 motion.facingAngle=motion.targetAngle=PI*.5f;
 motion.phase=phase;
 motion.moving=walking;
 motion.moveBlend=walking?1.f:0.f;
 return motion;
}

inline void stepKeeperSide(Enemy& actor,int screenSide,float dt,float pace=1.f){
 const float dx=screenSide*enemySpeed(BellKeeper)*pace*dt*.70710678f;
 const V movement{dx,-dx};
 actor.pos=actor.pos+movement;
 desert_motion::advance(actor.animation,movement.x,movement.y,dt,true,BellKeeperWalkCycle,
                        BellKeeperTurnRate,TurnPlane::Ground);
}

struct KeeperBellReading {float angle,hook,rim;};
inline KeeperBellReading keeperBellReading(const Enemy& actor){
 const auto pose=marsh_art::actorFrame(actor);
 const auto mesh=marsh_art::buildSurface(pose);
 const auto bell=marsh_art::keeper::bellPose(pose,mesh);
 const auto chest=marsh_art::keeper::pointOnBody(mesh,{102.f,bell.socket.y});
 const float hook=bell.anchor.x-chest.x;
 return {bell.fromFront,hook,hook+marsh_art::keeper::rotate({0.f,23.f},bell.angle).x};
}

template<class Check>
void verifyKeeperBellPaint(Check check,std::ostream& report){
 using namespace marsh_art;
 const auto target=LoadRenderTexture(224,208);
 if(!target.id){check(false,"keeper bell material test has a render target");return;}
 const Vector2 origin{112.f,176.f};
 const auto project=[&](Vector2 v){return Vector2{origin.x+v.x,origin.y+v.y};};
 const ActorFrame pose{3,32,clips::Walk,0,0,0,0,0};
 const auto mesh=buildSurface(pose);
 const auto capture=[&](bool showBell,Texture2D other={}){
  const auto bell=keeper::bellPose(pose,mesh);
  const auto anchor=project(bell.anchor);
  BeginTextureMode(target);ClearBackground(BLANK);
  beginInk(pose,0,{anchor.x,anchor.y,bell.angle,showBell?1.f:0.f},{bell.heading,1.f,bell.opening},
           bell.cloak);
  if(other.id)SetShaderValueTexture(bodyInk,inkBell,other);
  drawSurface(pose,mesh,WHITE,project);
  EndShaderMode();EndTextureMode();
  Image pixels=LoadImageFromTexture(target.texture);ImageFlipVertical(&pixels);
  return pixels;
 };
 const Image coat=capture(false),painted=capture(true),wrong=capture(true,keeper::footInk);
 const bool same=coat.data&&wrong.data&&
                 !std::memcmp(coat.data,wrong.data,GetPixelDataSize(coat.width,coat.height,coat.format));
 check(keeper::footInk.id&&same,"an unrelated texture bound to the bell sampler leaves no patch on the cloak");
 int visibleBronze=0,brightGold=0;
 if(coat.data&&painted.data){
  const auto bell=keeper::bellPose(pose,mesh);
  const auto anchor=project(bell.anchor);
  for(int y=int(anchor.y)-6;y<int(anchor.y)+36;y++)for(int x=int(anchor.x)-18;x<int(anchor.x)+18;x++){
   const Vector2 sample{x+.5f-origin.x,y+.5f-origin.y};
   if(keeper::bellAlpha(bell,sample)<.95f)continue;
   const auto before=GetImageColor(coat,x,y),after=GetImageColor(painted,x,y);
   const int difference=std::abs(int(after.r)-before.r)+std::abs(int(after.g)-before.g)+std::abs(int(after.b)-before.b);
   if(after.a>250&&difference>24)visibleBronze++;
   if(after.r>=158&&after.r>after.g+21&&after.g>after.b+20)brightGold++;
  }
 }
 report<<"Keeper front-facing bell pixels distinct from the cloak / bright gold: "<<visibleBronze<<" / "<<brightGold<<'\n';
 check(visibleBronze>115&&brightGold<=visibleBronze/12,
       "keeper's weathered shell stays readable over the cloak with restrained highlights");
 for(Image image:{coat,painted,wrong})UnloadImage(image);
 UnloadRenderTexture(target);
}

template<class Check>
void verifyMarshFalls(Check check,std::ostream& report){
 using namespace marsh_art;
 float toadScale=0.f,leechDrop=100.f,wispDrop=100.f,wispSpread=100.f,kneeDrop=100.f;
 float endDrift=0.f,foreSpread=100.f,hindSpread=100.f,padDrift=0.f;
 int exposedPads=0,checkedPads=0;
 const auto span=[](Vector2 a,Vector2 b){return std::hypot(a.x-b.x,a.y-b.y);};
 for(int bearing=0;bearing<Facings;bearing+=4){
  ActorFrame frog{0,bearing,clips::Death,0,.2f,0.f,0.f,0.f};
  const auto standing=buildSurface(frog);
  frog.phase=1.f;
  for(int side:{-1,1}){
   frog.fallSide=side;
   const auto low=buildSurface(frog);
   for(int row=2;row<=7;row++)for(int col=3;col<=8;col++){
    const int i=row*Side+col,j=i+Side+1;
    toadScale=std::max(toadScale,std::abs(span(low.vertex[i],low.vertex[j])/span(standing.vertex[i],standing.vertex[j])-1.f));
   }
   if(toad::frontDorsal&&toad::hindDorsal){
    const float yaw=(bearing+frog.residual)*2.f*PI/Facings;
    const float c=std::cos(yaw),s=std::sin(yaw);
    if(std::abs(s)>.95f){
     auto rest=frog;rest.phase=0.f;
     auto settled=frog;settled.phase=.985f;
     const auto still=buildSurface(settled);
     const auto verifyPads=[&](const auto& legs,float& spread){
      const auto before=legs(rest,standing),after=legs(frog,low),quiet=legs(settled,still);
      const auto gap=[&](const auto& p){
       const auto a=p[0].sole,b=p[1].sole;
       return std::abs((a.x-b.x)*s-(a.y-b.y)*c/ActorGroundSquash);
      };
      spread=std::min(spread,gap(after)-gap(before));
      for(int i=0;i<2;i++){
       const auto& leg=after[i];
       padDrift=std::max(padDrift,span(quiet[i].sole,leg.sole));
       bool visible=false;
       for(float x:{-4.f,0.f,4.f})for(float y:{5.f,8.f,11.f}){
        const auto a=leg.palmAcross,b=leg.palmAlong,origin=leg.at[2];
        const Vector2 point{origin.x+x*a.x+y*b.x,origin.y+x*a.y+y*b.y};
        visible|=toad::coverage(leg,2,point)>.27f&&!hitBody(frog,low,point);
       }
       checkedPads++;
       exposedPads+=visible;
      }
     };
     verifyPads(toad::frontLegs,foreSpread);
     verifyPads(toad::legs,hindSpread);
    }
   }
  }
  if(leech::ready()){
   auto body=leech::pose(bearing+.2f,0.f,0.f);
   const auto live=body;
   leech::settle(body,bearing+.2f,1.f,1.f);
   for(int i=0;i<leech::Parts;i++)if(leech::parts[i].segment==marsh_leech::Rings)
    leechDrop=std::min(leechDrop,body[i].y-live[i].y);
  }
  ActorFrame wisp{2,bearing,clips::Death,0,.2f,0.f,0.f,0.f};
  const auto high=buildSurface(wisp);
  wisp.phase=1.f;
  const auto folded=buildSurface(wisp);
  wispDrop=std::min(wispDrop,folded.light.y-high.light.y);
  const int left=11*Side+3,right=11*Side+9;
  wispSpread=std::min(wispSpread,(folded.vertex[right].x-folded.vertex[left].x)-
                                (high.vertex[right].x-high.vertex[left].x));
  ActorFrame boss{3,bearing,clips::Death,0,0.f,0.f,0.f,0.f};
  const auto erect=buildSurface(boss);
  boss.phase=.25f;
  const auto knees=buildSurface(boss);
  kneeDrop=std::min(kneeDrop,keeper::pointOnBody(knees,{102.f,55.f},3).y-keeper::pointOnBody(erect,{102.f,55.f},3).y);
  for(auto pose:{frog,wisp,boss}){
   pose.phase=.985f;
   const auto settled=buildSurface(pose);
   pose.phase=1.f;
   const auto corpse=buildSurface(pose);
   for(int i=0;i<Vertices;i++)endDrift=std::max(endDrift,span(settled.vertex[i],corpse.vertex[i]));
  }
 }
 report<<"Marsh fall torso scale drift / leech mouth drop / wisp sink and spread / keeper knee drop: "
       <<toadScale<<" / "<<leechDrop<<" / "<<wispDrop<<" "<<wispSpread<<" / "<<kneeDrop<<'\n';
 check(toad::limbInk.id&&toad::frontInk.id&&toadScale<.001f,"toad falls with its original torso thickness and articulated paws");
 report<<"Toad lateral forepaw / hind paw gain, exposed settled pads, settled drift: "
       <<foreSpread<<" / "<<hindSpread<<" px, "<<exposedPads<<'/'<<checkedPads<<" / "<<padDrift<<" px\n";
 check(checkedPads>0&&foreSpread>15.f&&hindSpread>15.f&&exposedPads==checkedPads&&padDrift<.1f,
       "toad spreads both pairs past its torso and leaves the pads in place at contact");
 check(leech::ready()&&leechDrop>4.5f,"leech lowers the painted mouth toward the peat in every direction");
 check(wispDrop>24.f&&wispSpread>27.f,"wisp sinks onto the outward-splayed ends of its tendrils");
 check(kneeDrop>8.f,"keeper drops into its knees before tipping over");
 check(endDrift<.4f,"marsh fall poses are stable at the grounded corpse frame");
}

template<class Check>
void verifyMarshActors(Check check,std::ostream& report,const fs::path& keeperPlates={}){
 bool walk=true,attack=true,hurt=true,death=true,turn=true,still=true;
 for(int type=PeatToad;type<=BellKeeper;type++){
  const auto species=type-PeatToad;
  Enemy e{};e.type=type;e.alive=true;
  e.animation.moving=true;e.animation.moveBlend=1.f;e.animation.phase=.5f;
  auto frame=marsh_art::actorFrame(e);
  walk&=frame.species==species&&frame.clip==marsh_actor_frames::Walk&&frame.frame>0;
  e.windup=meleeWindup(type)*.5f;
  frame=marsh_art::actorFrame(e);
  attack&=frame.clip==marsh_actor_frames::Attack&&frame.frame>0;
  e.windup=0;e.flash=enemyHitRecovery(type)*.5f;
  frame=marsh_art::actorFrame(e);
  hurt&=frame.clip==marsh_actor_frames::Hurt&&frame.frame>0;
  e.alive=false;e.flash=0;
  const auto falling=marsh_art::actorFrame(e,.35f),resting=marsh_art::actorFrame(e,1.f);
  death&=falling.clip==marsh_actor_frames::Death&&resting.clip==falling.clip&&resting.frame>falling.frame;
  // Probe on both sides of the eastern wrap as well as between each pair of cels.
  for(int bearing=0;bearing<marsh_art::Facings;bearing++){
   const float angle=(bearing+.375f)*2*PI/marsh_art::Facings;
   const float projected=std::atan2(std::sin(angle)*ActorGroundSquash,std::cos(angle));
   e.alive=true;e.animation.facingInitialized=true;e.animation.facingAngle=projected;
   const auto pose=marsh_art::actorFrame(e);
   turn&=pose.bearing==bearing&&std::abs(pose.residual-.375f)<.001f;
   e.alive=false;e.deathMotion=e.animation;e.animation.facingAngle+=PI/2;
   const auto body=marsh_art::actorFrame(e,1.f);
   still&=body.bearing==pose.bearing&&std::abs(body.residual-pose.residual)<.001f&&body.frame==marsh_actor_frames::Frames-1;
  }
 }
 check(marsh_art::ready(),"all marsh directional paintings and deformation data are resident");
 if(marsh_art::ready()){
  verifyMarshFalls(check,report);
  verifyKeeperBellPaint(check,report);
 }
 if(marsh_art::ready()&&marsh_art::leech::ready()){
  using namespace marsh_art;
  const auto rest=leech::pose(0.f,0.f,0.f);
  auto loaded=rest,striking=rest;
  leech::bite(loaded,0.f,.36f);
  leech::bite(striking,0.f,.50f);
  int mouth=0,tail=0;
  for(int i=0;i<leech::Parts;i++){
   if(leech::parts[i].segment==marsh_leech::Rings)mouth=i;
   if(leech::parts[i].segment==marsh_leech::Rings-1)tail=i;
  }
  check(rest[mouth].x-loaded[mouth].x>40.f&&striking[mouth].x-rest[mouth].x>17.f&&
        std::abs(loaded[tail].x-rest[tail].x)<.001f,
        "leech gathers its mouth toward a planted tail and extends past its resting reach");
  const auto rightArm=[](const auto& arms){
   return arms.front().side<0?arms.front():arms.back();
  };
  const auto profileArm=[&](int bearing,float phase){
   const ActorFrame p{3,bearing,clips::Attack,0,0.f,phase,0.f,0.f,{},true};
   return rightArm(keeper::sleeves(p,buildSurface(p)));
  };
  bool forward=true;
  for(int facing:{0,Facings/2})for(int i=24;i<=90;i++){
   const float sign=facing==0?1.f:-1.f;
   const auto arm=profileArm(facing,i/180.f);
   forward&=sign*(arm.elbow.x-arm.shoulder.x)>8.f;
  }
  const auto chamber=profileArm(0,melee_data::KeeperStrikeSwingStart),impact=profileArm(0,.50f);
  check(forward&&chamber.cuff.y<-135.f&&
        impact.cuff.y>chamber.cuff.y+55.f&&impact.cuff.x>impact.shoulder.x+27.f,
        "keeper lifts the striking sleeve forward in both profiles and strikes down from above the hood");
  const auto elbowBend=[](const keeper::Sleeve& arm){
   const Vector2 upper{arm.elbow.x-arm.shoulder.x,arm.elbow.y-arm.shoulder.y};
   const Vector2 lower{arm.cuff.x-arm.elbow.x,arm.cuff.y-arm.elbow.y};
   return std::atan2(upper.x*lower.y-upper.y*lower.x,upper.x*lower.x+upper.y*lower.y)*180.f/PI;
  };
  float largestImpactBend=0.f,minSwingLength=1000.f,largestWristError=0.f,profileBend=180.f;
  float maxReverseBend=0.f,maxElbowFold=0.f;
  for(int bearing=0;bearing<Facings;bearing++){
   const float yaw=bearing*(2.f*PI/Facings);
   const float raised=elbowBend(profileArm(bearing,melee_data::KeeperStrikeSwingStart));
   for(float phase:{.469f,.474f,.480f,.486f,.489f,.492f,.495f,.498f,.50f,.532f}){
    const auto arm=profileArm(bearing,phase);
    const Vector2 upper{arm.elbow.x-arm.shoulder.x,arm.elbow.y-arm.shoulder.y};
    const Vector2 lower{arm.cuff.x-arm.elbow.x,arm.cuff.y-arm.elbow.y};
    const float upperLength=std::hypot(upper.x,upper.y),lowerLength=std::hypot(lower.x,lower.y);
    minSwingLength=std::min({minSwingLength,upperLength,lowerLength});
    const float bend=elbowBend(arm);
    if(std::abs(raised)>7.f)maxReverseBend=std::max(maxReverseBend,-std::copysign(1.f,raised)*bend);
    maxElbowFold=std::max(maxElbowFold,std::abs(bend)-std::abs(raised));
    if(phase<.50f)continue;
    largestImpactBend=std::max(largestImpactBend,std::abs(bend));
    if(bearing==0||bearing==64)profileBend=std::min(profileBend,std::abs(bend));
    const auto wrist=keeper::impactWrist(arm.width,std::cos(yaw),std::sin(yaw),-1);
    largestWristError=std::max(largestWristError,
       std::hypot(arm.cuff.x-arm.shoulder.x-wrist.x,arm.cuff.y-arm.shoulder.y-wrist.y));
   }
  }
  report<<"Keeper elbow at impact, minimum link through downswing, wrist target error: "
        <<largestImpactBend<<" degrees / "<<minSwingLength<<" px / "<<largestWristError<<" px\n";
  check(largestImpactBend<35.f&&largestWristError<.05f,
        "keeper arrives on the fist target with a shallow bend instead of a reversed forearm in every facing");
  report<<"Keeper downswing maximum reverse bend / additional fold: "
        <<maxReverseBend<<" / "<<maxElbowFold<<" degrees\n";
  check(maxReverseBend<1.f&&maxElbowFold<5.f&&minSwingLength>16.f,
        "keeper opens the elbow along one arc and keeps both painted links through the downswing");
  const float restingHeight=profileArm(0,0.f).shoulder.y;
  const float contactDrop=impact.shoulder.y-restingHeight;
  const float loadedDrop=profileArm(0,.56f).shoulder.y-restingHeight;
  const float lateDrop=profileArm(0,.66f).shoulder.y-restingHeight;
  float footSlip=0.f;
  for(int bearing:{0,7,32,64,72,96}){
   ActorFrame p{3,bearing,clips::Attack,0,0.f,0.f,0.f,0.f,{},true};
   const auto rest=marsh_art::supports(p);
   for(float phase:{.474f,.50f,.56f,.66f}){
    p.phase=phase;
    const auto planted=marsh_art::supports(p);
    for(int side=0;side<2;side++)
     footSlip=std::max(footSlip,std::hypot(planted[side].x-rest[side].x,planted[side].y-rest[side].y));
   }
  }
  report<<"Keeper loaded posture, side bend / shoulder drop at hit and hold / foot drift: "
        <<profileBend<<" / "<<contactDrop<<" / "<<loadedDrop<<" / "<<footSlip<<'\n';
  check(profileBend>10.f,"keeper stops its fist with a soft elbow in the profiles instead of locking the arm");
  check(contactDrop>8.f&&loadedDrop>contactDrop&&lateDrop>4.f&&lateDrop<loadedDrop&&footSlip<.05f,
        "keeper settles into its planted feet at contact and releases the shoulder load gradually");
  float coatScaleDrift=0.f,shinScaleDrift=0.f,plantedDrift=0.f;
  int rootedShins=0,checkedShins=0;
  const auto length=[](const Surface& mesh,int a,int b){
   return std::hypot(mesh.vertex[a].x-mesh.vertex[b].x,mesh.vertex[a].y-mesh.vertex[b].y);
  };
  for(int bearing=0;bearing<Facings;bearing++)for(float residual:{-.33f,.33f}){
   ActorFrame p{3,bearing,clips::Attack,0,residual,0.f,0.f,0.f,{},true};
   const auto rest=buildSurface(p);
   const auto planted=keeper::legs(p,rest);
   for(float phase:{.14f,.474f,.489f,.50f,.54f,.56f,.60f,.66f,.78f,.93f}){
    p.phase=phase;
    const auto lean=buildSurface(p);
    for(int row=0;row<Divisions;row++)for(int col=0;col<Divisions;col++){
     const int a=row*Side+col,b=a+1,c=a+Side,d=c+1;
     for(int to:{b,c,d})
      coatScaleDrift=std::max(coatScaleDrift,std::abs(length(lean,a,to)/length(rest,a,to)-1.f));
    }
    const auto legs=keeper::legs(p,lean);
    for(int i=0;i<2;i++){
     const auto& leg=legs[i];
     shinScaleDrift=std::max(shinScaleDrift,std::abs(leg.shinLength-planted[i].shinLength));
     plantedDrift=std::max(plantedDrift,std::hypot(leg.ground.x-planted[i].ground.x,leg.ground.y-planted[i].ground.y));
     const auto inset=keeper::rotate({0.f,-23.f*leg.shinLength},leg.shinAngle);
     const Vector2 seam{leg.ankle.x+inset.x,leg.ankle.y+inset.y};
     checkedShins++;
     rootedShins+=hitBody(p,lean,seam)&&keeper::coverage(leg,0,seam)>.5f;
    }
   }
  }
  report<<"Keeper whole coat scale drift / shin scale drift / planted foot drift: "
        <<coatScaleDrift<<" / "<<shinScaleDrift<<" / "<<plantedDrift<<'\n';
  check(coatScaleDrift<.001f,"keeper preserves paint proportions through the entire coat down to the hem");
  report<<"Keeper shins rooted under the rigid hem: "<<rootedShins<<" / "<<checkedShins<<'\n';
  check(shinScaleDrift<.001f&&plantedDrift<.05f&&rootedShins==checkedShins,
        "keeper keeps feet planted and rigid shins joined to the coat during the punch");
  int plantedRoots=0,rootSamples=0;
  for(int bearing=0;bearing<Facings;bearing+=2)for(int i=0;i<=48;i++){
   const ActorFrame p{3,bearing,clips::Attack,0,.27f,i/48.f,0.f,0.f,{},true};
   const auto mesh=buildSurface(p);
   const auto arm=rightArm(keeper::sleeves(p,mesh));
   const float across=std::cos((bearing+p.residual)*(2.f*PI/Facings));
   const ActorFrame neutral{3,bearing,clips::Walk,0,p.residual,0.f,0.f,0.f};
   const auto point=keeper::pointOnBody(mesh,keeper::sleeveSocket(neutral,-1,across));
   const bool fixed=std::hypot(arm.shoulder.x-point.x,arm.shoulder.y-point.y)<.01f;
   const bool joined=hitBody(p,mesh,arm.shoulder)&&keeper::coverage(arm,0,arm.shoulder)>.6f&&
                     keeper::coverage(arm,0,arm.elbow)>.6f&&keeper::coverage(arm,1,arm.elbow)>.6f;
   rootSamples++;
   plantedRoots+=fixed&&joined;
  }
  report<<"Keeper shoulder pinned to the mantle and linked through the elbow: "
        <<plantedRoots<<" / "<<rootSamples<<'\n';
  check(plantedRoots==rootSamples,"keeper keeps a fixed painted shoulder socket from the first to the last attack pose");
  float elbowStep=0.f,wristStep=0.f;
  for(int bearing:{0,7,16,22,32,48,55,64,80,96,112,Facings-9}){
   auto previous=profileArm(bearing,0.f);
   const float windupTicks=60.f*meleeWindup(BellKeeper),recoveryTicks=60.f*meleeRecovery(BellKeeper);
   for(int tick=1;tick<=int(std::ceil(windupTicks+recoveryTicks));tick++){
    const float linear=tick<=windupTicks?.5f*tick/windupTicks:.5f+.5f*(tick-windupTicks)/recoveryTicks;
    const float phase=keeperPlayback(std::min(1.f,linear));
    const auto arm=profileArm(bearing,phase);
    elbowStep=std::max(elbowStep,std::hypot(arm.elbow.x-previous.elbow.x,arm.elbow.y-previous.elbow.y));
    wristStep=std::max(wristStep,std::hypot(arm.cuff.x-previous.cuff.x,arm.cuff.y-previous.cuff.y));
    previous=arm;
   }
  }
  report<<"Keeper widest per-tick elbow and wrist moves: "<<elbowStep<<" / "<<wristStep<<'\n';
  check(elbowStep<21.f&&wristStep<30.f,"keeper elbow and wrist follow a continuous arc through lift, contact and return");
  bool lowersAlongFlank=true,settlesAtRest=true;
  for(int bearing:{0,7,22,32,48,64,80,96,112,Facings-9}){
   const float yaw=bearing*(2.f*PI/Facings);
   const float side=keeper::strikeSide(std::cos(yaw),std::sin(yaw));
   const ActorFrame idle{3,bearing,clips::Walk,0,0.f,0.f,0.f,0.f};
   const auto rest=rightArm(keeper::sleeves(idle,buildSurface(idle)));
   const auto arm=profileArm(bearing,.990f);
   settlesAtRest&=std::hypot(arm.elbow.x-rest.elbow.x,arm.elbow.y-rest.elbow.y)<.3f&&
                  std::hypot(arm.cuff.x-rest.cuff.x,arm.cuff.y-rest.cuff.y)<.3f;
   if(std::abs(side)<.32f)continue;
   float previous=100.f;
   for(float phase:{.69f,.77f,.85f,.91f}){
    const auto moving=profileArm(bearing,phase);
    const float baseline=rest.elbow.x-rest.shoulder.x;
    const float distance=std::copysign(1.f,side)*(moving.elbow.x-moving.shoulder.x-baseline);
    lowersAlongFlank&=distance>2.f&&distance<previous&&moving.elbow.y-moving.shoulder.y>19.f;
    previous=distance;
   }
  }
  check(lowersAlongFlank,"keeper lowers the elbow on the striking side before bringing the arm in at the hip");
  check(settlesAtRest,"keeper shoulder, elbow and wrist reach the resting pose before the attack ends");
  float largestRecoveryElbow=0.f,largestRecoveryWrist=0.f;
  const float recoveryTicks=60.f*meleeRecovery(BellKeeper);
  for(int bearing=0;bearing<Facings;bearing++){
   auto previous=profileArm(bearing,.50f);
   for(int tick=1;tick<=int(std::ceil(recoveryTicks));tick++){
    const auto arm=profileArm(bearing,keeperPlayback(std::min(1.f,.50f+.50f*tick/recoveryTicks)));
    largestRecoveryElbow=std::max(largestRecoveryElbow,std::hypot(arm.elbow.x-previous.elbow.x,arm.elbow.y-previous.elbow.y));
    largestRecoveryWrist=std::max(largestRecoveryWrist,std::hypot(arm.cuff.x-previous.cuff.x,arm.cuff.y-previous.cuff.y));
    previous=arm;
   }
  }
  report<<"Keeper recovery per-tick maxima in all facings, elbow / wrist: "
        <<largestRecoveryElbow<<" / "<<largestRecoveryWrist<<'\n';
  check(largestRecoveryElbow<21.f&&largestRecoveryWrist<30.f,
        "keeper recovery arcs cannot flip the elbow or wrist between consecutive frames in any facing");
  Enemy keeper{};keeper.type=BellKeeper;
  keeper.windup=.104f*meleeWindup(keeper.type);
  const auto beforeImpact=actorFrame(keeper);
  keeper.windup=0.f;keeper.strike=meleeRecovery(keeper.type);
  const auto atImpact=actorFrame(keeper);
  check(beforeImpact.melee&&beforeImpact.phase>.490f&&beforeImpact.phase<.494f&&
        atImpact.melee&&std::abs(atImpact.phase-.50f)<.0001f&&meleeWindup(keeper.type)*.104f>.11f,
        "keeper's raised fist has over a tenth of a second to descend before damage is applied");
  {
   const auto target=LoadRenderTexture(248,272);
   const auto project=[](Vector2 v){return Vector2{124.f+v.x,238.f+v.y};};
   const auto same=[](Color a,Color b){
    return std::abs(int(a.r)-b.r)<=4&&std::abs(int(a.g)-b.g)<=4&&std::abs(int(a.b)-b.b)<=4;
   };
   const auto paintAt=[](Image image,Vector2 point){
    const float sx=point.x-.5f,sy=point.y-.5f;
    const int x=int(sx),y=int(sy);
    const auto a=GetImageColor(image,x,y),b=GetImageColor(image,x+1,y);
    const auto c=GetImageColor(image,x,y+1),d=GetImageColor(image,x+1,y+1);
    const auto sample=[&](float v,float w,float z,float u){
     return interpolate(interpolate(v,w,sx-x),interpolate(z,u,sx-x),sy-y);
    };
    const auto gray=[](Color ink){return .2126f*ink.r+.7152f*ink.g+.0722f*ink.b;};
    return Vector2{sample(gray(a),gray(b),gray(c),gray(d)),sample(a.a,b.a,c.a,d.a)};
   };
   const auto snapshot=[&](const auto& draw){
    BeginTextureMode(target);ClearBackground(BLANK);
    native_world::beginSourceOver();
    draw();
    EndBlendMode();EndTextureMode();
    Image image=LoadImageFromTexture(target.texture);ImageFlipVertical(&image);
    return image;
   };
   const auto savePlate=[&](Image image,const char* layer,int frame){
    // The world blend gives premultiplied RGB. PNG stores straight alpha.
    auto* pixels=static_cast<Color*>(image.data);
    for(int i=0;i<image.width*image.height;i++){
     auto& pixel=pixels[i];
     if(!pixel.a||pixel.a==255)continue;
     const auto straight=[&](int value){return std::min(255,(value*255+pixel.a/2)/pixel.a);};
     pixel.r=straight(pixel.r);pixel.g=straight(pixel.g);pixel.b=straight(pixel.b);
    }
    return ExportImage(image,(keeperPlates/layer/TextFormat("%03d.png",frame)).string().c_str());
   };
   if(!keeperPlates.empty()){
    fs::create_directories(keeperPlates/"tulow-i-dzwon");
    fs::create_directories(keeperPlates/"ramie");
   }
   bool attached=target.id!=0,visible=attached,saved=attached;
   bool matchedStart=attached,matchedEnd=attached,brushStaysLocal=attached;
   int startPixels=0,endPixels=0,liftingMoss=0,settlingMoss=0,uncoveredEdge=0,coveredEdge=0;
   int visibleShoulder=0,shoulderSamples=0;
   int sleevePixels=0,coatPixels=0,bronzePixels=0,sleeveHidden=0,coatHidden=0,bronzeHidden=0;
   int coatDetailSamples=0;
   float restDetail=0.f,contactDetail=0.f;
   const float windup=meleeWindup(BellKeeper),recovery=meleeRecovery(BellKeeper);
   const int samples=1+int(std::ceil(30.f*(windup+recovery)));
   const int contactFrame=int(std::ceil(30.f*windup));
   if(target.id)for(int bearing:{0,7,16,22,32,48,55,64,80,96,112,Facings-9})
    for(int frame=0;frame<samples;frame++){
     const float time=frame/30.f;
     const float linear=time<windup?.5f*time/windup:.5f+.5f*(time-windup)/recovery;
     const float phase=keeperPlayback(std::min(1.f,linear));
     const ActorFrame p{3,bearing,clips::Attack,0,0.f,phase,0.f,0.f,{},true};
     const auto mesh=buildSurface(p);
     const auto arm=rightArm(keeper::sleeves(p,mesh));
     if(phase>=.14f&&phase<=.56f)
      attached&=hitBody(p,mesh,arm.shoulder)&&keeper::coverage(arm,0,arm.shoulder)>.6f&&
                keeper::coverage(arm,0,arm.elbow)>.6f&&keeper::coverage(arm,1,arm.elbow)>.6f;
     const auto bell=keeper::bellPose(p,mesh);
     const auto lamp=project(bell.anchor);
     const auto lifting=keeperMantle(phase);
     const auto paintBody=[&](Vector2 brush){
      const float yaw=bearing*(2.f*PI/Facings),across=std::cos(yaw);
      const auto root=keeper::sleeveSocket(p,-1,across);
      beginInk(p,0,{lamp.x,lamp.y,bell.angle,1.f},
               {bell.heading,1.f,bell.opening},bell.cloak,
               0,{0.f,0.f,root.x,root.y},brush);
      drawSurface(p,mesh,WHITE,project);EndShaderMode();
     };
     Image sleeve=snapshot([&]{drawStrikeSleeve(arm,WHITE,0,project);});
     Image formed=snapshot([&]{drawLayers(p,mesh,WHITE,0,project);});
     Image body=snapshot([&]{paintBody({});});
     if(frame==contactFrame){
      ActorFrame idle=p;idle.phase=0.f;
      const auto rest=buildSurface(idle);
      const auto coat=[&](const ActorFrame& pose,const Surface& shape){
       return snapshot([&]{
        beginInk(pose,0,{},{},{});
        drawSurface(pose,shape,WHITE,project);EndShaderMode();
       });
      };
      const Image before=coat(idle,rest),after=coat(p,mesh);
      for(float y=97.f;y<=132.f;y+=3.f)for(float x=52.f;x<=151.f;x+=3.f){
       const auto color=[&](Image image,const Surface& shape,Vector2 uv){
        return paintAt(image,project(keeper::pointOnBody(shape,uv)));
       };
       const auto a=color(before,rest,{x,y}),b=color(after,mesh,{x,y});
       for(Vector2 uv:{Vector2{x+3.f,y},Vector2{x,y+3.f}}){
        const auto c=color(before,rest,uv),d=color(after,mesh,uv);
        if(std::min({a.y,b.y,c.y,d.y})<250.f)continue;
        restDetail+=std::abs(a.x-c.x);
        contactDetail+=std::abs(b.x-d.x);
        coatDetailSamples++;
       }
      }
      UnloadImage(before);UnloadImage(after);
     }
     if(frame==0||frame==samples-1){
      auto& matches=frame==0?matchedStart:matchedEnd;
      auto& pixels=frame==0?startPixels:endPixels;
      ActorFrame idle=p;idle.clip=clips::Walk;idle.melee=false;idle.phase=0.f;
      const auto restingMesh=buildSurface(idle);
      Image rest=snapshot([&]{drawLayers(idle,restingMesh,WHITE,0,project);});
      for(int y=0;y<rest.height;y++)for(int x=0;x<rest.width;x++){
       const auto a=GetImageColor(rest,x,y),b=GetImageColor(formed,x,y);
       matches&=a.a==b.a&&same(a,b);
       pixels+=a.a>240;
      }
      UnloadImage(rest);
     }
     const bool settling=phase>.65f;
     if(bearing==7&&lifting.brush_moss>(settling?.48f:.85f)){
      auto& moved=settling?settlingMoss:liftingMoss;
      const float yaw=bearing*(2.f*PI/Facings);
      const auto root=project(arm.shoulder);
      Image swept=snapshot([&]{paintBody(keeper::mossBrush(std::cos(yaw),std::sin(yaw),lifting.brush_moss));});
      for(int y=0;y<swept.height;y++)for(int x=0;x<swept.width;x++){
       const auto a=GetImageColor(body,x,y),b=GetImageColor(swept,x,y);
       const float r=std::hypot(x+.5f-root.x,y+.5f-root.y);
       brushStaysLocal&=a.a==b.a&&(r<44.f||same(a,b));
       moved+=a.a>250&&b.a>250&&!same(a,b);
      }
      UnloadImage(swept);
     }
     const auto hand=project(arm.cuff);
     if(phase>=.55f&&lifting.expose_sleeve>=1.f){
      const auto shoulder=project(arm.shoulder);
      const float radius=melee_data::KeeperStrikeShoulderShade[1];
      const int pad=int(std::ceil(radius));
      for(int y=int(shoulder.y)-pad;y<=int(shoulder.y)+pad;y++)
       for(int x=int(shoulder.x)-pad;x<=int(shoulder.x)+pad;x++){
        if(std::hypot(x+.5f-shoulder.x,y+.5f-shoulder.y)>=radius)continue;
        const Vector2 at{x+.5f-124.f,y+.5f-238.f};
        if(keeper::coverage(arm,0,at)<.99f||GetImageColor(body,x,y).a<252)continue;
        const auto ink=GetImageColor(sleeve,x,y);
        shoulderSamples++;
        visibleShoulder+=ink.a>=252&&same(ink,GetImageColor(formed,x,y));
       }
     }
     int visibleHand=0;
     for(int y=0;y<sleeve.height;y++)for(int x=0;x<sleeve.width;x++){
      const auto ink=GetImageColor(sleeve,x,y);
      if(ink.a<252)continue;
      const auto actual=GetImageColor(formed,x,y);
      const bool kept=same(ink,actual);
      if(lifting.expose_sleeve<1.f){
       const auto coat=GetImageColor(body,x,y);
       if(bearing==7&&lifting.expose_sleeve>.12f&&lifting.expose_sleeve<.85f&&
          coat.a>=252&&!kept&&!same(actual,coat))
        (settling?coveredEdge:uncoveredEdge)++;
       continue;
      }
      sleevePixels++;sleeveHidden+=!kept;
      if(kept&&std::abs(x+.5f-hand.x)<5.f&&std::abs(y+.5f-hand.y)<5.f)visibleHand++;
      if(GetImageColor(body,x,y).a<252)continue;
      const Vector2 at{x+.5f-124.f,y+.5f-238.f};
      const float metal=visibleBellAlpha(p,mesh,bell,at);
      if(metal>.9f){
       bronzePixels++;bronzeHidden+=!kept;
      }else if(metal<.01f){
       coatPixels++;coatHidden+=!kept;
      }
     }
     if(bearing<=22&&phase>=(bearing<=7?.22f:.418f)&&phase<=.492f){
      if(visibleHand<8)report<<"Keeper overhead fist obscured at "<<bearing<<", "<<phase<<": "<<visibleHand<<'\n';
      visible&=visibleHand>=8;
     }
     if(!keeperPlates.empty()&&bearing==7){
      Image under=snapshot([&]{drawLayers(p,mesh,WHITE,0,project,false);});
      Image top=snapshot([&]{
       if(lifting.expose_sleeve>0.f)drawStrikeSleeve(arm,WHITE,0,project,lifting.expose_sleeve);
      });
      saved&=savePlate(under,"tulow-i-dzwon",frame);
      saved&=savePlate(top,"ramie",frame);
      UnloadImage(under);UnloadImage(top);
     }
     UnloadImage(body);UnloadImage(sleeve);UnloadImage(formed);
    }
   if(target.id)UnloadRenderTexture(target);
   check(attached,"keeper keeps the sleeve rooted and both painted parts connected through the elbow");
   check(visible,"keeper shows the raised fist throughout the overhead guard in the near views");
   report<<"Keeper attack opening, resting pixels / displaced moss / intermediate overlap: "
         <<startPixels<<" / "<<liftingMoss<<" / "<<uncoveredEdge<<'\n';
   report<<"Keeper attack closing, resting pixels / displaced moss / intermediate overlap: "
         <<endPixels<<" / "<<settlingMoss<<" / "<<coveredEdge<<'\n';
   check(matchedStart&&startPixels>1000,"keeper's first attack frame preserves the idle shoulder and coat");
   check(brushStaysLocal&&liftingMoss>150&&settlingMoss>150,"keeper moves the moss locally while preserving coat coverage");
   check(uncoveredEdge>100,"keeper reveals the sleeve progressively while the shoulder brushes the moss aside");
   check(coveredEdge>100,"keeper gradually covers the returning sleeve as the moss settles");
   check(matchedEnd&&endPixels>1000,"keeper's last attack frame matches the idle shoulder and coat");
   const float coatContrast=contactDetail/std::max(restDetail,1.f);
   report<<"Keeper rendered lower coat contrast at contact / samples: "<<coatContrast<<" / "<<coatDetailSamples<<'\n';
   check(coatDetailSamples>1000&&coatContrast>.82f,"keeper's lower coat retains the contrast of the painted bark at contact");
   report<<"Keeper shoulder pixels above the torso before moss returns: "<<visibleShoulder<<" / "<<shoulderSamples<<'\n';
   check(shoulderSamples>1000&&visibleShoulder==shoulderSamples,
         "keeper preserves the painted shoulder in front of the torso until the mantle begins to settle");
   report<<"Keeper strike pixels visible, entire sleeve / cloak overlap / bell overlap: "
         <<sleevePixels-sleeveHidden<<" / "<<sleevePixels<<", "
         <<coatPixels-coatHidden<<" / "<<coatPixels<<", "
         <<bronzePixels-bronzeHidden<<" / "<<bronzePixels<<'\n';
   check(sleevePixels>1000&&sleeveHidden==0,"keeper keeps the visible sleeve and fist ahead of the cloak");
   check(coatPixels>100&&coatHidden==0,"keeper cloak does not mask the raised or descending arm");
   check(bronzePixels>25&&bronzeHidden==0,"keeper bell sits behind the striking arm even when opaque pixels overlap");
   if(!keeperPlates.empty())check(saved,"exported the bell and striking arm as separate frames for Blender");
  }
 }
 bool artwork=true,selection=true;
 for(int s=0;s<4;s++){
  const auto& painting=marsh_art::paintings[s];
  const int count=int(painting.views.size());
  if(count!=marsh_art::ViewCount){artwork=selection=false;continue;}
  const int w=marsh_turn_frames::CellW[s],h=marsh_turn_frames::CellH[s];
  std::set<uint64_t> drawings;
  for(int i=0;i<int(painting.pages.size());i++){
   Image image=LoadImageFromTexture(painting.pages[i].texture);
   if(!image.data||image.format!=PIXELFORMAT_UNCOMPRESSED_R8G8B8A8){
    artwork=false;if(image.data)UnloadImage(image);continue;
   }
   const auto* rgba=static_cast<const Color*>(image.data);
   for(int j=0;j<count;j++){
    const auto& rect=painting.views[j];
    if(rect.page!=i)continue;
    uint64_t hash=1469598103934665603ull;
    int solid=0;
    for(int y=0;y<h;y++)for(int x=0;x<w;x++){
     const int tx=x-rect.left,ty=y-rect.top;
     Color px{};
     if(tx>=0&&ty>=0&&tx<rect.w&&ty<rect.h){
      px=rgba[(rect.y+ty)*image.width+rect.x+tx];
      if(tx==0||ty==0||tx==rect.w-1||ty==rect.h-1)artwork&=px.a==0;
     }
     solid+=px.a>=64;
     const uint32_t visible=px.a>=32?(uint32_t(px.r)<<24|uint32_t(px.g)<<16|uint32_t(px.b)<<8|px.a):0;
     hash=(hash^visible)*1099511628211ull;
    }
    artwork&=solid>=100;
    drawings.insert(hash);
    // Points immediately on either side of the centre use the same exposure.
    for(const float fraction:{-.45f,.45f}){
     Enemy e{};e.type=PeatToad+s;e.alive=true;e.animation.facingInitialized=true;
     const float angle=(j+fraction)*2*PI/count;
     e.animation.facingAngle=std::atan2(std::sin(angle)*ActorGroundSquash,std::cos(angle));
     selection&=marsh_art::viewIndex(marsh_art::actorFrame(e))==j;
    }
   }
   UnloadImage(image);
  }
  artwork&=drawings.size()==count;
 }
 check(artwork,"each marsh creature has 512 distinct visible paintings with isolated atlas edges");
 check(selection,"body, picking and shadow select the same single exposure at all 512 headings");
 bool walkCels=true,leechOnGround=true;
 for(int s=0;s<4;s++){
  if(!marsh_art::needsWalkCels(s))continue;
  for(int bearing=0;bearing<marsh_art::Facings;bearing++)
   for(int step=0;step<marsh_art::WalkFrames;step++){
    const float phase=float(step)/marsh_art::WalkFrames;
    const marsh_art::ActorFrame pose{s,bearing,marsh_actor_frames::Walk,0,.2f,phase,phase,1.f};
    if(marsh_art::walkingIndex(pose)!=bearing*marsh_art::WalkFrames+step){walkCels=false;continue;}
    const auto& rect=marsh_art::viewRect(pose);
    const auto surface=marsh_art::buildSurface(pose);
    const auto& page=marsh_art::viewPainting(pose).pages[rect.page];
    int solid=0;
    for(int y=0;y<rect.h;y+=3)for(int x=0;x<rect.w;x+=3){
     // The actor, its shadow and the cursor all read this single composed cel.
     if(page.alpha[(rect.y+y)*page.texture.width+rect.x+x]<192)continue;
     solid++;
     const Vector2 q{surface.bounds.x+rect.left+x+.5f,surface.bounds.y+rect.top+y+.5f};
     walkCels&=marsh_art::hit(pose,surface,q);
    }
    walkCels&=solid>=30;
    if(s==MarshLeech-PeatToad){
     const auto& feet=surface.feet;
     bool contact=false;
     for(const auto& foot:feet){
      if(foot.rx<=0.f)continue;
      for(float dx:{-1.f,0.f,1.f})for(float dy:{-1.f,0.f,1.f})
       contact|=marsh_art::hit(pose,surface,{foot.x+dx,foot.y+dy});
     }
     leechOnGround&=contact;
    }
   }
 }
 check(walkCels,"marsh walk cels agree with cursor coverage");
 bool held=true,rearHeld=true,tailFollows=true,cyclic=marsh_art::leech::ready(),visible=cyclic;
 LeechReviewStep walkPath;
 constexpr int crawlFrames=192;
 for(int i=0;i<=3*crawlFrames;i++){
  const auto prior=walkPath.spine();
  const auto previous=walkPath.anchor(prior.mouth),oldTail=walkPath.anchor(prior.rings.back().point);
  const float phase=walkPath.phase;
  walkPath.step(i,crawlFrames);
  if(i<=crawlFrames)continue;
  const auto spine=walkPath.spine();
  if(walkPath.phase>=phase){
   if(phase>=marsh_leech::FrontPlant){
    const auto now=walkPath.anchor(spine.mouth);
    held&=std::hypot(now.x-previous.x,now.y-previous.y)<.004f;
   }else if(walkPath.phase<marsh_leech::FrontPlant){
    const auto now=walkPath.anchor(spine.rings.back().point);
    rearHeld&=std::hypot(now.x-oldTail.x,now.y-oldTail.y)<.004f;
   }
  }
  const int sector=i%crawlFrames;
  if(i>=2*crawlFrames&&sector>=crawlFrames/2&&sector<=3*crawlFrames/4){
   const auto axis=actorFacing(walkPath.heading);
   const float yaw=std::atan2(axis.y,axis.x);
   const float lag=std::remainder(yaw-spine.rings.back().yaw,2.f*PI);
   const float step=std::remainder(spine.rings.back().yaw-prior.rings.back().yaw,2.f*PI);
   tailFollows&=lag>.60f&&lag<1.2f&&std::abs(step)<.075f;
  }
 }
 if(cyclic){
  using namespace marsh_art::leech;
  for(int bearing=0;bearing<Bearings;bearing+=4){
   const auto end=pose(bearing+.9999f,.99999f),begin=pose(bearing+1.f,0.f);
   for(int i=0;i<Parts;i++){
    cyclic&=std::hypot(end[i].x-begin[i].x,end[i].y-begin[i].y)<.01f;
    cyclic&=std::abs(std::hypot(end[i].c,end[i].s)-1.f)<.001f;
   }
   const auto shape=pose(bearing+.4f,.57f);
   visible&=hit(shape,{shape[9].x,shape[9].y});
   const float angle=(bearing+.4f)*2.f*PI/Bearings;
   const ActorFacing axis{std::cos(angle),std::sin(angle)};
   const auto front=marsh_leech::sucker(true,.57f,axis);
   const float scale=marsh_art::actorScale(Species);
   bool support=false;
   for(float dy:{-5.f,-3.f,-1.f,1.f})for(float dx:{-2.f,0.f,2.f})
    support|=hit(shape,{front.x/scale+dx,front.y/scale+dy});
   leechOnGround&=support;
  }
 }
 check(leechOnGround,"marsh leech keeps a visible front contact during the pull");
 check(held,"leech front sucker stays fixed on the ground during curved pulls");
 check(rearHeld,"leech rear sucker holds its own ground point during the reach");
 check(tailFollows,"leech tail follows the head smoothly from west to away from the camera");
 check(cyclic&&visible,"leech rigid painted layers join smoothly across phase and heading seams");
 bool smoothGait=true;
 for(int s:{0,3})for(int b=0;b<marsh_art::Facings;b+=4){
  constexpr float phase=.274f,delta=.012f;
  using namespace marsh_art;
  const auto at=[&](float x,float weight){return buildSurface(
   {s,b,marsh_actor_frames::Walk,0,.219f,x,x,weight});};
  auto left=at(phase-delta,1),mid=at(phase,1),right=at(phase+delta,1);
  auto end=at(.99999f,1),begin=at(0,1),rest=at(0,0),settling=at(phase,.00001f);
  float movement=0,seam=0,idle=0,error=0;
  for(int j=0;j<Vertices;j++){
   const auto a=left.vertex[j],m=mid.vertex[j],c=right.vertex[j];
   movement=std::max(movement,std::hypot(c.x-a.x,c.y-a.y));
   error=std::max(error,std::hypot(a.x+c.x-2*m.x,a.y+c.y-2*m.y));
   seam=std::max(seam,std::hypot(end.vertex[j].x-begin.vertex[j].x,end.vertex[j].y-begin.vertex[j].y));
   idle=std::max(idle,std::hypot(rest.vertex[j].x-settling.vertex[j].x,rest.vertex[j].y-settling.vertex[j].y));
  }
  smoothGait&=movement>.015f&&error<.02f&&seam<.02f&&idle<.01f;
 }
 check(smoothGait,"toad and keeper interpolate the stride, its loop and the transition to a planted stance");
 bool rigidCore=true;
 for(int s:{0,3})for(int b=0;b<marsh_art::Facings;b+=4)
  for(auto clip:{marsh_actor_frames::Walk,marsh_actor_frames::Attack,marsh_actor_frames::Hurt})
   for(float phase:{.13f,.32f,.55f,.81f}){
    using namespace marsh_art;
    const auto pose=buildSurface({s,b,clip,0,.31f,phase,.43f,.65f});
    const auto corner=pose.vertex[3*Side+5],right=pose.vertex[3*Side+7],bottom=pose.vertex[6*Side+5];
    const Vector2 across{right.x-corner.x,right.y-corner.y},down{bottom.x-corner.x,bottom.y-corner.y};
    const float width=2.f*turn::CellW[s]/Divisions,height=3.f*turn::CellH[s]/Divisions;
    const float tolerance=s==0?.20f:.001f;
    rigidCore&=std::abs(std::hypot(across.x,across.y)-width)<tolerance&&
               std::abs(std::hypot(down.x,down.y)-height)<tolerance&&
               std::abs(across.x*down.x+across.y*down.y)<tolerance*width;
   }
 check(rigidCore,"toad and keeper preserve torso width and height while the limbs move");
 {
  using namespace marsh_art;
  bool rigid=toad::limbInk.id&&toad::body.views.size()==ViewCount;
  bool joined=rigid;
  for(int b=0;b<Facings;b+=2)for(int k=0;k<16;k++){
   const float t=k/16.f;
   const ActorFrame p{0,b,clips::Walk,0,.25f,t,t,1.f};
   const auto mesh=buildSurface(p);
   if(!toad::articulated(p))continue;
   for(const auto& leg:toad::legs(p,mesh)){
    for(int part=0;part<2;part++){
     const auto a=leg.at[part],next=leg.at[part+1];
     rigid&=std::abs(std::hypot(next.x-a.x,next.y-a.y)-(part?toad::Shin:toad::Thigh))<.001f;
     joined&=toad::coverage(leg,part,next)>.20f&&toad::coverage(leg,part+1,next)>.20f;
    }
    joined&=hitBody(p,mesh,leg.at[0])&&hit(p,mesh,leg.at[2]);
   }
  }
  check(rigid&&std::abs(toad::keys[5][0].advance-toad::keys[5][1].advance)>1.f,
        "Ropucha animates the two hind legs independently at unit scale");
  check(joined,"Ropucha textured leg joints keep overlap and share the live cursor silhouette");
  bool toesDown=rigid,hindContact=rigid&&toad::hindDorsal,rearDigitsHidden=toad::hindDorsal;
  for(int b=0;b<Facings;b++){
   const float yaw=(b+.25f)*2*PI/Facings,c=std::cos(yaw),s=std::sin(yaw);
   std::array<float,2> last{};
   std::array<Vector2,2> planted{};
   std::array<int,2> samples{};
   for(int k=0;k<=64;k++){
    const float t=(k%64)/64.f;
    const ActorFrame p{0,b,clips::Walk,0,.25f,t,t,1.f};
    const auto legs=toad::legs(p,buildSurface(p));
    for(int i=0;i<2;i++){
     const auto& leg=legs[i];
     const float toe=leg.angle[2];
     toesDown&=k==0||std::abs(std::remainder(toe-last[i],2*PI))<.33f;
     if(toad::hindDorsal){
      const auto a=leg.palmAcross,h=leg.palmAlong;
      const float determinant=a.x*h.y-a.y*h.x;
      toesDown&=determinant>.30f;
      const auto ankle=leg.at[2];
      const Vector2 toeTip{ankle.x+13.f*h.x,ankle.y+13.f*h.y};
      if(s<-.98f){
       const Vector2 heel{ankle.x+4.f*h.x,ankle.y+4.f*h.y};
       rearDigitsHidden&=toad::coverage(leg,2,toeTip)==0.f&&toad::coverage(leg,2,heel)>.7f;
      }else if(s>-.90f)rearDigitsHidden&=toad::coverage(leg,2,toeTip)>.7f;
      if(leg.support>=.9999f){
       const float travel=(t<.5f?t:t-1.f)*PeatToadHopCycle/actorScale(0);
       const Vector2 world{leg.sole.x+travel*c,leg.sole.y+travel*s*ActorGroundSquash};
       if(samples[i]++==0)planted[i]=world;
       hindContact&=std::abs(determinant-ActorGroundSquash)<.002f&&
                    std::hypot(world.x-planted[i].x,world.y-planted[i].y)<.1f&&
                    toad::coverage(leg,2,leg.sole)>.7f;
       if(s<-.98f)hindContact&=c*h.x+s*h.y/ActorGroundSquash>.99f;
      }
     }else toesDown&=std::abs(toe)<1.35f;
     last[i]=toe;
    }
   }
   hindContact&=samples[0]>=20&&samples[1]>=20;
  }
  check(toesDown,"Ropucha hind toes follow the arc smoothly without flipping the soles forward");
  check(hindContact,"Ropucha rear feet stay flat and aligned with the direction of the hop");
  check(rearDigitsHidden,"Ropucha heel hides the hind toes only when the actor faces away");
  bool forepawsDown=toad::frontInk.id!=0,pawJoints=forepawsDown,forwardReach=forepawsDown;
  bool visibleSweep=forepawsDown,smoothForelegs=forepawsDown;
  bool plantedForepaws=forepawsDown;
  bool dorsalContact=toad::frontDorsal;
  if(toad::frontInk.id)
  for(int b=0;b<Facings;b++){
   const float yaw=b*2*PI/Facings,c=std::cos(yaw),s=std::sin(yaw);
   float tucked=0,extended=0,landing=0;
   float nearTuck=0,nearReach=0;
   int reachSamples=0;
   std::array<std::array<float,3>,2> previous{};
   std::array<Vector2,2> contact{};
   std::array<int,2> samples{};
   for(int k=0;k<=64;k++){
    const float t=(k%64)/64.f;
    const ActorFrame p{0,b,clips::Walk,0,0,t,t,1.f};
    const auto mesh=buildSurface(p);
    const auto front=toad::frontLegs(p,mesh);
    for(int side=0;side<2;side++){
     if(k>0)for(int part=0;part<3;part++)
      smoothForelegs&=std::abs(std::remainder(front[side].angle[part]-previous[side][part],2*PI))<.20f;
     previous[side]=front[side].angle;
     const auto& leg=front[side];
     if(leg.support>=.9999f){
      const float distance=(t<.5f?t+1.f:t)*PeatToadHopCycle/actorScale(0);
      const Vector2 world{leg.sole.x+distance*c,leg.sole.y+distance*s*ActorGroundSquash};
      if(samples[side]++==0)contact[side]=world;
      plantedForepaws&=std::hypot(world.x-contact[side].x,world.y-contact[side].y)<.10f&&
        toad::coverage(leg,2,leg.sole)>.7f;
      if(toad::frontDorsal){
       const Vector2 across{leg.palmAcross.x,leg.palmAcross.y/ActorGroundSquash};
       const Vector2 along{leg.palmAlong.x,leg.palmAlong.y/ActorGroundSquash};
       dorsalContact&=std::abs(across.x*along.y-across.y*along.x-1.f)<.002f&&
         std::abs(across.x*along.x+across.y*along.y)<.002f;
       if(s>0.f&&std::abs(c)<.16f)
        dorsalContact&=along.x*(leg.mirrorPalm?-1.f:1.f)>.15f&&along.y>0.f;
       if(c<-.95f)dorsalContact&=along.x<-.8f;
      }
     }
    }
    if(b==0||b==Facings/2){
     const auto& nearLeg=front.back();
     if(k==20)nearTuck=nearLeg.at[2].x*c;
     if(k==41)nearReach=nearLeg.at[2].x*c;
     if(toad::frontDorsal){
      if(nearLeg.support<.9999f&&(nearLeg.sole.x-nearLeg.at[0].x)*c>24.5f)reachSamples++;
     }else if((nearLeg.at[2].x-nearLeg.at[0].x)*c>17.f)reachSamples++;
    }
    for(const auto& leg:front){
     const auto [shoulder,elbow,wrist]=leg.at;
     const auto toe=keeper::rotate({0,1},leg.angle[2]);
     forepawsDown&=(toad::frontDorsal||toe.y>(leg.support>.9f?.035f:.065f))&&
       (std::abs(c)<.71f||toe.x*c>0.f);
     pawJoints&=std::abs(std::hypot(elbow.x-shoulder.x,elbow.y-shoulder.y)-toad::UpperArm)<.001f&&
                std::abs(std::hypot(wrist.x-elbow.x,wrist.y-elbow.y)-toad::Forearm)<.001f&&
                toad::coverage(leg,0,elbow)>.18f&&toad::coverage(leg,1,elbow)>.18f&&
                toad::coverage(leg,1,wrist)>.18f&&toad::coverage(leg,2,wrist)>.18f&&hit(p,mesh,wrist);
     const float span=std::hypot(wrist.x-shoulder.x,wrist.y-shoulder.y);
     if(k==20)tucked+=span;
     if(k==41)extended+=span;
     if(k==54)landing+=span;
    }
   }
   forwardReach&=extended>tucked+12&&extended>landing+3;
   if(b==0||b==Facings/2)visibleSweep&=nearReach-nearTuck>22.f&&reachSamples>=14;
   plantedForepaws&=samples[0]>=12&&samples[1]>=12;
  }
  check(forepawsDown,"Ropucha front paws turn with the body and point forward and down");
  check(pawJoints,"Ropucha front paw pieces overlap at rigid joints and match the cursor silhouette");
  check(forwardReach,"Ropucha folds both forelimbs in flight, reaches for the ground and flexes at contact");
  check(visibleSweep,"Ropucha shows a broad forepaw sweep and holds the reach before landing in both profiles");
  check(smoothForelegs,"Ropucha forelegs turn smoothly through extension and across the hop seam");
  check(plantedForepaws,"Ropucha forepaw pads stay flat and anchored on the ground through stance");
  check(dorsalContact,"Ropucha forepaw tops stay up with outward toes toward camera and forward toes heading left");
 }
 {
  using namespace marsh_art;
  const auto armAt=[](float phase){
   const ActorFrame p{3,32,clips::Walk,0,0,phase,phase,1.f};
   return keeper::sleeves(p,buildSurface(p));
  };
  const auto a=armAt(0.f)[0],b=armAt(.5f)[0];
  const float travel=std::hypot(a.cuff.x-b.cuff.x,a.cuff.y-b.cuff.y);
  check(keeper::ink.id&&travel>4.f&&std::abs(a.shoulder.x-b.shoulder.x)<.001f,
        "keeper flexes a separate sleeve independently of the chest at a fixed bearing");
  bool fixedLength=true,joined=true,grounded=true,shoulders=keeper::hasSockets,clearance=true;
  for(int b=0;b<Facings;b++)for(auto clip:{clips::Walk,clips::Attack,clips::Hurt,clips::Death})
   for(int frame=0;frame<32;frame++){
    const float t=float(frame)/31;
    const ActorFrame p{3,b,clip,0,.37f,t,t,clip==clips::Walk?1.f:0.f};
    const auto mesh=buildSurface(p);
    const float lateral=std::sin((p.bearing+p.residual)*(2.f*PI/Facings));
    for(const auto& arm:keeper::sleeves(p,mesh)){
     const float upper=std::hypot(arm.elbow.x-arm.shoulder.x,arm.elbow.y-arm.shoulder.y);
     const float lower=std::hypot(arm.cuff.x-arm.elbow.x,arm.cuff.y-arm.elbow.y);
     fixedLength&=std::abs(upper-std::hypot(3*arm.width,36.f))<.0001f&&
                  std::abs(lower-std::hypot(arm.width,37.f))<.0001f;
     joined&=keeper::coverage(arm,0,arm.elbow)>.6f&&keeper::coverage(arm,1,arm.elbow)>.6f&&
             hit(p,mesh,arm.elbow);
     for(Vector2 tap:{Vector2{0,0},Vector2{-4,0},Vector2{4,0},Vector2{0,-4},Vector2{0,4}}){
      const auto offset=keeper::rotate(tap,arm.upperAngle);
      const Vector2 attachment{arm.shoulder.x+offset.x,arm.shoulder.y+offset.y};
      shoulders&=hitBody(p,mesh,attachment)&&keeper::coverage(arm,0,attachment)>.60f;
     }
     if(clip==clips::Death&&frame==31)grounded&=arm.cuff.y<5.f;
     if(clip==clips::Walk&&std::abs(lateral)>=.76f){
      const float outward=arm.side*std::copysign(1.f,lateral);
      clearance&=(arm.elbow.x-arm.shoulder.x)*outward>10.f&&
                 (arm.cuff.x-arm.elbow.x)*outward>4.5f;
     }
    }
   }
  check(fixedLength,"keeper's upper arms and forearms retain their length through all actions and facings");
  check(joined,"keeper keeps paint and pointer coverage across the elbow joint");
  check(shoulders,"keeper sleeves overlap the opaque painted mantle at both shoulders in every pose");
  check(grounded,"keeper keeps sleeves above the ground at the end of the fall");
  check(clearance,"keeper elbows and cuffs keep an outward path in every stride on lateral and diagonal views");
  check(keeper::sleeveCloakEdge(-1.f)==keeper::SleeveH&&keeper::sleeveCloakEdge(0.f)==keeper::SleeveH&&
        keeper::sleeveCloakEdge(.65f)>keeper::sleeveCloakEdge(.85f)&&keeper::sleeveCloakEdge(1.f)==25.f,
        "keeper cloak conceals far sleeves and exposes the near sleeve below the shoulder");
  bool anatomicalSides=!keeper::cloakEdges.empty(),smoothProfile=true,connectedSleeve=true,depthSeam=true;
  for(int step=0;step<16;step++){
   const float phase=step/16.f;
   const ActorFrame closing{3,Facings-1,clips::Walk,0,0,phase,phase,1.f};
   std::array<Vector2,2> previous{};
   for(const auto& arm:keeper::sleeves(closing,buildSurface(closing)))previous[arm.side>0]=arm.cuff;
   for(int bearing=0;bearing<Facings;bearing++){
    const ActorFrame p{3,bearing,clips::Walk,0,0,phase,phase,1.f};
    const auto mesh=buildSurface(p);
    const float lateral=std::sin(bearing*(2.f*PI/Facings));
    const auto torso=keeper::pointOnBody(mesh,{102.f,110.f});
    for(const auto& arm:keeper::sleeves(p,mesh)){
     const auto axis=keeper::sleeveAxis(arm);
     const float edge=keeper::sleeveCloakEdge(arm.depth);
     const auto front=[&](Vector2 at){
      const float row=16.f+(at.x-arm.shoulder.x)*axis.x+(at.y-arm.shoulder.y)*axis.y;
      const float t=std::clamp((row-edge)/keeper::SleeveSeamFeather,0.f,1.f);
      return t*t*(3.f-2.f*t);
     };
     if(std::abs(lateral)>=.55f){
      const float outward=arm.side*std::copysign(1.f,lateral);
      anatomicalSides&=(arm.elbow.x-torso.x)*outward>3.f&&(arm.cuff.x-torso.x)*outward>8.f;
     }
     auto& last=previous[arm.side>0];
     smoothProfile&=std::hypot(arm.cuff.x-last.x,arm.cuff.y-last.y)<9.f;
     last=arm.cuff;
     if(arm.depth>=.78f){
      depthSeam&=front(arm.shoulder)==0.f&&front(arm.elbow)==1.f;
      for(int part=0;part<2;part++){
       const auto start=part?arm.elbow:arm.shoulder,end=part?arm.cuff:arm.elbow;
       for(int i=part?0:4;i<=(part?8:10);i++){
        const float t=i*.1f;
        const Vector2 center{interpolate(start.x,end.x,t),interpolate(start.y,end.y,t)};
        int painted=0;
        for(int x=-4;x<=4;x++){
         const auto offset=keeper::rotate({float(x),0.f},part?arm.lowerAngle:arm.upperAngle);
         const Vector2 tap{center.x+offset.x,center.y+offset.y};
         painted+=front(tap)*keeper::coverage(arm,part,tap)>.6f;
        }
        connectedSleeve&=painted>=3;
       }
      }
     }
     if(arm.depth<=0.f)depthSeam&=keeper::sleeveReveal(arm.depth,1.f).x==0.f;
    }
   }
  }
  check(anatomicalSides,"keeper elbows and wrists follow their anatomical flanks through the oblique and axial views");
  check(smoothProfile,"keeper both wrists change continuously through both profiles and the loop seam");
  check(connectedSleeve,"keeper each near sleeve has connected painted upper and lower links across the stride");
  check(depthSeam,"keeper both sleeves emerge below the mantle and obey near and far occlusion");
  {
   const auto target=LoadRenderTexture(224,208);
   const auto project=[](Vector2 v){return Vector2{112.f+v.x,176.f+v.y};};
   std::array<int,2> protectedPixels{},hemPixels{},clearCoatPixels{},coveredCoatPixels{},openAirPixels{};
   bool clothIntact=target.id!=0;
   int biggestCoatDelta=0,biggestAirDelta=0;
   if(clothIntact)for(int bearing:{0,7,15,49,57,64,71,77,107,113,121})for(float phase:{.08f,.36f,.72f}){
    const ActorFrame p{3,bearing,clips::Walk,0,0,phase,phase,1.f};
    const auto mesh=buildSurface(p);
    const auto arm=keeper::sleeves(p,mesh).back();
    const auto metal=keeper::bellPose(p,mesh);
    const auto lamp=project(metal.anchor);
    const Vector4 bell{lamp.x,lamp.y,metal.angle,1.f};
    const Vector3 bellView{metal.heading,1.f,metal.opening};
    BeginTextureMode(target);ClearBackground(BLANK);
    beginInk(p,0,bell,bellView,metal.cloak);
    drawSurface(p,mesh,WHITE,project);
    EndShaderMode();EndTextureMode();
    Image cloth=LoadImageFromTexture(target.texture);ImageFlipVertical(&cloth);
    if(metal.fromFront>42.f&&metal.fromFront<170.f){
     BeginTextureMode(target);ClearBackground(BLANK);
     beginInk(p,0,{}, {}, {});
     drawSurface(p,mesh,WHITE,project);
     EndShaderMode();EndTextureMode();
     Image plain=LoadImageFromTexture(target.texture);ImageFlipVertical(&plain);
     const bool right=metal.cloak.w>0.f;
     for(int y=int(lamp.y)-18;y<int(lamp.y)+43;y++)for(int x=int(lamp.x)-37;x<int(lamp.x)+38;x++){
      const auto base=GetImageColor(plain,x,y);
      const Vector2 delta{float(x)+.5f-lamp.x,float(y)+.5f-lamp.y};
      const auto local=keeper::rotate(delta,-metal.angle);
      if(std::abs(local.x)>=17.5f||local.y< -5.5f||local.y>=35.5f)continue;
      const Vector2 at{delta.x+metal.anchor.x,delta.y+metal.anchor.y};
      const float bronze=keeper::bellAlpha(metal,at);
      Vector2 cell{};
      if(bronze>.6f)bodyCoverage(p,mesh,at,&cell);
      const float inFront=keeper::bellInFront(metal,cell);
      const auto painted=GetImageColor(cloth,x,y);
      if(base.a==0&&inFront==0.f&&bronze>.94f){
       openAirPixels[right]++;
       biggestAirDelta=std::max(biggestAirDelta,std::abs(int(std::lround(bronze*bronze*255.f))-painted.a));
      }
      if(base.a==255){
       if(bronze<.001f)clearCoatPixels[right]++;
       else if(inFront==0.f&&bronze>.6f)coveredCoatPixels[right]++;
       else continue;
       biggestCoatDelta=std::max({biggestCoatDelta,std::abs(int(base.r)-painted.r),
                                      std::abs(int(base.g)-painted.g),std::abs(int(base.b)-painted.b),
                                      std::abs(int(base.a)-painted.a)});
      }
     }
     UnloadImage(plain);
    }
    BeginTextureMode(target);ClearBackground(BLANK);
    drawLayers(p,mesh,WHITE,0,project);
    EndTextureMode();
    Image assembled=LoadImageFromTexture(target.texture);ImageFlipVertical(&assembled);
    const auto axis=keeper::sleeveAxis(arm);
    const auto socket=keeper::sleeveSocket(p,arm.side,std::cos(bearing*(2.f*PI/Facings)));
    for(float y:{11.f,13.f,15.f,17.f,19.f,20.f})for(float x:{-9.f,-6.f,-3.f,0.f,3.f,6.f,9.f}){
     if(y>19.f&&std::abs(x)>6.f)continue;
     const auto at=keeper::pointOnBody(mesh,{socket.x+x,socket.y+y});
     const float formerRow=16.f+(at.x-arm.shoulder.x)*axis.x+(at.y-arm.shoulder.y)*axis.y;
     if(formerRow<keeper::sleeveCloakEdge(arm.depth)+keeper::SleeveSeamFeather||
        keeper::coverage(arm,0,at)<.75f)continue;
     const auto pixel=project(at);
     const auto expected=GetImageColor(cloth,int(pixel.x),int(pixel.y));
     if(expected.a!=255)continue;
     const auto actual=GetImageColor(assembled,int(pixel.x),int(pixel.y));
     protectedPixels[arm.side>0]++;
     if(y>=19.f)hemPixels[arm.side>0]++;
     clothIntact&=std::abs(int(expected.r)-actual.r)<=1&&std::abs(int(expected.g)-actual.g)<=1&&
                  std::abs(int(expected.b)-actual.b)<=1&&actual.a==255;
    }
    UnloadImage(assembled);UnloadImage(cloth);
   }
   UnloadRenderTexture(target);
   report<<"Keeper protected mantle pixels, right and left: "<<protectedPixels[0]<<", "<<protectedPixels[1]<<'\n';
   report<<"Keeper protected lower mantle hem, right and left: "<<hemPixels[0]<<", "<<hemPixels[1]<<'\n';
   check(clothIntact&&hemPixels[0]>30&&hemPixels[1]>30,
         "keeper upper sleeve cannot paint over the shoulder cloth or its hem in a composited turn");
   report<<"Keeper opaque coat samples beside and under the covered bell, left and right: "
         <<clearCoatPixels[0]<<", "<<clearCoatPixels[1]<<" / "<<coveredCoatPixels[0]<<", "<<coveredCoatPixels[1]
         <<", largest RGBA difference: "<<biggestCoatDelta<<'\n';
   check(clearCoatPixels[0]>50&&clearCoatPixels[1]>50&&coveredCoatPixels[0]>50&&coveredCoatPixels[1]>50&&
         biggestCoatDelta<=1,"keeper bell occlusion preserves the original shoulder colors on both sides of the turn");
   report<<"Keeper bronze beside the actual cloak silhouette, left and right: "<<openAirPixels[0]<<", "
         <<openAirPixels[1]<<", largest opacity difference: "<<biggestAirDelta<<'\n';
   check(openAirPixels[0]>0&&openAirPixels[1]>0&&biggestAirDelta<=4,
         "keeper bronze behind the shoulder remains solid beyond the painted coat edge on both sides");
  }
  int open=0;
  for(int bearing:{32,96})for(int step=0;step<8;step++){
   const float t=step/8.f;
   const ActorFrame p{3,bearing,clips::Walk,0,0,t,t,1.f};
   const auto mesh=buildSurface(p);
   for(const auto& arm:keeper::sleeves(p,mesh)){
    const Vector2 mid{interpolate(arm.elbow.x,arm.cuff.x,.61f),
                      interpolate(arm.elbow.y,arm.cuff.y,.61f)};
    if(keeper::coverage(arm,1,mid)<.5f||hitBody(p,mesh,mid))continue;
    const float inward=mid.x<0?1.f:-1.f;
    int gap=0;
    for(int x=1;x<=33;x++){
     const Vector2 tap{mid.x+x*inward,mid.y};
     if(hitBody(p,mesh,tap)){
      open+=gap>=3;
      break;
     }
     if(keeper::coverage(arm,0,tap)>.18f||keeper::coverage(arm,1,tap)>.18f)gap=0;
     else gap++;
    }
   }
  }
  check(open>=24,"keeper leaves visible space between the forearms and the moving mantle from front and back");
  bool planted=keeper::footInk.id&&keeper::stepAt(.08f).lift<.01f&&keeper::stepAt(.78f).lift>8.f;
  bool connected=true;
  constexpr float distance=83.f*turn::RestHeight[3]/(175.f*.92f);
  for(int frame=0;frame<64;frame++){
   const float t=frame/64.f;
   const auto step=keeper::stepAt(t),other=keeper::stepAt(t+.5f);
   planted&=std::min(step.lift,other.lift)<.01f;
   if(t<=.58f)planted&=std::abs(step.advance-distance*(.30f-t))<.002f;
   for(int b=0;b<Facings;b+=4){
    const ActorFrame p{3,b,clips::Walk,0,.22f,t,t,1.f};
    const auto mesh=buildSurface(p);
    for(const auto& leg:keeper::legs(p,mesh)){
     connected&=keeper::coverage(leg,0,leg.ankle)>.55f&&
                keeper::coverage(leg,1,leg.ankle)>.55f&&hit(p,mesh,leg.ankle);
    }
   }
  }
  check(planted,"keeper's opposing steps leave one sole planted and match its travelled distance");
  check(connected,"keeper's shin and foot retain their common painted ankle across the stride");
  const auto extent=[](Texture2D tex,const std::vector<unsigned char>& alpha,int w,int h,
                       int view,int side,bool foot){
   const auto origin=keeper::partOrigin(tex,w,h,view,side,1);
   const float cx=w*.5f,cy=foot?40.f:52.f;
   Vector2 total{};float weight=0.f;
   for(int y=0;y<h;y++)for(int x=0;x<w;x++){
    const float dx=x-cx,dy=y-cy;
    if(foot?std::hypot(dx,dy/.70f)<=5.f:y<=87)continue;
    const float a=alpha[(origin[1]+y)*tex.width+origin[0]+x];
    weight+=a;total.x+=dx*a;total.y+=dy*a;
   }
   return Vector2{total.x/std::max(1.f,weight),total.y/std::max(1.f,weight)};
  };
  bool turned=keeper::footInk.width==2*keeper::FootW*keeper::PartColumns&&
              keeper::ink.width==2*keeper::SleeveW*keeper::PartColumns;
  bool rearHeels=turned,neutralHands=turned;
  if(turned)for(int side:{-1,1}){
   const auto projectedFoot=[&](int view){return extent(keeper::footInk,keeper::footAlpha,
      keeper::FootW,keeper::FootH,view,side,true);};
   turned&=projectedFoot(0).x>3.f&&projectedFoot(16).y>3.f&&projectedFoot(32).x<-3.f;
   int span[keeper::PartViews]{};
   for(int view=0;view<keeper::PartViews;view++){
    const auto at=keeper::partOrigin(keeper::ink,keeper::SleeveW,keeper::SleeveH,view,side,1);
    const auto rowWidth=[&](int y){
     int opaque=0;
     for(int x=0;x<keeper::SleeveW;x++)opaque+=keeper::alpha[(at[1]+y)*keeper::ink.width+at[0]+x]>=150;
     return opaque;
    };
    for(int y=84;y<=93;y++)span[view]=std::max(span[view],rowWidth(y));
    neutralHands&=rowWidth(80)>=5&&span[view]>=7&&span[view]<=20;
   }
   neutralHands&=std::min(span[0],span[32])>=std::max(span[16],span[48])+3;
   for(int view=46;view<=50;view++){
    const auto at=keeper::partOrigin(keeper::footInk,keeper::FootW,keeper::FootH,view,side,1);
    const auto alpha=[&](int x,int y){return keeper::footAlpha[(at[1]+y)*keeper::footInk.width+at[0]+x];};
    rearHeels&=alpha(20,40)>155&&alpha(20,43)>155;
    for(int y=0;y<keeper::FootH;y++)for(int x=0;x<keeper::FootW;x++)
     if(y<33||x<12||x>28)rearHeels&=alpha(x,y)<65;
   }
  }
  for(int b=0;b<Facings;b++){
   const ActorFrame p{3,b,clips::Walk,0,.27f,.31f,.31f,1.f};
   const auto mesh=buildSurface(p);
   const auto arms=keeper::sleeves(p,mesh);
   const auto legs=keeper::legs(p,mesh);
   const auto view=keeper::partView(p);
   for(int i=0;i<2;i++)turned&=arms[i].view==view&&legs[i].view==view;
   if(b==96)for(const auto& leg:legs)
    rearHeels&=std::abs(leg.ground.y-leg.ankle.y-leg.clearance-3.f)<.01f;
  }
  check(turned,"keeper's hands and visible forefeet turn with the painted body and share its selected facing");
  check(neutralHands,"keeper neutral hands keep a connected wrist and turn from knuckles to their narrow edge");
  check(rearHeels,"keeper's rear heel occludes the toe silhouette and carries the painted ground contact");
 }
 {
  using namespace marsh_art;
  const auto distance=[](Vector2 a,Vector2 b){return std::hypot(a.x-b.x,a.y-b.y);};
  const auto bellAt=[](int heading,float residual,clips::Clip clip,float phase,float weight){
   const ActorFrame pose{3,heading,clip,0,residual,phase,phase,weight};
   return keeper::bellPose(pose,buildSurface(pose));
  };
  bool attached=true,seams=true,turned=true,paintedEdge=true;
  float frontTravel=0.f,pinCoverage=1.f,walkSway=0.f;
  const auto rest=bellAt(32,0,clips::Walk,0,0);
  for(int heading=0;heading<Facings;heading++){
   const float yaw=heading*(2.f*PI/Facings);
   const auto vertical=keeper::projectBell(std::cos(yaw),std::sin(yaw),0.f,0.f);
   turned&=std::abs(std::remainder(vertical.heading-float(heading)/Facings,1.f))<.00001f;
   for(auto clip:{clips::Walk,clips::Attack,clips::Hurt,clips::Death})for(int key=0;key<16;key++){
    const float phase=key/16.f;
    const float weight=clip==clips::Walk?1.f:0.f;
    const ActorFrame pose{3,heading,clip,0,.27f,phase,phase,weight};
    const auto mesh=buildSurface(pose);
    const auto bell=keeper::bellPose(pose,mesh);
    attached&=distance(bell.anchor,keeper::pointOnBody(mesh,bell.socket))<.0001f&&std::isfinite(bell.angle);
    if(bell.fromFront<80.f)pinCoverage=std::min(pinCoverage,registeredAlpha(pose,bell.socket.x,bell.socket.y));
    turned&=std::isfinite(bell.heading)&&std::isfinite(bell.sight);
    if(clip==clips::Walk){
     if(heading==32)frontTravel=std::max(frontTravel,distance(rest.anchor,bell.anchor));
     auto quiet=pose;
     quiet.gaitWeight=0.f;
     const auto hanging=keeper::bellPose(quiet,mesh);
     paintedEdge&=bell.cloak.x==hanging.cloak.x&&bell.cloak.y==hanging.cloak.y&&bell.cloak.z==hanging.cloak.z;
     const float sway=keeper::rotate({0.f,23.f},bell.angle).x-keeper::rotate({0.f,23.f},hanging.angle).x;
     walkSway=std::max(walkSway,std::abs(sway));
    }
    if(clip==clips::Death)continue; // The locked body heading selects one fall side.
    const auto before=bellAt(heading,.4999f,clip,phase,weight);
    const auto after=bellAt((heading+1)%Facings,-.4999f,clip,phase,weight);
    seams&=distance(before.anchor,after.anchor)<.01f&&std::abs(before.angle-after.angle)<.002f&&
           std::abs(std::remainder(before.heading-after.heading,1.f))<.00001f&&
           std::abs(before.fromFront-after.fromFront)<.001f&&std::abs(before.opening-after.opening)<.001f;
   }
   const auto before=bellAt(heading,.13f,clips::Walk,.9999f,1.f);
   const auto after=bellAt(heading,.13f,clips::Walk,.0001f,1.f);
   seams&=distance(before.anchor,after.anchor)<.03f&&std::abs(before.angle-after.angle)<.003f;
  }
  const auto rear=bellAt(96,0,clips::Walk,.4f,1.f);
  const auto cast=bellAt(32,0,clips::Attack,.48f,0.f);
  const auto farCast=bellAt(96,0,clips::Attack,.48f,0.f);
  const keeper::BellPose leftProfile=bellAt(0,0,clips::Walk,0.f,0.f),rightProfile=bellAt(64,0,clips::Walk,0.f,0.f);
  const auto leftCast=bellAt(0,0,clips::Attack,.48f,0.f);
  const float castTurn=360.f*std::abs(std::remainder(leftCast.heading-leftProfile.heading,1.f));
  const auto left=keeper::bellTilt(clips::Walk,.35f),right=keeper::bellTilt(clips::Walk,.85f);
  const auto lift=keeper::bellTilt(clips::Attack,.52f);
  check(turnedBell()&&bellPaint.texture.id&&!bellPaint.alpha.empty()&&turned&&keeper::hasBellMotion&&
        left.x-right.x>.06f&&lift.x>.40f&&castTurn>12.f,
        "keeper bell projects the Blender swing and turning torso into a shared directional view");
  const auto lipWidth=[](const keeper::BellPose& bell){
   int width=0;
   for(int y=19;y<=34;y++){
    int solid=0;
    for(int x=-17;x<=17;x++){
     const auto offset=keeper::rotate({x+.5f,y+.5f},bell.angle);
     solid+=keeper::bellAlpha(bell,{bell.anchor.x+offset.x,bell.anchor.y+offset.y})>=.94f;
    }
    width=std::max(width,solid);
   }
   return width;
  };
  const int faceWidth=lipWidth(rest),leftWidth=lipWidth(leftProfile),rightWidth=lipWidth(rightProfile);
  report<<"Keeper bell solid width front / left / right: "<<faceWidth<<" / "<<leftWidth<<" / "<<rightWidth
        <<" logical pixels; view change lifting from the left: "<<castTurn<<" degrees\n";
  check(faceWidth>=24&&std::min(leftWidth,rightWidth)>=.59f*faceWidth&&
        std::max(leftWidth,rightWidth)<=.77f*faceWidth,
        "keeper bell lip foreshortens on both sides around the same fixed hanger");
  report<<"Keeper bell sight at rest, at the front cast and from its rear: "
        <<rest.sight<<" / "<<cast.sight<<" / "<<farCast.sight<<'\n';
  check(rest.sight<-.12f&&cast.sight>.17f&&farCast.sight<-.64f&&cast.opening-rest.opening>.24f&&
        leftProfile.angle<-.15f&&leftProfile.angle>-.34f&&rightProfile.angle>.15f&&rightProfile.angle<.34f,
        "the chest tilts the bell in opposite screen directions and the cast reveals its hollow only toward the viewer");
  const auto mark=[](const keeper::BellPose& bell){
   const auto offset=keeper::rotate({0.f,12.f},bell.angle);
   return Vector2{bell.anchor.x+offset.x,bell.anchor.y+offset.y};
  };
  const ActorFrame rearPose{3,96,clips::Walk,0,0,.4f,.4f,1.f};
  check(keeper::bellAlpha(rest,mark(rest))>.75f&&keeper::bellInFront(rest,rest.socket)==1.f&&
        visibleBellAlpha(rearPose,buildSurface(rearPose),rear,mark(rear))<.001f,
        "keeper bell bronze participates in the cursor silhouette and is covered at the rear");
  check(attached&&frontTravel>.6f&&rear.fromFront==180.f,
        "keeper bell hanger follows the posed torso in every gait, cast and fall and hides from behind");
  report<<"Keeper collar opacity under hanger: "<<pinCoverage<<"; independent gait sway at the rim: "<<walkSway<<'\n';
  check(pinCoverage>.72f&&walkSway>.30f&&walkSway<1.75f&&paintedEdge,
        "bell follows the painted collar and the mantle edge stays fixed in the paint as the rim swings");
  check(seams,"keeper bell pose and cloak occlusion remain continuous through facing and gait seams");
  bool steadyFront=true;
  float firstHookTravel=0.f,firstRimTravel=0.f,largestHookStep=0.f;
  for(int side:{-1,1})for(float phase:{-1.f,.02f,.18f,.36f,.50f,.68f,.91f}){
   const float gait=std::max(0.f,phase),weight=phase<0.f?0.f:1.f;
   float previous=0.f,neutralRim=0.f;
   for(int angle=0;angle<=70;angle++){
    const float coordinate=(90.f-side*angle)*Facings/360.f;
    const int bearing=int(std::lround(coordinate));
    const ActorFrame pose{3,bearing,clips::Walk,0,coordinate-bearing,gait,gait,weight};
    const auto mesh=buildSurface(pose);
    const auto bell=keeper::bellPose(pose,mesh);
    const auto chest=keeper::pointOnBody(mesh,{102.f,bell.socket.y});
    const float hook=side*(bell.anchor.x-chest.x);
    const float rim=hook+side*keeper::rotate({0.f,23.f},bell.angle).x;
    steadyFront&=bodyCoverage(pose,mesh,bell.anchor)>.88f;
    if(angle==0)neutralRim=rim;
    else{
     const float step=hook-previous;
     steadyFront&=step>0.f;
     largestHookStep=std::max(largestHookStep,step);
    }
    if(angle==15){
     firstHookTravel=std::max(firstHookTravel,hook);
     firstRimTravel=std::max(firstRimTravel,rim-neutralRim);
    }
    previous=hook;
   }
  }
  report<<"Keeper bell first 15 degrees relative to chest, hook and rim: "<<firstHookTravel<<" / "<<firstRimTravel
        <<" logical pixels; largest hook step per degree: "<<largestHookStep<<'\n';
  check(steadyFront&&firstHookTravel<8.f&&firstRimTravel<10.f&&largestHookStep<.58f,
        "keeper bell hook follows the collar through a continuous initial turn in either direction");
  float maxBacktrack=0.f;
  bool completesTurn=true;
  int starts=0;
  for(int side:{-1,1})for(float pace:{1.f,PatrolSpeedFactor})for(bool walking:{false,true})
   for(int phase=0;phase<32;phase++){
    Enemy actor{};
    actor.type=BellKeeper;
    actor.animation=keeperFrontMotion(phase/32.f,walking);
    float furthest=side*keeperBellReading(actor).hook;
    for(int tick=0;tick<60;tick++){
     stepKeeperSide(actor,side,1.f/60.f,pace);
     const auto sample=keeperBellReading(actor);
     if(sample.angle>65.f)break;
     const float hook=side*sample.hook;
     furthest=std::max(furthest,hook);
     maxBacktrack=std::max(maxBacktrack,furthest-hook);
    }
    completesTurn&=keeperBellReading(actor).angle>65.f;
    starts++;
   }
  report<<"Keeper starts from camera to lateral walk: "<<starts<<", largest reverse hook travel: "<<maxBacktrack
        <<" logical pixels\n";
  check(completesTurn&&maxBacktrack<.10f,"keeper bell attachment follows the first step into a lateral walk");
  bool progressive=true;
  float minWalkTurn=180.f,maxWalkTurn=0.f,largestWalkStep=0.f,largestCastStep=0.f;
  for(int sideSign:{-1,1})for(float phase:{0.f,.18f,.36f,.48f,.53f,.68f,.92f}){
   int startsCovering=-1,finishesCovering=-1;
   float previous=1.f;
   const bool cast=phase==.48f||phase==.53f;
   for(int step=0;step<=48;step++){
    const int fromProfile=16-step;
    const int bearing=((sideSign>0?fromProfile:Facings/2-fromProfile)+Facings)%Facings;
    const ActorFrame pose{3,bearing,cast?clips::Attack:clips::Walk,0,0,phase,phase,cast||phase==0.f?0.f:1.f};
    const auto mesh=buildSurface(pose);
    const auto bell=keeper::bellPose(pose,mesh);
    float coverage=0.f,uncoveredArea=0.f;
    int opaque=0,clear=0,hidden=0;
    for(int y=-4;y<=34;y++)for(int x=-17;x<=17;x++){
     const auto offset=keeper::rotate({x+.5f,y+.5f},bell.angle);
     const Vector2 point{bell.anchor.x+offset.x,bell.anchor.y+offset.y};
     const float original=keeper::bellAlpha(bell,point);
     if(original<=0.f)continue;
     const float visible=visibleBellAlpha(pose,mesh,bell,point);
     uncoveredArea+=original;
     coverage+=visible;
     if(original<.94f)continue;
     opaque++;
     clear+=visible>=.91f;
     hidden+=visible<=.04f;
    }
    const float fraction=coverage/std::max(1.f,uncoveredArea);
    const float delta=std::abs(fraction-previous);
    auto& largestStep=cast?largestCastStep:largestWalkStep;
    largestStep=std::max(largestStep,delta);
    progressive&=opaque>=275&&clear+hidden>=opaque*.86f&&delta<(cast?.125f:.11f)&&fraction<=previous+.012f;
    if(startsCovering<0&&fraction<.90f)startsCovering=step;
    if(finishesCovering<0&&fraction<.10f)finishesCovering=step;
    if(step==0)progressive&=fraction>.98f;
    if(step==10)progressive&=fraction>.83f;
    if(step==32)progressive&=fraction<.015f;
    if(step==48)progressive&=coverage<.001f&&hidden==opaque;
    previous=fraction;
   }
   const float degrees=(finishesCovering-startsCovering)*360.f/Facings;
   progressive&=startsCovering>0&&degrees>=(cast?25.f:33.f);
   if(!cast){minWalkTurn=std::min(minWalkTurn,degrees);maxWalkTurn=std::max(maxWalkTurn,degrees);}
  }
  report<<"Keeper bell's 90% to 10% visible arc at rest and in gait: "<<minWalkTurn<<" to "<<maxWalkTurn
        <<" degrees; largest single step in gait and at cast: "<<100*largestWalkStep<<" / "<<100*largestCastStep
        <<" percentage points\n";
  check(progressive,"painted cloak gradually covers the solid bronze on both sides while idle, walking or casting");
 }
 {
  using namespace marsh_art;
  constexpr int width=224,height=164,anchor=122;
  const auto target=LoadRenderTexture(width,height);
  float ratio=1.f,bellyDrift=0.f;
  bool contained=target.id!=0,bellyPainted=true;
  auto bounds=[&](Enemy& e,float fall){
   BeginTextureMode(target);ClearBackground(BLANK);
   actor(e,width*.5f,anchor,BLANK,nullptr,false,1.f/actorScale(0),fall);
   EndTextureMode();
   Image rendered=LoadImageFromTexture(target.texture);
   int lo=height,hi=-1;
   if(rendered.data){
    ImageFlipVertical(&rendered);
    const auto* pixels=static_cast<const Color*>(rendered.data);
    for(int y=0;y<height;y++)for(int x=0;x<width;x++)if(pixels[y*width+x].a>120){
     lo=std::min(lo,y);hi=std::max(hi,y);contained&=x>0&&x<width-1&&y>0&&y<height-1;
    }
    if(fall==1.f){
     // Spread paws change the lowest row of the painted silhouette. The belly
     // registered to the peat is the contact point of the settled torso.
     const auto belly=surface(actorFrame(e,fall)).toadBelly;
     bellyDrift=std::max(bellyDrift,std::abs(belly.y-toad::RestingBellyY));
     const int x=int(width*.5f+belly.x),y=int(anchor+belly.y);
     bool painted=false;
     if(x>=2&&x<width-2&&y>=2&&y<height-2)
      for(int dy=-2;dy<=2;dy++)for(int dx=-2;dx<=2;dx++)
       painted|=pixels[(y+dy)*width+x+dx].a>120;
     bellyPainted&=painted;
    }
    UnloadImage(rendered);
   }
   contained&=hi>=lo;
   return hi-lo+1;
  };
  for(int bearing=0;bearing<Facings;bearing+=8){
   Enemy frog{};frog.type=PeatToad;frog.abilityCd=60.f;
   frog.deathMotion.facingInitialized=frog.deathMotion.motionInitialized=true;
   const float yaw=bearing*2.f*PI/Facings;
   frog.deathMotion.facingAngle=std::atan2(std::sin(yaw)*ActorGroundSquash,std::cos(yaw));
   const auto entry=bounds(frog,0.f),rest=bounds(frog,1.f);
   ratio=std::min(ratio,float(rest)/std::max(1,entry));
  }
  UnloadRenderTexture(target);
  report<<"Settled toad's minimum height fraction and belly contact error: "<<ratio<<" / "<<bellyDrift<<" px\n";
  check(contained&&bellyPainted&&ratio>.76f&&bellyDrift<.01f,
        "in sixteen render views the toad's corpse keeps its curved back and its belly touches the peat");
 }
 check(turn,"marsh creatures follow continuous headings through all 128 cels including the wrap to east");
 check(still,"marsh corpses retain their continuous heading through the final pose");
 check(walk,"each marsh creature advances its walking clip");
 check(attack,"each marsh creature selects attack poses during its windup");
 check(hurt,"each marsh creature selects recoil poses after taking damage");
 check(death,"each marsh creature reaches the final pose of its death clip");
 Enemy keeper{};keeper.type=BellKeeper;
 const auto& toll=enemyAbilityProfile(BellKeeper);
 keeper.abilityAge=.1f*toll.windup;
 const auto lift=marsh_art::actorFrame(keeper);
 keeper.abilityAge=toll.windup;
 const auto ring=marsh_art::actorFrame(keeper);
 keeper.abilityAge=toll.duration()-.01f;
 const auto lower=marsh_art::actorFrame(keeper);
 check(lift.clip==marsh_actor_frames::Attack&&ring.clip==lift.clip&&lower.clip==lift.clip&&
       lift.frame<ring.frame&&ring.frame<lower.frame,"the keeper swings the bell through the release of its wave");
}

template<class Check>
void verifyJackalTurn(Check check,std::ostream& report){
 namespace jackal=volcano_actors::jackal_blender;
 const bool ready=jackal::ready()&&!volcano_actors::jackal_rig::ready();
 check(ready,"jackal uses baked Blender frames in the game renderer");
 if(!ready)return;
 Enemy e{135,DuneJackalType,{20,20},{20,20},100,100};
 auto& a=e.animation;
 a.facingInitialized=a.motionInitialized=true;
 bool facings=true,walk=true,padded=true,feet=true,actions=true;
 int sampled=0;
 for(int i=0;i<jackal::Facings;i++){
  const float yaw=i*2*PI/jackal::Facings;
  a.facingAngle=std::atan2(std::sin(yaw)*ActorGroundSquash,std::cos(yaw));
  a.moveBlend=0;
  const auto standing=jackal::select(e,-1);
  facings&=standing.facing==i&&standing.index==jackal::Walk;
  a.moveBlend=1;
  for(int p=0;p<jackal::Walk;p++){
   a.phase=float(p)/jackal::Walk;
   const auto frame=jackal::select(e,-1);
   const auto& page=jackal::pages[frame.facing/jackal::PerPage];
   const auto rect=jackal::tile(frame);
   facings&=frame.facing==i&&frame.index==p;
   int top=jackal::Height,bottom=-1,filled=0;
   for(int y=0;y<jackal::Height;y++)for(int x=0;x<jackal::Width;x++){
    const auto alpha=page.alpha[(int(rect.y)+y)*jackal::SheetWidth+int(rect.x)+x];
    if(alpha<128)continue;
    padded&=x>0&&x<jackal::Width-1&&y>0&&y<jackal::Height-1;
    top=std::min(top,y);bottom=std::max(bottom,y);filled++;
   }
   walk&=filled>=650;
   feet&=top<47&&bottom>=jackal::AnchorY-8&&bottom<jackal::AnchorY+22;
   ++sampled;
  }
  e.windup=.25f*meleeWindup(e.type);
  const auto bite=jackal::select(e,-1);
  e.windup=0;
  actions&=bite.facing==i&&bite.index>jackal::Walk&&bite.index<=jackal::Walk+jackal::Attack;
  e.deathMotion=a;
  for(int side:{-1,1}){
   e.deathDirection={float(side),float(-side)};
   const auto down=jackal::select(e,1);
   const int first=jackal::Walk+1+jackal::Attack+(side>0?jackal::Fall:0);
   actions&=down.facing==i&&down.index==first+jackal::Fall-1;
  }
 }
 a.moveBlend=1;a.phase=1;
 check(facings,"jackal holds the walk phase while using all baked headings");
 check(jackal::select(e,-1).index==0,"jackal walk wraps back to the first frame");
 check(walk,"all jackal walking frames contain a full painted silhouette");
 check(padded,"jackal silhouette stays inside the padded atlas cells");
 check(feet,"jackal walk stays registered to its common ground anchor");
 check(actions,"jackal bite and both falls select baked Blender frames");
 report<<"Jackal sampled walking frames: "<<sampled<<'\n';
}

inline Image marshReviewImage(RenderTexture2D target){
 BeginTextureMode(target);ClearBackground(Ink);BeginMode2D({{0,0},{0,0},0,1});
 native_world::beginOpaqueFrame();drawWorld();native_world::finishOpaqueBackground();actor_art::finishShadowFrame();
 EndMode2D();EndTextureMode();
 Image image=LoadImageFromTexture(target.texture);
 ImageFlipVertical(&image);
 return image;
}

inline bool captureMarshRig(const fs::path& output,bool leechReview=false,bool shadowsReview=false){
 game=Game(12593);
 game.activateField(WorldLocation::Swamp);
 welcome=paused=help=false;intro={};towerStory={};
 game.player=marsh::Ferry+V{5,3};
 game.messageTime=0;
 mouse={-9900,-9900};hovered={};
 prepareCanvas(1.f);
 game.props.erase(std::remove_if(game.props.begin(),game.props.end(),[leechReview,shadowsReview](const Prop& prop){
  const auto at=screen(prop.pos);
  return at.x>(leechReview||shadowsReview?145:303)&&at.x<(shadowsReview?925:805)&&at.y>196&&at.y<675;
 }),game.props.end());
 constexpr const char* names[]={"review","kontrola-skret","kontrola-krok","atak","podparcie-przod","podparcie-tyl",
                                "pelzanie-pijawki","cienie-mokradel"};
 constexpr int leechPass=std::size(names)-2,shadowPass=leechPass+1;
 const int first=shadowsReview?shadowPass:leechReview?leechPass:0;
 const int last=shadowsReview||leechReview?first+1:leechPass;
 const Vector2 centers[]={{386,451},{664,469}};
 if(!marsh_art::ready())return false;
 auto target=LoadRenderTexture(WorldW,H);
 if(!target.id)return false;
 const double start=GetTime();
 bool passed=true;
 for(int pass=first;pass<last&&passed;pass++){
  fs::create_directories(output/names[pass]);
  const bool shadows=pass==shadowPass;
  const bool hasLeech=pass==leechPass||shadows;
  const bool orbiting=pass==0||hasLeech;
  const int frames=orbiting?192:60;
  const bool casting=pass==3;
  const bool fixedHop=pass==2||pass==4||pass==5;
  LeechReviewStep crawl;
  if(hasLeech)for(int i=0;i<frames*2;i++)crawl.step(i,frames);
  for(int frame=0;frame<frames&&passed;frame++){
   game.enemies.clear();
   game.time=1.28f;
   for(int i=0;i<(pass==leechPass?1:2);i++){
    const bool crawling=hasLeech&&i==0,wisp=shadows&&i==1;
    const float orbit=frame*2*PI/frames;
    const float direction=i?PI*.5f:pass==2?PI:pass==5?PI*1.5f:PI*.5f;
    const float yaw=casting?1.28f:fixedHop?direction:orbit+i*PI;
    const float cycle=crawling?MarshLeechCrawlCycle:wisp?35.f:i?BellKeeperWalkCycle:PeatToadHopCycle;
    const float radius=crawling?7.f*cycle/(2*PI):wisp?9.f*cycle/(2*PI):i?53.f:56.f;
    Vector2 at=centers[i];
    if(crawling)at.x-=40.f;
    if(wisp)at.x+=54.f;
    if(orbiting){at.x+=radius*std::sin(yaw);at.y-=radius*std::cos(yaw)*ActorGroundSquash;}
    if(fixedHop&&i==0){
     const float travel=PeatToadHopCycle*(float(frame)/frames-.5f);
     at.x+=travel*std::cos(yaw);at.y+=travel*std::sin(yaw)*ActorGroundSquash;
    }
    const V point=toWorld(at);
    Enemy actor{500+i,crawling?MarshLeech:wisp?MarshLight:i?BellKeeper:PeatToad,point,point,100,100};
    auto& motion=actor.animation;
    motion.facingInitialized=motion.motionInitialized=true;
    motion.moving=!casting;
    motion.phase=pass==1?.24f:fixedHop?float(frame)/frames:std::fmod(orbit*radius/cycle,1.f);
    motion.moveBlend=casting?0.f:1.f;
    motion.facingAngle=std::atan2(std::sin(yaw)*ActorGroundSquash,std::cos(yaw));
    if(crawling){
     crawl.step(frame+frames*2,frames);
     motion.phase=crawl.phase;
     motion.facingAngle=crawl.heading;
     actor.crawlGrip=crawl.grip;
    }
    if(casting&&i)actor.abilityAge=enemyAbilityProfile(BellKeeper).duration()*frame/frames;
    game.enemies.push_back(actor);
   }
   prepareLiveWorld();
   Image image=marshReviewImage(target);
   ImageCrop(&image,shadows?Rectangle{164,238,735,296}:hasLeech?Rectangle{170,262,340,279}:Rectangle{242,262,586,279});
   passed=ExportImage(image,(output/names[pass]/TextFormat("%03d.png",frame)).string().c_str());
   UnloadImage(image);
  }
 }
 std::ofstream(output/"review-seconds.txt")<<GetTime()-start;
 UnloadRenderTexture(target);
 return passed;
}

inline void prepareMarshBestiary(){
 game=Game(12593);
 game.activateField(WorldLocation::Swamp);
 welcome=paused=help=false;intro={};towerStory={};
 game.player=marsh::Ferry+V{5,3};
 game.messageTime=0;
 game.time=1.28f;
 game.enemies.clear();
 mouse={-9900,-9900};hovered={};
 prepareCanvas(1.f);
 game.props.erase(std::remove_if(game.props.begin(),game.props.end(),[](const Prop& prop){
  const auto at=screen(prop.pos);
  return at.x>120&&at.x<930&&at.y>224&&at.y<748;
 }),game.props.end());
}

inline bool captureMarshKeeperReview(const fs::path& output){
 prepareMarshBestiary();
 if(!marsh_art::ready())return false;
 const auto target=LoadRenderTexture(WorldW,H);
 if(!target.id)return false;
 const auto folder=output/"dzwonnik";
 fs::create_directories(folder);
 const auto& toll=enemyAbilityProfile(BellKeeper);
 constexpr int Fps=24,Orbit=102,Strides=3;
 const int castFrames=int(std::ceil(toll.duration()*Fps));
 const Vector2 center{737,610};
 const float radius=Strides*BellKeeperWalkCycle/(2.f*PI);
 const auto start=GetTime();
 const auto capture=[&](const Enemy& actor,Rectangle crop){
  game.enemies.assign(1,actor);
  prepareLiveWorld();
  Image image=marshReviewImage(target);
  ImageCrop(&image,crop);
  return image;
 };
 const auto take=[&](Vector2 position,float yaw,int walkFrame,bool walking,float castAge){
  const V point=toWorld(position);
  const float health=enemyInfo(BellKeeper).health;
  Enemy actor{510,BellKeeper,point,point,health,health};
  auto& motion=actor.animation;
  motion.facingInitialized=motion.motionInitialized=true;
  motion.facingAngle=std::atan2(std::sin(yaw)*ActorGroundSquash,std::cos(yaw));
  motion.phase=float((walkFrame*Strides)%Orbit)/Orbit;
  motion.moving=walking;
  motion.moveBlend=walking?1.f:0.f;
  actor.abilityAge=castAge;
  const auto at=screen(point);
  return capture(actor,{at.x-108,at.y-182,216,220});
 };
 Image first{};
 bool passed=true;
 for(int sample=0;sample<=Orbit+castFrames&&passed;sample++){
  const bool walking=sample<=Orbit,closing=sample==Orbit;
  const int f=walking?sample:sample-1;
  const int walkFrame=walking?f%Orbit:0;
  const float turn=float(walkFrame)/Orbit;
  // Turn toward the right shoulder first, at full stride through the loop seam.
  const float yaw=.74f-2.f*PI*turn;
  const Vector2 position{center.x-radius*std::sin(yaw),center.y+radius*std::cos(yaw)*ActorGroundSquash};
  Image image=take(position,yaw,walkFrame,walking,walking?-1.f:(f-Orbit+.5f)/Fps);
  if(closing){
   passed=first.data&&image.data&&first.width==image.width&&first.height==image.height&&
          first.format==image.format&&!std::memcmp(first.data,image.data,GetPixelDataSize(image.width,image.height,image.format));
   std::ofstream(output/"keeper-loop-closure.txt")<<(passed?"PASS: first and virtual closing frames match pixel for pixel\n":
                                                        "FAIL: virtual closing frame differs from first\n");
  }else{
   if(f==0)first=ImageCopy(image);
   passed=ExportImage(image,(folder/TextFormat("%03d.png",f)).string().c_str());
  }
  UnloadImage(image);
 }
 if(first.data)UnloadImage(first);
 const auto still=output/"dzwonnik-still";
 fs::create_directories(still);
 for(int side:{1,-1})for(int angle=0;angle<=180&&passed;angle+=9){
  Image image=take(center,(90-side*angle)*PI/180.f,0,false,-1.f);
  passed=ExportImage(image,(still/TextFormat("%s-%03d.png",side>0?"right":"left",angle)).string().c_str());
  UnloadImage(image);
 }
 const auto left=output/"dzwonnik-skret-w-lewo";
 fs::create_directories(left);
 std::ofstream trace(left/"tor.tsv");
 trace<<"frame\tangle\thook_x\trim_x\n";
 const V origin=toWorld(center);
 const float health=enemyInfo(BellKeeper).health;
 Enemy actor{510,BellKeeper,origin,origin,health,health};
 actor.animation=keeperFrontMotion(9.f/32.f,false);
 for(int frame=0;frame<77&&passed;frame++){
  if(frame>=12)stepKeeperSide(actor,-1,1.f/60.f);
  const auto reading=keeperBellReading(actor);
  trace<<frame<<'\t'<<reading.angle<<'\t'<<reading.hook<<'\t'<<reading.rim<<'\n';
  Image image=capture(actor,{center.x-151,center.y-176,222,190});
  passed=ExportImage(image,(left/TextFormat("%03d.png",frame)).string().c_str());
  UnloadImage(image);
 }
 if(passed){
  game=Game(12593);game.activateField(WorldLocation::Swamp);
  game.player=marsh::Guardian+V{2.4f,1.15f};game.time=1.28f;game.messageTime=0;
  const auto found=std::find_if(game.enemies.begin(),game.enemies.end(),[](const Enemy& e){return e.type==BellKeeper;});
  passed=found!=game.enemies.end();
  if(passed){
   auto& placed=*found;
   placed.animation=keeperFrontMotion(0.f,false);
   prepareCanvas(1.2f);
   const auto at=screen(placed.pos);
   const auto pose=marsh_art::actorFrame(placed);
   const auto bell=marsh_art::keeper::bellPose(pose,marsh_art::buildSurface(pose));
   const auto local=marsh_art::keeper::rotate({0.f,14.f},bell.angle);
   const float scale=marsh_art::actorScale(pose.species);
   for(bool outline:{false,true}){
    mouse=outline?Vector2{at.x+(bell.anchor.x+local.x)*scale,at.y+(bell.anchor.y+local.y)*scale}:Vector2{-9900,-9900};
    renderScene();
    passed&=(hovered.kind==HoverKind::Enemy&&hovered.index==placed.id)==outline;
    const auto path=output/(outline?"Dzwonnica-pod-kursorem.png":"Dzwonnica.png");
    saveTexture(canvas,path.string());
    passed&=fs::exists(path);
   }
  }
 }
 std::ofstream(output/"review-seconds.txt")<<GetTime()-start;
 UnloadRenderTexture(target);
 return passed;
}

inline bool captureMarshMelee(const fs::path& output){
 if(!marsh_art::ready()||!marsh_art::leech::ready())return false;
 const auto target=LoadRenderTexture(WorldW,H);
 if(!target.id)return false;
 std::ofstream events(output/"melee-events.tsv");
 const auto begin=GetTime();
 constexpr float tick=1.f/60.f;
 constexpr int ReviewTicks=184;
 struct Take {int type;V bearing;const char* name;};
 constexpr Take takes[]={{MarshLeech,{.96f,-.44f},"pijawka"},
                        {BellKeeper,{.96f,-.44f},"dzwonnik"},
                        {BellKeeper,{.80f,.30f},"dzwonnik-skos"},
                        {BellKeeper,{-.94f,.37f},"dzwonnik-drugi-bok"},
                        {BellKeeper,{-.88f,-.47f},"dzwonnik-od-tylu"}};
 bool passed=true;
 for(const auto& take:takes){
  const int type=take.type;
  const int stride=type==BellKeeper?1:2;
  const V direction=normalized(take.bearing);
  prepareMarshBestiary();
  game.level=100;game.hp=game.maxHp();
  const float distanceToHero=type==MarshLeech?3.17f:2.70f;
  const float radius=enemyInfo(type).radius;
  const V base=game.player;
  V start{},hero{};
  bool found=false;
  for(int ring=0;ring<=14&&!found;ring++)for(int y=-ring;y<=ring&&!found;y++)for(int x=-ring;x<=ring&&!found;x++){
   const V at=base+V{float(x),float(y)};
   const V aim=at+direction*distanceToHero;
   if(!game.walkable(aim)||!game.enemyPositionClear(at,radius)||!game.clearEnemySegment(at,aim,radius))continue;
   start=at;hero=aim;found=true;
  }
  if(!found){passed=false;break;}
  game.player=hero;game.facing=direction*-1.f;
  game.animation.face(game.facing.x,game.facing.y);
  const V anchor=start+(hero-start)*.52f;
  const auto folder=output/take.name;
  fs::create_directories(folder);
  const float hp=enemyInfo(type).health;
  Enemy foe{510,type,start,start,hp,hp};
  foe.abilityCd=60.f;
  foe.animation.faceAim(direction.x,direction.y,true);
  game.enemies.assign(1,foe);
  auto& e=game.enemies.front();
  int wind=-1,hit=-1;
  float approach=0.f,wait=0.f,burst=0.f;
  Vector2 fistDelta{};
  for(int frame=0;frame<ReviewTicks/stride&&passed;frame++){
   for(int sub=0;sub<stride;sub++){
    const auto before=e.pos;
    const float preparation=e.windup;
    const float health=game.hp;
    game.sounds.clear();game.update(tick,{},false);
    game.effects.clear();game.messageTime=0.f;
    const int step=stride*frame+sub;
    if(wind<0&&e.windup>0.f)wind=step;
    if(hit<0&&game.hp<health){
     hit=step;
     if(type==BellKeeper){
      const auto pose=marsh_art::actorFrame(e);
      const auto mesh=marsh_art::buildSurface(pose);
      const auto body=screen(e.pos),target=screen(game.player);
      const float scale=marsh_art::actorScale(pose.species);
      for(const auto& arm:marsh_art::keeper::sleeves(pose,mesh))if(arm.side<0)
       fistDelta={body.x+arm.cuff.x*scale-target.x,body.y+arm.cuff.y*scale-(target.y-73.f)};
     }
    }
    const float travel=distance(before,e.pos);
    if(wind<0)approach+=travel;
    else if(type==MarshLeech&&preparation>0.f){
     if(e.windup>marsh_leech::BiteBurst)wait+=travel;
     else burst+=travel;
    }
    if(e.strike>0.f)e.attack=60.f;
   }
   prepareLiveWorld();
   Image image=marshReviewImage(target);
   const auto pos=screen(anchor);
   ImageCrop(&image,{pos.x-173,pos.y-226,346,287});
   passed=image.data&&image.width==346&&image.height==287&&
          ExportImage(image,(folder/TextFormat("%03d.png",frame)).string().c_str());
   UnloadImage(image);
  }
  events<<type<<'\t'<<wind<<'\t'<<hit<<'\t'<<approach<<'\t'<<wait<<'\t'<<burst<<'\t'<<take.name<<'\n';
  passed&=wind>=0&&hit>wind&&approach>.35f&&e.abilityCasts==0;
  if(type==MarshLeech)passed&=wait<.03f&&burst>.30f&&burst<.65f;
  else if(take.name==std::string_view("dzwonnik")){
   std::ofstream(output/"keeper-contact.txt")<<fistDelta.x<<'\t'<<fistDelta.y<<'\n';
   const float elapsed=(hit-wind)*tick;
   passed&=std::abs(fistDelta.x)<22.f&&std::abs(fistDelta.y)<22.f&&
           std::abs(elapsed-meleeWindup(type))<=tick+.0001f;
  }
  if(!passed)break;
 }
 std::ofstream(output/"review-seconds.txt")<<GetTime()-begin;
 UnloadRenderTexture(target);
 return passed;
}

inline bool checkLeechShadowOnMarshGround(std::ostream& report){
 prepareMarshBestiary();
 const Vector2 anchor{375,453};
 const V position=toWorld(anchor);
 Enemy leech{510,MarshLeech,position,position,100,100};
 auto& motion=leech.animation;
 motion.motionInitialized=motion.facingInitialized=true;
 const auto target=LoadRenderTexture(WorldW,H);
 if(!target.id)return false;
 int minimum=WorldW*H;
 for(int view=0;view<8;view++)for(bool walking:{false,true}){
  motion.phase=.51f;
  motion.moving=walking;motion.moveBlend=walking?1.f:0.f;
  const float yaw=view*PI*.25f;
  motion.facingAngle=std::atan2(std::sin(yaw)*ActorGroundSquash,std::cos(yaw));
  prepareLiveWorld();
  game.enemies.push_back(leech);
  const auto bare=marshReviewImage(target);
  prepareLiveWorld();
  const auto cast=marshReviewImage(target);
  game.enemies.clear();
  const auto* lit=static_cast<const Color*>(bare.data);
  const auto* shade=static_cast<const Color*>(cast.data);
  int pixels=0;
  if(lit&&shade)for(int y=414;y<488;y++)for(int x=285;x<465;x++){
   const int i=y*WorldW+x;
   pixels+=int(lit[i].r)+lit[i].g+lit[i].b-int(shade[i].r)-shade[i].g-shade[i].b>=18;
  }
  minimum=std::min(pixels,minimum);
  UnloadImage(bare);UnloadImage(cast);
 }
 UnloadRenderTexture(target);
 report<<"Leech shadow visible beside the composited body: at least "<<minimum<<" darkened ground pixels\n";
 return minimum>=80;
}

enum class MarshBestiaryView { Full, Falls, ToadFall };

inline bool captureMarshBestiary(const fs::path& output,MarshBestiaryView kind=MarshBestiaryView::Full){
 prepareMarshBestiary();
 if(!marsh_art::ready())return false;
 const auto target=LoadRenderTexture(WorldW,H);
 if(!target.id)return false;
 const bool toadOnly=kind==MarshBestiaryView::ToadFall;
 const bool fallsOnly=kind!=MarshBestiaryView::Full;
 const auto framesPath=output/(toadOnly?"upadek-ropuchy":fallsOnly?"upadki-mokradel":"bestiariusz-mokradel");
 fs::create_directories(framesPath);
 const int fps=toadOnly?48:24,orbitFrames=4*fps,hold=toadOnly?11:9;
 constexpr int Attack=34,Death=36,FallFrames=65;
 constexpr Vector2 centers[]={{318,386},{713,386},{318,624},{713,624}};
 constexpr float toadYaw[]={PI*.5f-.22f,.15f,PI*.5f+.63f,-PI*.5f};
 constexpr float cycle[]={PeatToadHopCycle,MarshLeechCrawlCycle,35.f,83.f};
 constexpr int steps[]={4,7,7,3};
 LeechReviewStep crawl;
 for(int frame=0;frame<2*orbitFrames;frame++)crawl.step(frame,orbitFrames);
 const auto start=GetTime();
 bool passed=true;
 for(int frame=0;frame<(fallsOnly?FallFrames:orbitFrames+Attack+Death)&&passed;frame++){
  game.enemies.clear();
  const bool walking=!fallsOnly&&frame<orbitFrames,dying=frame>=(fallsOnly?hold:orbitFrames+Attack);
  const float orbit=walking?frame*2.f*PI/orbitFrames:2.f*PI;
  const float time=float(frame-orbitFrames)/fps;
  if(walking)crawl.step(frame+2*orbitFrames,orbitFrames);
  for(int i=0;i<int(std::size(centers));i++){
   const int type=toadOnly?PeatToad:PeatToad+i;
   const float yaw=orbit+.38f;
   const float pathAngle=toadOnly?toadYaw[i]:type==MarshLeech?orbit:yaw;
   const float radius=toadOnly?0.f:steps[i]*cycle[i]/(2.f*PI);
   const V point=toWorld({centers[i].x+radius*std::sin(pathAngle),
                         centers[i].y-radius*std::cos(pathAngle)*ActorGroundSquash});
   const float health=enemyInfo(type).health;
   Enemy actor{510+i,type,point,point,health,health};
   auto& motion=actor.animation;
   motion.facingInitialized=motion.motionInitialized=true;
   motion.moving=walking;motion.moveBlend=walking?1.f:0.f;
   motion.phase=std::fmod(orbit*steps[i]/(2.f*PI),1.f);
   motion.facingAngle=std::atan2(std::sin(pathAngle)*ActorGroundSquash,std::cos(pathAngle));
   if(walking&&type==MarshLeech){
    motion.phase=crawl.phase;motion.facingAngle=crawl.heading;actor.crawlGrip=crawl.grip;
   }
   if(dying){
    actor.alive=false;actor.hp=0;
    actor.deathMotion=motion;actor.deathDirection={.35f,-.65f};
    actor.deathElapsed=float(frame-(fallsOnly?hold:orbitFrames+Attack))/fps;
    if(actor.deathElapsed>=enemy_death::endTime(type))actor.deathElapsed=-1;
   }else if(!walking&&!fallsOnly){
    const float windup=meleeWindup(type),recovery=meleeRecovery(type);
    const float contact=meleeWindup(BellKeeper)+.04f;
    actor.windup=time>=contact-windup&&time<contact?contact-time:0.f;
    actor.strike=time>=contact?std::max(0.f,contact+recovery-time):0.f;
   }
   game.enemies.push_back(actor);
  }
  prepareLiveWorld();
  Image image=marshReviewImage(target);
  ImageCrop(&image,{218,209,627,475});
  passed=ExportImage(image,(framesPath/TextFormat("%03d.png",frame)).string().c_str());
  UnloadImage(image);
 }
 std::ofstream(output/"review-seconds.txt")<<GetTime()-start;
 UnloadRenderTexture(target);
 return passed;
}

template<class Check>
void verifyMarshRoad(Check check,std::ostream& report){
 const auto texture=marsh_art::roadDetail;
 check(texture.id&&texture.width==512&&texture.height==512&&texture.mipmaps>1,
       "the marsh causeway material loads with its full mip chain");
 if(!marsh_art::floorReady||!texture.id)return;
 const Game saved=game;
 const float scale=renderScale;
 prepareCanvas(1);
 game.activateField(WorldLocation::Swamp);game.player=marsh::Ferry;game.time=1.28f;
 const auto origin=screenFlat({0,0});
 const auto target=LoadRenderTexture(WorldW,H);
 const auto ground=[&]{
  BeginTextureMode(target);marsh_art::ground();EndTextureMode();
  Image pixels=LoadImageFromTexture(target.texture);ImageFlipVertical(&pixels);return pixels;
 };
 const Image trail=ground();
 marsh_art::roadDetail={};
 const Image fallback=ground();
 marsh_art::roadDetail=texture;
 int onTrail=0,painted=0,outside=0;
 const auto* a=static_cast<const Color*>(trail.data);
 const auto* b=static_cast<const Color*>(fallback.data);
 if(a&&b)for(int y=15;y<H-15;y+=4)for(int x=15;x<WorldW-15;x+=4){
  const float u=(x+.5f-origin.x)/80.f,v=(y+.5f-origin.y)/40.f;
  const float dist=marsh::road({u+v,v-u});
  const int i=y*WorldW+x;
  const int delta=std::max({std::abs(int(a[i].r)-b[i].r),std::abs(int(a[i].g)-b[i].g),std::abs(int(a[i].b)-b[i].b)});
  if(dist<.77f){onTrail++;painted+=delta>3;}
  if(dist>3.32f)outside+=delta>0;
 }
 report<<"Marsh causeway material pixels / tested pixels, changes beyond the verge: "
       <<painted<<'/'<<onTrail<<", "<<outside<<'\n';
 check(onTrail>240&&painted>.60f*onTrail&&outside==0,
       "painted silt and gravel affect the road and taper out into the surrounding peat");
 UnloadImage(trail);UnloadImage(fallback);UnloadRenderTexture(target);
 game=saved;prepareCanvas(scale);
}

template<class Check>
void verifyMarshWater(Check check,std::ostream& report){
 const auto& texture=marsh_art::waterDetail;
 check(texture.id&&texture.width==512&&texture.height==512&&texture.mipmaps>1,
       "marsh uses the seamless water material and its mipmaps");
 if(!marsh_art::floorReady||!texture.id)return;
 const auto savedGame=game;
 const float oldScale=renderScale;
 prepareCanvas(1);
 game=Game{};game.activateField(WorldLocation::Swamp);game.player={24.5f,97.5f};
 const auto target=LoadRenderTexture(WorldW,H);
 const auto sample=[&](float time){
  game.time=time;
  BeginTextureMode(target);marsh_art::ground();EndTextureMode();
  Image image=LoadImageFromTexture(target.texture);ImageFlipVertical(&image);return image;
 };
 constexpr float beginning=.5f;
 const auto origin=screenFlat({0,0});
 constexpr float next=beginning+.83f;
 const Image still=sample(beginning),later=sample(next),
              wrapped=sample(beginning+marsh_water_data::Period);
 constexpr auto& keys=marsh_water_data::Breaker;
 float withoutFoam[std::size(keys)][4];
 for(std::size_t i=0;i<std::size(keys);i++){
  std::copy_n(keys[i],3,withoutFoam[i]);
  withoutFoam[i][3]=0.f;
 }
 SetShaderValueV(marsh_art::floorShader,marsh_art::breakerLoc,withoutFoam,SHADER_UNIFORM_VEC4,int(std::size(keys)));
 const Image calmStart=sample(beginning),calmLater=sample(next);
 SetShaderValueV(marsh_art::floorShader,marsh_art::breakerLoc,keys,SHADER_UNIFORM_VEC4,int(std::size(keys)));
 game.player=game.player+V{1.f,-.5f};
 const auto movedOrigin=screenFlat({0,0});
 const Image moved=sample(beginning);
 const int dx=int(movedOrigin.x-origin.x),dy=int(movedOrigin.y-origin.y);
 const auto rgbDelta=[](Color a,Color b){
  return std::max({std::abs(int(a.r)-b.r),std::abs(int(a.g)-b.g),std::abs(int(a.b)-b.b)});
 };
 const auto at=[](Image image,int x,int y){return static_cast<const Color*>(image.data)[y*WorldW+x];};
 int deepPixels=0,animated=0,loopDelta=0,shiftSamples=0,shiftErrors=0;
 int foamPixels=0,foamChanges=0,outsideFoam=0;
 for(int y=64;y<H-64;y+=4)for(int x=72;x<WorldW-72;x+=4){
  const float u=(x+.5f-origin.x)/80.f,v=(y+.5f-origin.y)/40.f;
  const float shore=marsh::shore({u+v,v-u});
  const Color before=at(still,x,y),after=at(later,x,y);
  const bool foamAtStart=rgbDelta(before,at(calmStart,x,y))>=14;
  const bool foamAtEnd=rgbDelta(after,at(calmLater,x,y))>=14;
  foamPixels+=foamAtStart||foamAtEnd;
  foamChanges+=foamAtStart!=foamAtEnd;
  outsideFoam+=(shore>=1.2f||shore<=-3.6f)&&(foamAtStart||foamAtEnd);
  loopDelta=std::max(loopDelta,rgbDelta(before,at(wrapped,x,y)));
  if(shore<.7f){
   shiftSamples++;
   shiftErrors+=rgbDelta(before,at(moved,x+dx,y+dy))>2;
  }
  if(shore>-2.f)continue;
  deepPixels++;
  animated+=rgbDelta(before,after)>=3;
 }
 report<<"Marsh water changing pixels / tested pixels, loop difference, shifted samples: "
       <<animated<<'/'<<deepPixels<<", "<<loopDelta<<", "<<shiftErrors<<'\n';
 check(deepPixels>1000&&animated>.27f*deepPixels,"visible waves and fine ripples animate in the played world");
 check(loopDelta<=1,"the water returns to its first pose with no seam at the loop");
 check(shiftErrors<.004f*shiftSamples,"moving the camera leaves the wave pattern at the same world location");
 report<<"Shore foam visible samples, changed samples, outside shallow water: "
       <<foamPixels<<", "<<foamChanges<<", "<<outsideFoam<<'\n';
 check(foamPixels>=16&&foamChanges>=12&&outsideFoam==0,
       "short patches of foam appear and dissipate along the bank on the actual GPU surface");
 const int peak=int(std::max_element(std::begin(keys),std::end(keys),[](const auto& a,const auto& b){
  return a[3]<b[3];
 })-std::begin(keys));
 bool washCoherent=peak>=16&&peak<=22&&keys[peak][3]>.70f&&keys[0][1]==0.f&&keys[30][1]==0.f&&
                   keys[0][3]==0.f&&keys[30][3]==0.f&&keys[30][2]>keys[peak][2]+.5f;
 for(int i=1;i<=30;i++){
  washCoherent&=keys[i][0]<=keys[i-1][0]+.0001f;
  if(i<=peak&&keys[i][3]>.07f)washCoherent&=std::abs(keys[i][0]-keys[i][2])<.17f;
  if(i>peak)washCoherent&=keys[i][2]>=keys[i-1][2]&&keys[i][3]<=keys[i-1][3];
 }
 check(washCoherent,"shore foam begins at the arriving crest and recedes into the shallows as it fades");
 for(Image image:{still,later,wrapped,moved,calmStart,calmLater})UnloadImage(image);
 UnloadRenderTexture(target);game=savedGame;prepareCanvas(oldScale);
}

inline bool captureMarshRoad(const fs::path& output){
 game=Game(12593);game.activateField(WorldLocation::Swamp);
 welcome=paused=help=false;intro={};towerStory={};game.messageTime=0;
 mouse={-9900,-9900};hovered={};game.time=1.28f;prepareCanvas(1);
 const auto target=LoadRenderTexture(WorldW,H);
 if(!target.id)return false;
 const double start=GetTime();
 bool passed=true;
 const std::pair<const char*,V> places[]={
  {"Przystan",marsh::Ferry+V{4.5f,2.5f}},
  {"Grobla",marsh::Arrival+V{2.3f,-1.7f}},
  {"Torfowe-Laki",marsh::Peat+V{2,-3.5f}}
 };
 for(const auto& [name,position]:places){
  game.player=position;
  prepareLiveWorld();
  Image shot=marshReviewImage(target);
  if(!shot.data){passed=false;break;}
  passed&=ExportImage(shot,(output/(std::string(name)+".png")).string().c_str());
  UnloadImage(shot);
 }
 std::ofstream(output/"review-seconds.txt")<<GetTime()-start;
 UnloadRenderTexture(target);
 return passed;
}

inline bool captureMarshWater(const fs::path& output){
 prepareMarshBestiary();
 const auto porch=marsh::FishingHuts[1].pos;
 game.player=porch+V{1.5f,1.5f};
 if(!game.walkable(game.player))game.player=porch+marsh::HutPorch;
 game.animation.direction=Direction::NE;
 const auto target=LoadRenderTexture(WorldW,H);
 if(!target.id)return false;
 constexpr int Fps=20,FrameCount=int(marsh_water_data::Period*Fps+.5f);
 const double start=GetTime();
 bool passed=true;
 const std::pair<const char*,V> places[]={{"tafla",game.player},{"rozlewisko",{39.5f,103.5f}}};
 for(const auto& [name,position]:places){
  game.player=position;
  const auto frames=output/name;
  fs::create_directories(frames);
  for(int f=0;f<FrameCount&&passed;f++){
   game.time=float(f)/Fps;
   prepareLiveWorld();
   Image image=marshReviewImage(target);
   if(!image.data){passed=false;break;}
   ImageCrop(&image,{242,26,796,632});
   passed=ExportImage(image,(frames/TextFormat("%03d.png",f)).string().c_str());
   UnloadImage(image);
  }
 }
 std::ofstream(output/"review-seconds.txt")<<GetTime()-start;
 UnloadRenderTexture(target);
 return passed;
}

bool runGraphicsQA(const char* marshReview=nullptr){
 fs::create_directories("qa-v21");std::ofstream report("qa-v21/graphics-tests.txt");int checks=0,failures=0;
 auto check=[&](bool ok,const char* label){checks++;failures+=!ok;report<<(ok?"PASS: ":"FAIL: ")<<label<<'\n';report.flush();};
 check(marsh_art::floorReady,"marsh terrain shader compiles and binds shoreline, peat, map size and time on this GPU");
 verifyMarshRoad(check,report);
 verifyMarshWater(check,report);
 check(marsh_art::scenery.id&&marsh_art::scenery.width==1800&&marsh_art::scenery.height==1380&&
       propArt[MarshFishingHut].texture.width==720&&propArt[MarshFishingHut].texture.height==920&&
       std::any_of(propMasks[MarshFishingHut].begin(),propMasks[MarshFishingHut].end(),[](auto pixel){return pixel!=0;}),
       "fishing hut has its high-resolution scenery cell and a selectable silhouette");
 check(!audioSystem.available,"graphics diagnostic opens no audio device");
 verifySprintArt(check);
 verifyFallenArt(check);
 const fs::path keeperPlates=marshReview&&*marshReview&&std::getenv("EMBERFALL_MARSH_MELEE_REVIEW")?
                            fs::path(marshReview)/"warstwy-dzwonnika":fs::path{};
 verifyMarshActors(check,report,keeperPlates);
 verifyJackalTurn(check,report);
 {
  const double started=GetTime();
  int count=0;
  bool intact=true;
  const auto texture=inventory_icons::weaponAtlas.texture;
  Image atlas=LoadImageFromTexture(texture);
  ImageFlipVertical(&atlas);
  const int tile=inventory_icons::WeaponCell,columns=inventory_icons::WeaponColumns;
  std::array<std::vector<std::vector<unsigned char>>,ItemKindCount> masks;
  for(int i=1;i<ItemKindCount;i++){
   const Kind kind=Kind(i),shape=archetype(kind);
   const int slot=inventory_icons::weaponCell(kind);
   if(slot<0)continue;
   count++;
   if(shape==Kind::Axe)intact&=actor_art::hero_weapon_art::axeFaces[i].count==8;
   if(shape==Kind::Spear)intact&=actor_art::hero_weapon_art::spearFaces[i-FirstSpear].count==5;
   if(shape==Kind::Sword||shape==Kind::Dagger)intact&=actor_art::hero_weapon_art::bladeFaces[i].count==7;
   const int x=slot%columns*tile,y=slot/columns*tile;
   std::vector<unsigned char> mask;
   int visible=0,border=0;
   for(int v=0;v<tile;v++)for(int u=0;u<tile;u++){
    const bool solid=GetImageColor(atlas,x+u,y+v).a>140;
    visible+=solid;border+=solid&&(u<2||v<2||u>=tile-2||v>=tile-2);
    mask.push_back(solid);
   }
   intact&=visible>160&&border==0;
   auto& seen=masks[int(shape)];
   intact&=std::find(seen.begin(),seen.end(),mask)==seen.end();
   seen.push_back(std::move(mask));
  }
  report<<"Shared weapon silhouettes: "<<count<<'\n';
  check(texture.id&&count==47&&intact,"every weapon uses its distinct, complete shared silhouette in the inventory and on the hero");
  ExportImage(atlas,"qa-v21/weapon-icons.png");UnloadImage(atlas);
  report<<"Weapon icon render and export: "<<GetTime()-started<<" s\n";
 }
 {
  const double started=GetTime();
  RenderTexture2D sheet=LoadRenderTexture(1120,584);
  BeginTextureMode(sheet);ClearBackground(Ink);
  const std::array<Kind,3> weapons={Kind::Dagger,Kind::Axe,Kind::Spear};
  const char* labels[]={"SZTYLET","TOPÓR","WŁÓCZNIA"};
  for(int row=0;row<3;row++){
   center(labels[row],63,103+row*185.f,15,Gold);
   for(int pose=0;pose<5;pose++)for(int angle=0;angle<2;angle++){
    AnimationState state{};state.direction=angle?Direction::N:Direction::S;
    state.moving=state.motionInitialized=true;state.phase=.16f;state.moveBlend=1;
    state.swordStow=state.runBlend=pose*.25f;
    const float x=176+pose*187.f+angle*83,y=147+row*185.f;
    actor_art::draw(0,x,y,1.22f,state,0,false,angle!=0,weapons[row]);
   }
  }
  EndTextureMode();saveTexture(sheet,"qa-v21/weapon-stow.png");UnloadRenderTexture(sheet);
  sheet=LoadRenderTexture(1400,650);
  BeginTextureMode(sheet);ClearBackground(Ink);
  const std::array<Kind,6> fittings={Kind::Axe,Kind::OathAxe,Kind::BasaltCleaver,Kind::Spear,Kind::BriarSpear,Kind::DawnSpear};
  for(int i=0;i<int(fittings.size());i++){
   const Kind kind=fittings[i];
   const float x=(i%3)*462.f,y=(i/3)*320.f;
   inventory_icons::draw(item(kind),x+63,y+155,2.f,1);
   for(int view=0;view<2;view++){
    AnimationState state{};
    state.moving=state.motionInitialized=true;state.phase=.27f;
    state.direction=view?Direction::E:Direction::N;
    state.swordStow=state.runBlend=state.moveBlend=1;
    actor_art::draw(0,x+181+view*148,y+271,2.65f,state,0,false,false,kind);
   }
   center(itemName(item(kind)),x+230,y+291,15,Gold);
  }
  EndTextureMode();saveTexture(sheet,"qa-v21/weapon-back-fit.png");UnloadRenderTexture(sheet);
  report<<"Weapon pose render and export: "<<GetTime()-started<<" s\n";
  for(Kind kind:weapons){
   bool contact=true,stored=true,feet=true,flat=true;
   for(int gait=0;gait<12;gait++)for(int frame=0;frame<=36;frame++){
    const float phase=frame/36.f;
    auto natural=hero_motion::evaluate(gait/12.f,1,phase,1);
    auto pose=natural;
    float slide=0;
    if(kind==Kind::Spear)slide=spear_motion::apply(pose,kind,-1,1,0);
    else hero_weapon_motion::carry(pose,kind);
    auto mount=weapon_stow::apply(pose,natural,kind,phase,slide);
    using namespace hero_motion;
    if(phase<.5f)contact&=length(mount.grip-pose.world[data::HandR].p)<.02f;
    if(phase>=.66f){
     const int anchor=kind==Kind::Dagger?data::Pelvis:data::Spine;
     stored&=length(mount.grip-pose.point(anchor,weapon_stow::socket(kind)))<.02f;
     stored&=length(mount.axis-pose.vector(anchor,weapon_stow::storedAxis(kind)))<.02f;
     if(kind==Kind::Dagger)stored&=mount.daggerVisible<.125f;
     else{
      const Vec side=pose.vector(data::Spine,{1,0,0});
      const Vec forward=pose.vector(data::Spine,{0,1,0});
      const auto dot=[](Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;};
      flat&=std::abs(dot(mount.axis,forward))<.015f&&std::abs(dot(mount.across,forward))<.015f;
      if(kind==Kind::Axe)flat&=dot(mount.across,side)<-.98f;
     }
    }
    for(int foot:{data::FootL,data::FootR})feet&=length(pose.world[foot].p-natural.world[foot].p)<.01f;
   }
   check(contact&&stored&&feet,"weapon follows the grip and then its mount while gait keeps both feet independent");
   if(kind!=Kind::Dagger)check(flat,"back-stowed weapon follows the plane of the torso and the axe blade points left from the rear");
   Game test;test.enemies.clear();test.props.clear();test.equipment[0]=item(kind);test.player={20,20};
   for(int f=0;f<44;f++)test.update(1.f/60,{1,0},false,true);
   const bool stowed=test.animation.swordStow==1;
   test.update(1.f/60,{1,0},false,false);const bool begins=test.animation.swordStow<1&&test.animation.swordStow>.9f;
   for(int f=0;f<44;f++)test.update(1.f/60,{1,0},false,false);
   check(stowed&&begins&&test.animation.swordStow==0,"running stows the weapon and walking reverses the gesture");
   test.animation.swordStow=1;
   check(test.attack()&&test.animation.swordStow==0,"combat draws the equipped melee weapon immediately");
  }
 }
 {
  const double started=GetTime();
  using namespace hero_motion;
  for(Kind weapon:{Kind::Sword,Kind::Axe,Kind::Dagger,Kind::None}){
   bool contact=true,continuous=true,stored=true,limbs=true;
   float maxJump=0,minNormalDot=1;
   for(int gait=0;gait<12;gait++){
    hero_motion::Transform previous{};
    for(int frame=0;frame<=36;frame++){
     const float phase=frame/36.f;
     auto pose=evaluate(gait/12.f,1,phase,.3f);
     const Pose untwisted=pose;
     if(weapon==Kind::Sword)hero_sheath::apply(pose,phase);
     const Pose natural=pose;
     const auto mount=shield_stow::apply(pose,weapon,phase,12.3f,true,weapon==Kind::Sword?&untwisted:nullptr);
     const Vec wrist=pose.world[data::HandL].p,elbow=pose.world[data::ForearmL].p;
     if(phase<=.625f)contact&=length(mount.p-wrist-rotate(mount.q,shield_stow::HeldOffset))<.025f;
     if(phase>=.75f)stored&=length(mount.p-pose.point(data::Spine,shield_stow::socket(weapon,12.3f)))<.025f;
     limbs&=std::abs(length(wrist-elbow)-13)<.025f&&
            std::abs(length(elbow-pose.world[data::UpperArmL].p)-13)<.025f&&
            length(natural.world[data::FootL].p-pose.world[data::FootL].p)<.025f&&
            length(natural.world[data::HandR].p-pose.world[data::HandR].p)<.025f;
     if(frame>0){
      maxJump=std::max(maxJump,length(mount.p-previous.p));
      const auto a=rotate(previous.q,{0,1,0}),b=rotate(mount.q,{0,1,0});
      minNormalDot=std::min(minNormalDot,a.x*b.x+a.y*b.y+a.z*b.z);
     }
     previous=mount;
    }
   }
   continuous=maxJump<7.f&&minNormalDot>.84f;
   report<<"Shield weapon "<<int(weapon)<<": maximum step "<<maxJump<<", minimum facing dot "<<minNormalDot<<'\n';
   check(continuous&&contact&&stored&&limbs,
         "shield stays on the solved left hand during a continuous arc and seats on the spine before release");
  }
  auto sheet=render_targets::colorOnly(1728,620);
  BeginTextureMode(sheet);ClearBackground(Ink);
  for(int stage=0;stage<=8;stage++)for(int view=0;view<2;view++){
   AnimationState state;
   state.direction=view?Direction::NW:Direction::SE;
   state.moving=state.motionInitialized=true;state.phase=.2f;state.moveBlend=1;
   state.swordStow=state.runBlend=stage/8.f;
   actor_art::draw(0,96+stage*192.f,270+view*284.f,2.4f,state,0,false,true,Kind::Sword);
  }
  EndTextureMode();saveTexture(sheet,"qa-v21/shield-stow.png");UnloadRenderTexture(sheet);
  report<<"Shield motion render and export: "<<GetTime()-started<<" s\n";
 }
 {
  const double started=GetTime();
  auto sheet=LoadRenderTexture(1200,796);
  BeginTextureMode(sheet);ClearBackground(Ink);
  txt("TARCZE I HEŁMY TRZECH KRAIN",28,21,24,Gold);
  center("Przód",419,55,15,Muted);center("Profil",656,55,15,Muted);
  center("Bieg od tyłu",927,55,15,Muted);
  constexpr Kind shields[]={Kind::IronwoodRoundshield,Kind::SunwheelShield,Kind::ObsidianRoundshield};
  constexpr Kind helmets[]={Kind::RivetedGreathelm,Kind::SunwardHelm,Kind::AshenVisor};
  bool atlasAvailable=true;
  for(int realm=0;realm<3;realm++){
   const float y=91+realm*225.f;
   DrawLine(28,int(y),1172,int(y),Line);
   const auto shield=item(shields[realm]),helmet=item(helmets[realm]);
   atlasAvailable&=inventory_icons::draw(shield,62,y+62,1.7f,1);
   atlasAvailable&=inventory_icons::draw(helmet,62,y+145,1.7f,1);
   txt(itemName(shield),103,y+51,15,Text);txt(itemName(helmet),103,y+134,15,Text);
   const std::array<Item,6> gear{item(Kind::Sword),helmet,shield,item(Kind::Armor),item(Kind::Boots),Item{}};
   for(int view=0;view<3;view++){
    AnimationState pose{};
    pose.direction=view==0?Direction::S:view==1?Direction::E:Direction::N;
    if(view==2){pose.moving=pose.motionInitialized=true;pose.phase=.19f;pose.runBlend=pose.swordStow=pose.moveBlend=1;}
    actor_art::draw(0,419+view*247.f,y+190,2.05f,pose,0,false,false,Kind::Sword,false,BLANK,nullptr,-1,-1,-1,3,false,&gear);
   }
  }
  EndTextureMode();
  check(atlasAvailable,"all six new protective items are available through the live inventory atlas");
  saveTexture(sheet,"qa-v21/protective-gear.png");UnloadRenderTexture(sheet);

  sheet=LoadRenderTexture(1110,405);
  BeginTextureMode(sheet);ClearBackground(Ink);
  txt("KAPTURY WĘDROWCA",26,19,24,Gold);
  constexpr Kind looks[]={Kind::None,Kind::WebCowl,Kind::SlimeCowl,Kind::WolfHood,Kind::BanditHelm};
  for(int column=0;column<5;column++){
   const int x=column*216+24;
   const Kind kind=looks[column];
   center(column==0?"Bez kaptura":itemName(item(kind)),x+99,61,15,Text);
   const std::array<Item,6> gear{Item{},kind==Kind::None?Item{}:item(kind),Item{},item(Kind::Armor),Item{},Item{}};
   for(int view=0;view<3;view++){
    const int y=92+104*view;
    BeginScissorMode(x,y,198,95);
    AnimationState pose{};pose.direction=view==0?Direction::S:view==1?Direction::E:Direction::N;
    actor_art::draw(0,x+99.f,y+276.f,3.15f,pose,0,false,false,Kind::None,false,BLANK,nullptr,-1,-1,-1,3,false,&gear);
    EndScissorMode();
   }
  }
  EndTextureMode();saveTexture(sheet,"qa-v21/hood-profiles.png");UnloadRenderTexture(sheet);

  sheet=LoadRenderTexture(1420,486);
  BeginTextureMode(sheet);ClearBackground(Ink);
  txt("HEŁMY OTWARTE",24,18,24,Gold);
  bool openIcons=true;
  for(int column=0;column<int(OpenHelmetKinds.size());column++){
   const int x=column*199+14;
   const auto helmet=item(OpenHelmetKinds[column]);
   openIcons&=inventory_icons::draw(helmet,x+97.f,83,1.4f,1);
   center(itemName(helmet),x+97.f,120,13,Text);
   const std::array<Item,6> gear{Item{},helmet,Item{},item(Kind::Armor),Item{},Item{}};
   for(int view=0;view<3;view++){
    const int y=145+111*view;
    BeginScissorMode(x,y,193,100);
    AnimationState pose{};pose.direction=view==0?Direction::S:view==1?Direction::E:Direction::N;
    actor_art::draw(0,x+97.f,y+276.f,3.15f,pose,0,false,false,Kind::None,false,BLANK,nullptr,-1,-1,-1,3,false,&gear);
    EndScissorMode();
   }
  }
  EndTextureMode();
  check(openIcons,"all seven open helmets use their worn design in the live inventory atlas");
  saveTexture(sheet,"qa-v21/open-helmets.png");UnloadRenderTexture(sheet);
  Image iconAtlas=LoadImageFromTexture(inventory_icons::gearAtlas.texture);
  if(iconAtlas.data){
   const auto* colors=static_cast<const Color*>(iconAtlas.data);
   constexpr int cell=inventory_icons::Cell;
   for(int x0=0;x0<iconAtlas.width;x0+=cell){
    int painted=0,edge=0;
    for(int y=0;y<cell;y++)for(int x=0;x<cell;x++){
     const int alpha=colors[y*iconAtlas.width+x0+x].a;
     painted+=alpha>30;
     edge+=alpha>0&&(x<4||y<4||x>=cell-4||y>=cell-4);
    }
    check(painted>90&&edge==0,"a shared helmet or shield icon has complete art and transparent padding");
   }
   UnloadImage(iconAtlas);
  }
  report<<"Protective gear render and export: "<<GetTime()-started<<" s\n";
 }
 {
  const double started=GetTime();
  auto sheet=LoadRenderTexture(1200,966);
  BeginTextureMode(sheet);ClearBackground(Ink);
  txt("WŁÓCZNIE WĘDROWCA",24,18,24,Gold);
  const char* columns[]={"Chód", "Pchnięcie", "Bieg z bronią na plecach"};
  for(int i=0;i<3;i++)center(columns[i],400+i*268.f,52,15,Muted);
  for(int row=0;row<SpearCount;row++){
   const auto spear=item(Kind(FirstSpear+row));
   const float y=79+row*176.f;
   DrawLine(24,int(y),1175,int(y),Line);
   icon(spear,65,y+81,1.6f);
   txt(itemName(spear),116,y+76,15,Text);
   const std::array<Item,6> gear{spear,Item{},Item{},item(Kind::Armor),item(Kind::Boots),Item{}};
   for(int view=0;view<3;view++){
    AnimationState pose{};pose.direction=view==2?Direction::NW:Direction::E;
    pose.moving=pose.motionInitialized=view!=1;pose.phase=.29f;pose.moveBlend=pose.moving?1.f:0.f;
    if(view==2)pose.runBlend=pose.swordStow=1;
    const float swing=view==1?float(SpearImpactFrame)/SpearFrames:-1.f;
    actor_art::draw(0,400+view*268.f,y+155,1.64f,pose,0,false,false,Kind::Spear,false,BLANK,nullptr,-1,swing,-1,3,false,&gear);
   }
  }
  EndTextureMode();saveTexture(sheet,"qa-v21/spear-proportions.png");UnloadRenderTexture(sheet);
  report<<"Spear proportions render and export: "<<GetTime()-started<<" s\n";
 }
 {
  const double started=GetTime();
  const auto& power=powerAttack(PowerStyle::Spear);
  auto sheet=LoadRenderTexture(1100,435);
  BeginTextureMode(sheet);ClearBackground(Ink);
  txt("PUNKT TRAFIENIA WŁÓCZNI",24,16,24,Gold);
  const char* labels[]={"Zwykły atak", "Mocny atak po przytrzymaniu LPM"};
  Game sample;
  for(bool charged:{false,true}){
   const float progress=charged?power.contact/power.duration:float(SpearImpactFrame)/SpearFrames;
   const auto style=charged?PowerStyle::Spear:PowerStyle::Count;
   const float y=charged?396.f:221.f;
   txt(labels[int(charged)],24,y-141,15,Text);
   bool allTipsMatch=true;
   for(int id=FirstSpear;id<FirstSpear+SpearCount;id++)for(int dir=0;dir<8;dir++){
    sample.equipment[0]=item(Kind(id));
    sample.animation.direction=Direction(dir);
    sample.animation.facingInitialized=true;
    sample.animation.facingAngle=dir*PI/4;
    sample.animation.idleTime=.6f;
    const Vector2 feet{360.f+(id-FirstSpear)*159.f,y};
    const auto contact=sample.spearContact(charged);
    const Vector2 tip=power_fx::spearPoint(feet,contact,1);
    const auto draw=[&](const Vector2* probe){
     return actor_art::draw(0,feet.x,feet.y,1,sample.animation,std::sin(progress*PI),false,false,Kind::Spear,false,
         BLANK,probe,-1,progress,-1,3,false,&sample.equipment,-1,-1,0,-1,style,progress);
    };
    // The point lies on an edge that the strict triangle hit test can exclude.
    // Check nearby subpixel points in several directions for foreshortened tips.
    bool onSpear=draw(&tip);
    for(float radius:{.6f,1.2f,1.8f})for(int step=0;step<16&&!onSpear;step++){
     const float angle=step*PI/8;
     const Vector2 samplePoint{tip.x+radius*std::cos(angle),tip.y+radius*std::sin(angle)};
     onSpear=draw(&samplePoint);
    }
    allTipsMatch&=onSpear;
    if(!onSpear)report<<"Spear tip at "<<tip.x<<','<<tip.y<<", item "<<id<<", facing "<<dir<<", charged "<<charged<<'\n';
    if(dir==int(Direction::E)){
     draw(nullptr);
     DrawCircleLines(int(tip.x),int(tip.y),6,Green);
     DrawCircleV(tip,1.5f,Green);
    }
   }
   check(allTipsMatch,"ordinary and charged world hit endpoints lie on the drawn blade tips of all five spear profiles");
  }
  EndTextureMode();saveTexture(sheet,"qa-v21/spear-contact.png");UnloadRenderTexture(sheet);
  report<<"Spear contact render and export: "<<GetTime()-started<<" s\n";
 }
 {
  const double started=GetTime();
  auto sheet=LoadRenderTexture(1510,762);
  BeginTextureMode(sheet);ClearBackground(Ink);
  txt("BESTIE WIELKIEJ KNIEI",24,16,24,Gold);
  const char* captions[]={"Wilk · chód", "Wilk · ugryzienie", "Dzik · chód", "Dzik · atak kłami", "Dzik · szarża"};
  for(int row=0;row<5;row++){
   const bool wolf=row<2;
   const int type=wolf?1:BoarType;
   const float y=61+row*137.f;
   DrawLine(22,int(y),1488,int(y),Line);
   txt(captions[row],24,y+58,16,Text);
   for(int frame=0;frame<8;frame++){
    const float f=(frame+.15f)/8;
    Enemy enemy{50,type,{},{},enemyInfo(type).health,enemyInfo(type).health};
    auto& pose=enemy.animation;pose.direction=Direction::SE;
    pose.idleTime=f;pose.phase=f;pose.motionInitialized=true;
    if(row==0||row==2){pose.moving=true;pose.moveBlend=1;}
    if(row==1||row==3){
     const float windup=meleeWindup(type),recovery=meleeRecovery(type),now=f*(windup+recovery);
     if(now<windup)enemy.windup=windup-now;else enemy.strike=windup+recovery-now;
    }
    if(row==4){
     const float now=f*(BoarChargeWindup+BoarChargeDuration+BoarChargeRecovery);
     if(now<BoarChargeWindup)enemy.boarWindup=BoarChargeWindup-now;
     else if(now<BoarChargeWindup+BoarChargeDuration){
      enemy.boarRush=BoarChargeWindup+BoarChargeDuration-now;pose.moving=true;pose.moveBlend=1;pose.runBlend=1;
     }else enemy.boarRecovery=BoarChargeWindup+BoarChargeDuration+BoarChargeRecovery-now;
    }
    BeginMode2D({{235+frame*170.f,y+118},{0,0},0,1.55f});
    actor_art::drawEnemy(enemy,0,0);
    EndMode2D();
   }
  }
  EndTextureMode();saveTexture(sheet,"qa-v21/forest-beasts.png");UnloadRenderTexture(sheet);
  report<<"Forest beasts render and export: "<<GetTime()-started<<" s\n";
 }
 {
  const double started=GetTime();
  auto sheet=LoadRenderTexture(1600,674);
  BeginTextureMode(sheet);ClearBackground(Ink);
  txt("CHÓD WILKA I DZIKA",24,16,24,Gold);
  const char* captions[]={"Wilk · profil", "Wilk · trzy czwarte", "Dzik · profil", "Dzik · trzy czwarte"};
  for(int row=0;row<4;row++){
   const int type=row<2?1:BoarType;
   const float y=62+row*149.f;
   DrawLine(22,int(y),1578,int(y),Line);
   txt(captions[row],24,y+61,15,Text);
   Enemy enemy{51,type,{},{},enemyInfo(type).health,enemyInfo(type).health};
   auto& pose=enemy.animation;
   pose.direction=row%2?Direction::SE:Direction::E;
   pose.moving=pose.motionInitialized=true;
   pose.moveBlend=1;
   for(int frame=0;frame<8;frame++){
    pose.phase=frame/8.f;
    const Vector2 anchor{240+frame*181.f,y+125};
    ellipse(anchor.x,anchor.y+3,72,11,Card);
    BeginMode2D({anchor,{0,0},0,1.7f});
    actor_art::drawEnemy(enemy,0,0);
    EndMode2D();
   }
  }
  EndTextureMode();saveTexture(sheet,"qa-v21/forest-gait.png");UnloadRenderTexture(sheet);
  report<<"Forest gait render and export: "<<GetTime()-started<<" s\n";
 }
 {
  RenderTexture2D target=LoadRenderTexture(384,330);
  const auto verifyOutline=[&](auto draw,const char* label){
   auto sample=[&](Color color){
    BeginTextureMode(target);ClearBackground(BLANK);draw(color);EndTextureMode();
    return LoadImageFromTexture(target.texture);
   };
   Image normal=sample(BLANK),marked=sample(Gold);
   const auto* a=static_cast<const Color*>(normal.data);
   const auto* b=static_cast<const Color*>(marked.data);
   int rim=0,body=0,recolored=0;
   for(int i=0;i<normal.width*normal.height;i++){
    rim+=a[i].a<12&&b[i].a>80;
    if(a[i].a>249){body++;recolored+=std::abs(a[i].r-b[i].r)+std::abs(a[i].g-b[i].g)+std::abs(a[i].b-b[i].b)>8;}
   }
   report<<"Outline "<<label<<": rim="<<rim<<"; unchanged body="<<body-recolored<<"/"<<body<<'\n';
   check(rim>35&&body>200&&recolored<body*.04f,label);
   UnloadImage(normal);UnloadImage(marked);
  };
  for(int type=0;type<EnemyTypeCount;type++){
   Enemy e{800+type,type,{},{},100,100};e.animation.direction=Direction::SW;e.animation.moving=true;e.animation.phase=.29f;
   verifyOutline([&](Color c){actor_art::drawEnemy(e,192,267,c);},"enemy outline hugs the animated silhouette");
  }
  for(auto realm:{WorldLocation::Forest,WorldLocation::Desert,WorldLocation::Volcano,WorldLocation::Swamp})for(int state=0;state<3;state++){
   TreasureChest chest{};chest.location=realm;chest.opened=state>0;if(state==1)chest.loot[0]=item(Kind::Gold);
   verifyOutline([&](Color c){treasure_art::draw(chest,{192,179},c);},"chest outline uses the lid and contents of its current state");
  }
  UnloadRenderTexture(target);
 }
 RenderTexture2D sample=LoadRenderTexture(240,260);
 auto verify=[&](int species,int dir,float roll,float strike){
  AnimationState pose;pose.direction=static_cast<Direction>(dir);pose.moving=roll<0;pose.phase=.17f;pose.idleTime=.7f;
  float attack=strike<0?0:std::sin(strike*PI);
  BeginTextureMode(sample);ClearBackground(BLANK);
  actor_art::draw(species,120,215,1,pose,attack,species==0,species==0,Kind::Sword,false,BLANK,nullptr,roll,strike);EndTextureMode();
  Image im=LoadImageFromTexture(sample.texture);ImageFlipVertical(&im);Color* pixels=LoadImageColors(im);
  int opaque=0,clipped=0,interior=0,mismatch=0;
  for(int y=0;y<260;y++)for(int x=0;x<240;x++)if(pixels[y*240+x].a>230){opaque++;clipped+=x<2||y<2||x>=238||y>=258;}
  for(int y=6;y<254;y+=7)for(int x=6;x<234;x+=7){
   bool solid=true,empty=true;for(int dy:{-3,0,3})for(int dx:{-3,0,3}){int alpha=pixels[(y+dy)*240+x+dx].a;solid&=alpha>230;empty&=alpha<8;}
   if(!solid&&!empty)continue;Vector2 point{float(x)+.5f,float(y)+.5f};
   bool hit=actor_art::draw(species,120,215,1,pose,attack,species==0,species==0,Kind::Sword,false,BLANK,&point,roll,strike);
   interior+=solid;mismatch+=solid?!hit:hit;
  }
  // Thin wolf legs and branch silhouettes can fall between the wide probes.
  // Sample the GPU's opaque interior at pixel centers and avoid its AA fringe.
  if(interior<=2)for(int y=2;y<258&&interior<12;y++)for(int x=2;x<238&&interior<12;x++){
   bool solid=true;for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++)solid&=pixels[(y+dy)*240+x+dx].a>230;
   if(!solid)continue;Vector2 point{x+.5f,y+.5f};
   bool hit=actor_art::draw(species,120,215,1,pose,attack,species==0,species==0,Kind::Sword,false,BLANK,&point,roll,strike);
   interior++;mismatch+=!hit;
  }
  report<<"Species="<<species<<"; direction="<<dir<<"; roll="<<roll<<"; strike="<<strike<<"; opaque="<<opaque<<"; interior="<<interior<<"; mismatch="<<mismatch<<'\n';
  check(opaque>130&&clipped==0,"detailed actor pose has a complete visible silhouette without clipped parts");
  check(interior>2&&mismatch==0,"GPU-rasterized body interior and empty space match pointer geometry");
  UnloadImageColors(pixels);UnloadImage(im);
 };
 for(int species=0;species<=EnemyTypeCount;species++)for(int d=0;d<8;d++)verify(species,d,-1,-1);
 for(int d=0;d<8;d++){verify(0,d,-1,.5f);verify(0,d,.2f,-1);verify(0,d,.65f,-1);}
 UnloadRenderTexture(sample);
 RenderTexture2D sheet=LoadRenderTexture(1300,(EnemyTypeCount+1)*190+100);BeginTextureMode(sheet);ClearBackground(Ink);
 txt("SZCZEGÓŁOWE SYLWETKI — OSIEM KIERUNKÓW",24,16,24,Gold);
 const char* directions[]={"E","SE","S","SW","W","NW","N","NE"};
 for(int d=0;d<8;d++)center(directions[d],220+d*140.f,56,14,Text);
 for(int species=0;species<=EnemyTypeCount;species++){
  txt(species==0?"Wędrowiec":enemyInfo(species-1).name,16,110+species*190,14,Muted);
  for(int d=0;d<8;d++){AnimationState pose;pose.direction=static_cast<Direction>(d);pose.moving=true;pose.phase=.17f;pose.idleTime=.7f;
   actor_art::draw(species,220+d*140.f,230+species*190,1,pose,0,species==0,species==0);}
 }
 EndTextureMode();saveTexture(sheet,"qa-v21/all-actors-8-directions.png");UnloadRenderTexture(sheet);
 fs::create_directories("qa-v24/hero");
 RenderTexture2D heroSheet=LoadRenderTexture(1680,1310);BeginTextureMode(heroSheet);ClearBackground(Ink);
 txt("WĘDROWIEC — NOWA SYLWETKA I ANIMACJE",24,18,25,Gold);
 const char* poses[]={"KAPTUR","CHÓD","MIECZ / TARCZA","ŁUK","UNIK"};
 for(int d=0;d<8;d++)center(directions[d],240+d*195.f,67,14,Text);
 for(int row=0;row<5;row++){
  txt(poses[row],18,146+row*240,14,Muted);
  for(int d=0;d<8;d++){
   AnimationState state;state.direction=static_cast<Direction>(d);state.idleTime=.7f;state.moving=row==1;state.phase=.17f;
   float x=240+d*195.f,y=286+row*240;ellipse(x,y+2,49,17,rgb(23,34,36));
   actor_art::draw(0,x,y,1.9f,state,row==2?1:0,row==2,row==2||row==4,row==3?Kind::Bow:Kind::Sword,
                   false,BLANK,nullptr,row==4?.45f:-1,row==2?.5f:-1,row==3?.85f:-1);
  }
 }
 EndTextureMode();saveTexture(heroSheet,"qa-v24/hero/poses-8-directions.png");UnloadRenderTexture(heroSheet);
 for(int type=0;type<PropTypeCount;type++){
  Image im=LoadImageFromTexture(propArt[type].texture);Color* pixels=LoadImageColors(im);int opaque=0,clipped=0;
  for(int y=0;y<im.height;y++)for(int x=0;x<im.width;x++)if(pixels[y*im.width+x].a>230){opaque++;clipped+=x<2||x>=im.width-2||y<2||y>=im.height-2;}
  check(opaque>250&&clipped==0,"baked foliage, stone and ruin detail fits its full texture and pointer mask");
  UnloadImageColors(pixels);UnloadImage(im);
 }
 const double sceneryStart=GetTime();
 refreshDisplayLayout();
 {
  Image bank=LoadImageFromTexture(terrain.texture);ImageFlipVertical(&bank);
  const float kx=float(bank.width)/TerrainWidth,ky=float(bank.height)/TerrainHeight;
  auto sample=[&](V p){
   const int x=int((TerrainOriginX+(p.x-p.y)*40)*kx),y=int((90+(p.x+p.y)*20)*ky);
   return GetImageColor(bank,x,y);
  };
  auto alpha=[&](V p){return sample(p).a;};
  game=Game{};
  auto cliff=render_targets::colorOnly(int(std::round(WorldW*renderScale)),int(std::round(H*renderScale)));
  const auto renderCliff=[&](V position){
   game.player=position;
   BeginTextureMode(cliff);ClearBackground(BLANK);BeginMode2D({{0,0},{0,0},0,renderScale});
   forest_cliff::draw();
   EndMode2D();EndTextureMode();
   Image view=LoadImageFromTexture(cliff.texture);ImageFlipVertical(&view);
   return view;
  };
  check(forest_cliff::rock.id&&IsShaderValid(forest_cliff::material)&&forest_cliff::material.id!=rlGetShaderIdDefault(),
        "forest escarpment loads the layered stone material");
  for(int side=0;side<4;side++){
   int dry=0,exterior=0,wide=0,narrow=0;
   bool collisionAligned=true;
   for(int i=8;i<MapSize-8;i++){
    const auto edge=forest_shore::walkEdgePoint(float(i),side,.20f);
    collisionAligned&=game.walkable(edge)&&!game.walkable(forest_shore::walkEdgePoint(float(i),side,-.20f));
    dry+=alpha(edge)>=243;
    exterior+=alpha(forest_shore::walkEdgePoint(float(i),side,-1.25f))<32;
    const float overhang=forest_shore::cliffRim(float(i),side);
    wide+=overhang>.36f;narrow+=overhang<.22f;
   }
   check(collisionAligned&&dry==MapSize-16&&exterior==MapSize-16&&wide>12&&narrow>12,
         "forest paths meet the irregular cliff rim without an invisible margin or detached ground");
   for(float corner:{MapWalkMin,MapWalkMax}){
    const int adjacent=(side%2==0?1:0)+(corner==MapWalkMin?0:2);
    const float alongAdjacent=side<2?MapWalkMin:MapWalkMax;
    bool joined=true;
    for(size_t row=0;row<forest_cliff::Drop.size();row++){
     const auto a=forest_cliff::vertex(corner,side,row).position,b=forest_cliff::vertex(alongAdjacent,adjacent,row).position;
     joined&=std::abs(a.x-b.x)<.01f&&std::abs(a.y-b.y)<.01f;
    }
    check(joined,"forest cliff terraces join continuously at the corner");
   }
   const auto beyondRim=[&](int x,int y,Vector2 origin){
    const float u=((x+.5f)/renderScale-origin.x)/40,v=((y+.5f)/renderScale-origin.y)/20;
    const float axis=(side%2==0?v+u:v-u)*.5f;
    return side<2?axis<MapWalkMin-1.5f:axis>MapWalkMax+1.5f;
   };
   if(side<2){
    Image exposed=renderCliff(forest_shore::walkEdgePoint(81,side,2.f));
    const auto origin=screenFlat({0,0});
    int exteriorSamples=0,rockSamples=0;
    for(int y=12;y<exposed.height;y+=12)for(int x=12;x<exposed.width;x+=12)if(beyondRim(x,y,origin)){
     ++exteriorSamples;rockSamples+=GetImageColor(exposed,x,y).a>30;
    }
    check(exteriorSamples>100&&rockSamples*100<exteriorSamples*3,
          "upper forest rim opens directly onto the valley without an exposed rock shelf");
    UnloadImage(exposed);
   }else for(float inset:{.25f,8.5f}){
    Image exposed=renderCliff(forest_shore::walkEdgePoint(81,side,inset));
    const auto origin=screenFlat({0,0});
    int exteriorSamples=0,rockSamples=0;
    const int bottom=exposed.height-1;
    for(int x=3;x<exposed.width-3;x+=3)if(beyondRim(x,bottom,origin)){
     ++exteriorSamples;rockSamples+=GetImageColor(exposed,x,bottom).a>245;
    }
    report<<"Lower forest edge "<<side<<", camera inset "<<inset<<": bottom rock pixels "<<rockSamples<<" / "<<exteriorSamples<<'\n';
    check(exteriorSamples>40&&rockSamples*100>=exteriorSamples*98,
          "lower forest cliff remains opaque at the actual bottom row of the viewport");
    UnloadImage(exposed);
   }
  }
  UnloadRenderTexture(cliff);
  UnloadImage(bank);
 }
 {
  Image source=LoadImage(forest_tree_art::files[2]);
  Image baked=LoadImageFromTexture(propArt[5].texture);ImageFlipVertical(&baked);
  Color* original=LoadImageColors(source);Color* shaded=LoadImageColors(baked);
  int foliage=0,preserved=0;long long before=0,after=0,greenOverRed=0;
  if(original&&shaded&&source.width==baked.width&&source.height==baked.height)
   for(int i=0;i<source.width*source.height;i++){
    const auto& a=original[i];const auto& b=shaded[i];
    if(a.a<235||int(a.g)-a.b<30||int(a.g)-a.r<-8)continue;
    foliage++;preserved+=b.a==a.a;before+=a.g;after+=b.g;greenOverRed+=int(b.g)-b.r;
   }
  check(foliage>1500&&preserved==foliage&&after*100<before*85&&greenOverRed>foliage*7,
        "forest foliage is darker green and retains its opaque silhouette");
  if(original)UnloadImageColors(original);if(shaded)UnloadImageColors(shaded);
  UnloadImage(source);UnloadImage(baked);
 }
 {
  auto sample=render_targets::colorOnly(820,560);
  game=Game{};game.player={25,25};game.time=.65f;
  for(const auto& [type,height]:{std::pair{0,220},std::pair{4,220},std::pair{5,220},
                                std::pair{7,100},std::pair{8,66},std::pair{12,300}}){
   const Prop prop{toWorld({350,480}),type,1};
   const Vector2 base=screen(prop.pos);
   BeginTextureMode(sample);ClearBackground(BLANK);
   drawPropTexture(prop,propArt[type].texture,false,WHITE);
   EndTextureMode();
   Image im=LoadImageFromTexture(sample.texture);ImageFlipVertical(&im);
   const auto* pixels=static_cast<const Color*>(im.data);
   int high=im.height,selected=0,mismatches=0,compared=0;
   for(int y=5;y<im.height-5;y+=2)for(int x=5;x<im.width-5;x+=2){
    const auto pixel=pixels[y*im.width+x];
    if(pixel.a>245)high=std::min(high,y);
    if(pixel.a>245||pixel.a==0){
     const bool hit=propContains(prop,{x+.5f,y+.5f});
     mismatches+=hit!=(pixel.a>245);compared++;
     selected+=hit;
    }
   }
   const int forestSlot=forest_tree_art::slot(type);
   const bool baked=forestSlot>=0?forest_tree_art::baked[forestSlot]:
                                  desert_plant_art::baked[desert_plant_art::slot(type)];
   check(baked&&propArt[type].texture.width==540&&propArt[type].texture.height==690&&base.y-high>=height,
         "detailed trees and cacti render at the expected height above their roots");
   check(selected>(type==7||type==8?300:800)&&mismatches<compared*.007f&&propContains(prop,{base.x,base.y-3}),
         "enlarged canopy remains selectable through its real wind-deformed pixels and rooted at the ground");
   const float support=std::max(210.f,208*propArtSize(prop));
   check(propVisible(prop,{base.x,H+support-1})&&!propVisible(prop,{base.x,H+support+1}),
         "scenery visibility accounts for the scaled sprite at the viewport edge");
   if(type==7||type==8)check(base.y-high<=(type==7?125:95),
                             "cactus height remains comparable to the hero");
   UnloadImage(im);
  }
  actor_art::finishShadowFrame();
  const Vector2 feet{350,480};
  actor_art::Silhouette silhouette;
  BeginTextureMode(sample);ClearBackground(BLANK);hero(feet.x,feet.y,1,false,&silhouette);EndTextureMode();
  const Vector2 treeBase{feet.x,feet.y+34},beside{feet.x+140,feet.y+20};
  const Prop tree{toWorld(treeBase),0,1};
  check(silhouette.ready&&propOpacity(tree,treeBase,feet,true,silhouette)<.5f,
        "opaque foreground branches and trunk covering the drawn hero lower tree opacity");
  check(propOpacity(tree,beside,feet,true,silhouette)==1&&propOpacity(tree,treeBase,feet,false,silhouette)==1,
        "transparent pixels near the hero and scenery painted behind the hero stay opaque");
  UnloadRenderTexture(sample);
 }
 check(terrain_paint::ready[true]&&terrain_paint::ready[false]&&volcano_art::roadBakeValid,
       "all three realms bake their painted trails into the height-mapped terrain");
 check(forest_water::valley.id&&desert_art::desertPanorama.id&&desert_art::paintedRidge.id&&
       volcano_art::abyssDistance.width==1672&&volcano_art::abyssCliff.width==1536,
       "painted panoramas and regional edge materials load before rendering");
 check(desert_art::oasis_water::ready()&&volcano_art::lavaClock>=0&&volcano_art::lava.width==640,
       "oasis and lava render with their live material shaders and painted lava texture");
 for(bool volcanic:{false,true}){
  game=Game{};game.activateField(volcanic?WorldLocation::Volcano:WorldLocation::Desert);
  game.player=volcanic?V{25,48}:DesertOasis+V{2.8f,0};
  auto surface=render_targets::colorOnly(WorldW,H);
  auto sampleFluid=[&](float t){
   game.time=t;BeginTextureMode(surface);ClearBackground(BLANK);
   if(volcanic)volcano_art::flow(false);else desert_art::oasis_water::draw();
   EndTextureMode();return LoadImageFromTexture(surface.texture);
  };
  Image first=sampleFluid(.2f),second=sampleFluid(1.8f);
  const auto* a=static_cast<const Color*>(first.data);
  const auto* b=static_cast<const Color*>(second.data);
  int changed=0,covered=0;
  for(int i=0;i<first.width*first.height;i++)if(a[i].a>230){
   covered++;
   changed+=std::abs(int(a[i].r)-b[i].r)+std::abs(int(a[i].g)-b[i].g)+std::abs(int(a[i].b)-b[i].b)>8;
  }
  report<<(volcanic?"Lava":"Oasis")<<" motion pixels: "<<changed<<" / "<<covered<<'\n';
  check(covered>10000&&changed>650,"isolated fluid changes visibly with time");
  if(!volcanic){
   const Vector2 p=screen(DesertOasis);
   check(GetImageColor(first,int(p.x),H-1-int(p.y)).a>240&&GetImageColor(first,int(p.x+140),H-1-int(p.y+69)).a==0,
         "oasis shader keeps its irregular wet shore inside a transparent margin");
  }
  UnloadImage(first);UnloadImage(second);UnloadRenderTexture(surface);
  game.time=1.3f;game.messageTime=0;welcome=paused=help=false;mouse={0,0};renderScene();
  saveTexture(canvas,volcanic?"qa-v21/lava-flow-painted.png":"qa-v21/oasis-water.png");
 }
 for(bool forest:{true,false}){
  Image routes=terrain_paint::routeMask(forest);
  const auto coverage=[&](V p){return GetImageColor(routes,int(p.x*terrain_paint::Samples),int(p.y*terrain_paint::Samples)).r;};
  const V junction=forest?V{39,84}:V{21,20};
  const V openGround=forest?V{27,27}:V{9,35};
  check(coverage(junction)>235&&coverage(openGround)==0,"route paint reaches its junction and leaves open ground distinct");
  UnloadImage(routes);
 }
 for(const auto& realm:{std::pair{WorldLocation::Forest,"forest"},std::pair{WorldLocation::Desert,"desert"},std::pair{WorldLocation::Volcano,"caldera"}}){
  game=Game{};game.activateField(realm.first);welcome=paused=help=false;
  game.player=game.inVolcano()?VolcanoArrival:game.inDesert()?DesertArrival:ForestArrival;
  game.messageTime=0;mouse={0,0};renderScene();saveTexture(canvas,TextFormat("qa-v21/scenery-%s.png",realm.second));
  if(realm.first==WorldLocation::Forest){
   game.player={2,82};renderScene();saveTexture(canvas,"qa-v21/forest-grove-shore.png");
   game.player={MapWalkMax-2.f,81};renderScene();saveTexture(canvas,"qa-v21/forest-cliff-foreground.png");
   game.player={81,MapWalkMax-2.f};renderScene();saveTexture(canvas,"qa-v21/forest-cliff-foreground-opposite.png");
  }
  game.player=game.inVolcano()?V{25,48}:game.inDesert()?V{21,20}:ForestRitualApproach;
  if(realm.first==WorldLocation::Forest){
   const auto& chest=game.chests[ForestCircleChestId];
   const auto center=screen(ForestRitualCircle),anchor=screen(chest.pos);
   check(center.x==anchor.x&&center.y==anchor.y&&game.walkable(game.player)&&game.chestReachable(chest.id),
         "forest chest is centered in the ritual circle and reachable from the field arrival");
  }
  renderScene();saveTexture(canvas,TextFormat("qa-v21/trail-%s.png",realm.second));
  if(game.hasFountains()){
   const bool volcanic=game.inVolcano();
   const auto& water=volcanic?fountain_art::volcanoAtlas:fountain_art::atlas;
   check(water[0].id&&water[1].id&&water[0].width==1024&&water[0].height==960,"regional fountains provide complete fill and drain animations");
   const V gate=volcanic?VolcanoPortal:DesertPortal;
   const auto gateProp=std::find_if(game.props.begin(),game.props.end(),[&](const Prop& p){return p.type==13&&distance(p.pos,gate)<.01f;});
   check(volcano_art::gateFrame().id&&gateProp!=game.props.end()&&IsShaderValid(volcano_art::portalClip),"regional portal loads its frame and the aperture shader");
   if(gateProp!=game.props.end()){
    game.player=gate+V{1.35f,1.35f};const Vector2 p=screen(gate);
    check(propContains(*gateProp,{p.x,p.y-93})&&!propContains(*gateProp,{p.x+86,p.y-172}),"portal accepts the magical opening and rejects the transparent corner");
    renderScene();saveTexture(canvas,TextFormat("qa-v21/gate-%s.png",realm.second));
   }
   game.player=game.fountains()[0]+V{1.5f,1.5f};
   renderScene();saveTexture(canvas,TextFormat("qa-v21/fountain-%s.png",realm.second));
  }
 }
 report<<"Scenery render and export: "<<GetTime()-sceneryStart<<" s\n";
 for(int k=1;k<ItemKindCount;k++){
  RenderTexture2D itemSample=LoadRenderTexture(64,64);BeginTextureMode(itemSample);ClearBackground(BLANK);icon(item(static_cast<Kind>(k),1),32,32);EndTextureMode();
  Image im=LoadImageFromTexture(itemSample.texture);Color* pixels=LoadImageColors(im);int opaque=0,clipped=0;
  for(int y=0;y<64;y++)for(int x=0;x<64;x++)if(pixels[y*64+x].a>230){opaque++;clipped+=x<2||x>=62||y<2||y>=62;}
  if(opaque<=25||clipped!=0)report<<"Item "<<k<<": opaque="<<opaque<<"; clipped="<<clipped<<'\n';
  check(opaque>25&&clipped==0,"detailed item icon is visible and fits inside backpack bounds");
  UnloadImageColors(pixels);UnloadImage(im);UnloadRenderTexture(itemSample);
 }
 check(checkLeechShadowOnMarshGround(report),"leech shadow remains visibly darker than marsh ground beside the rendered body");
 if(marshReview&&*marshReview){
  const fs::path output(marshReview);
  const bool captured=std::getenv("EMBERFALL_MARSH_ROAD_REVIEW")?captureMarshRoad(output):
   std::getenv("EMBERFALL_MARSH_WATER_REVIEW")?captureMarshWater(output):
   std::getenv("EMBERFALL_MARSH_MELEE_REVIEW")?captureMarshMelee(output):
   std::getenv("EMBERFALL_MARSH_KEEPER_REVIEW")?captureMarshKeeperReview(output):
   std::getenv("EMBERFALL_MARSH_TOAD_FALL_REVIEW")?captureMarshBestiary(output,MarshBestiaryView::ToadFall):
   std::getenv("EMBERFALL_MARSH_FALL_REVIEW")?captureMarshBestiary(output,MarshBestiaryView::Falls):
   std::getenv("EMBERFALL_MARSH_BESTIARY")?captureMarshBestiary(output):
   captureMarshRig(output,std::getenv("EMBERFALL_MARSH_LEECH_REVIEW")!=nullptr,
                          std::getenv("EMBERFALL_MARSH_SHADOW_REVIEW")!=nullptr);
  check(captured,"captured marsh review directly in the world renderer");
 }
 game=Game{};welcome=help=paused=audioOpen=statsOpen=skillsOpen=spellBookOpen=false;mouse={0,0};dragging={};refreshDisplayLayout();
 game.messageTime=0;renderScene();BeginDrawing();presentCanvas();Image actual=presentedImage();ExportImage(actual,"qa-v21/detailed-forest.png");ExportImage(actual,"qa-v24/hero/forest.png");UnloadImage(actual);EndDrawing();finishFramePacing();
 report<<"Checks: "<<checks<<"; failures: "<<failures<<'\n';return failures==0;
}
