#pragma once
#include "copper_owl_qa.hpp"
#include "owl_storm_qa.hpp"
#include "ridge_snow_qa.hpp"
#include "ridge_residents_qa.hpp"
#include "ridge_highland_qa.hpp"
template<class Check>inline void checkRidgeAirCombat(const Game& baseline,Check check,std::ostream& log){
 const Vector2 cursor=mouse;
 for(auto mode:{ridge::Flight::Above,ridge::Flight::Storm})for(bool piercing:{false,true}){
  game=baseline;auto guardian=game.enemies.back();game.enemies={guardian};game.props.clear();
  auto& bird=game.enemies.front();bird.pos=ridge::Arena;game.player=bird.pos-V{3,0};
  bird.owlFlight=mode;bird.owlClock=.32f;bird.flash=0;
  game.equipment[0]=item(Kind::Bow);game.bag[0]=item(Kind::Arrow,1,16);game.skillRanks[int(Skill::PiercingArrow)]=1;
  game.attackCd=0;game.allocationRequired=false;game.mana=game.maxMana();
  const float hp=bird.hp;
  for(auto magic:{Spell::Fireball,Spell::IceShard,Spell::LightningOrb})game.explode(bird.pos,100,true,magic);
  game.hit(bird,100,DamageType::Physical);game.hit(bird,100,DamageType::Magic);
  check(bird.highOwl()&&bird.hp==hp&&bird.flash==0,"high flight rejects melee and the blasts of all three spells");
  game.fireballs.push_back({bird.pos-V{1.8f,0},V{12,0},7,80,false,Spell::IceShard});game.updateFireballs(.28f);
  check(!game.fireballs.empty()&&bird.hp==hp,"a level spell continues beneath the airborne owl");
  if(piercing)check(game.preparePiercingArrow(),"the bow can arm a piercing arrow against the aerial target");
  game.beginBow(bird.pos-game.player);game.bowDrawTime=.80f;prepareLiveWorld();
  const Vector2 base=screen(bird.pos);bool picked=false;
  for(int dy=-14;dy<=14&&!picked;dy+=4)for(int dx=-15;dx<=15&&!picked;dx+=5){
   mouse={base.x+dx,base.y-65-bird.owlFlightHeight()+dy};
   auto target=pickWorld(mouse);picked=target.kind==HoverKind::Enemy&&target.index==bird.id;
  }
  aimWorldBow();
  const Vector2 guide=bowGuidePoint(distance(game.player,bird.pos));
  check(std::abs(guide.x-base.x)<1.f&&std::abs(guide.y-(base.y-65-bird.owlFlightHeight()))<1.f,
        "bow guide crosses the visible torso at the aimed flight height");
  const bool launched=game.releaseBow()&&!game.arrows.empty();
  check(picked&&launched&&game.arrows.front().risePerTile>25,"aiming at the visible torso sends the arrow upward");
  if(launched){
   game.updateArrows(.035f);
   if(!game.arrows.empty()){
    saves::Snapshot snap;snap.game=game;
    auto copy=saves::decode(saves::encode(snap)).game;
    check(std::abs(copy.arrows.front().heightAt()-game.arrows.front().heightAt())<.01f,"a saved aerial arrow resumes at its original height");
   }
   for(int i=0;i<30;i++)game.updateArrows(1.f/60);
  }
  check(bird.hp<hp&&bird.flash>0,piercing?"a real piercing arrow hits overhead":"a real normal arrow hits overhead");
  bool reach=true;
  for(const auto& step:{std::pair{ridge::Flight::Rise,.1f},std::pair{ridge::Flight::Dive,.98f},std::pair{ridge::Flight::Exposed,.56f}}){
   bird.owlFlight=step.first;bird.owlClock=step.second*ridge::duration(step.first);const float before=bird.hp;
   game.hit(bird,30);reach&=!bird.highOwl()&&bird.hp<before;
  }
  check(reach,"takeoff near the ground, the talon strike and a grounded stun remain vulnerable");
 }
 game=baseline;auto& owl=game.enemies.back();game.player=owl.pos+V{4,0};owl.owlCooldown=0;
 const V a=owl.pos;game.updateRidgeOwl(owl,.01f,false);V middle=a;
 for(int i=0;i<120&&owl.owlFlight!=ridge::Flight::Dive;i++){
  game.updateRidgeOwl(owl,.015f,false);if(i==37)middle=owl.pos;
 }
 const float bend=ridge::segment(middle,a,owl.pos);
 log<<"OwlBankTiles "<<bend<<" BeatSeconds "<<copper_owl_motion::BeatSeconds<<'\n';
 check(owl.owlFlight==ridge::Flight::Dive&&bend>.65f,"takeoff and circling bend away from the straight launch-to-dive chord");
 game=baseline;mouse=cursor;
}
template<class Check>inline void checkRidgeLightAndCliffs(Check check,std::ostream& log){
 const V player=game.player;
 auto target=LoadRenderTexture(WorldW,H);
 auto sample=[&](auto paint){
  BeginTextureMode(target);ClearBackground(BLACK);paint();EndTextureMode();
  Image img=LoadImageFromTexture(target.texture);ImageFlipVertical(&img);return img;
 };
 game.player=ridge::Pass;
 const auto field=ridge_art::field;
 Image empty=GenImageColor(2,2,BLACK);auto voidField=LoadTextureFromImage(empty);UnloadImage(empty);
 Image cliffs=sample([]{ridge_art::ground();});
 ridge_art::field=voidField;
 Image sky=sample([]{ridge_art::ground();});
 const float clock=game.time;game.time=0;
 Image dawn=sample([]{ridge_art::ground();});
 game.time=5.1f;Image drifted=sample([]{ridge_art::ground();});
 auto skyPoint=[](float u,float v){
  return Vector2{(u-.10f-(game.player.x-game.player.y)*.00047f)*WorldW/.8f,
                 (v-.16f-(game.player.x+game.player.y-140)*.00065f)*H/.72f};
 };
 auto skyDelta=[&](float u,float v,int radius){
  const auto at=skyPoint(u,v);int diff=0;
  for(int y=int(at.y)-radius;y<=int(at.y)+radius;y++)for(int x=int(at.x)-radius;x<=int(at.x)+radius;x++){
   if(x<0||y<0||x>=WorldW||y>=H)continue;
   const auto a=GetImageColor(dawn,x,y),b=GetImageColor(drifted,x,y);
   diff=std::max({diff,std::abs(a.r-b.r),std::abs(a.g-b.g),std::abs(a.b-b.b)});
  }
  return diff;
 };
 const int cloud=skyDelta(.40f,.48f,48),mountain=skyDelta(.81f,.427f,7);
 const int lantern=std::max(skyDelta(1308.6f/1536,242.2f/1024,3),skyDelta(195.6f/1536,318.f/1024,3));
 log<<"SkyCloudDelta "<<cloud<<" RockDelta "<<mountain<<" LanternDelta "<<lantern<<'\n';
 check(cloud>=8&&mountain<=1,"clouds move while the mountain silhouette remains registered");
 check(lantern>=4,"the lamp changes brightness in the painted tower window");
 game.time=10.2f;Image birds=sample([]{ridge_art::ground();});
 game.time+=.52f;Image passed=sample([]{ridge_art::ground();});
 const float passing=7.2f;const auto fly=skyPoint(.06f+.91f*passing/13.5f,.426f+.036f*std::sin(passing*.34f));
 int silhouettes=0;
 for(int y=int(fly.y)-8;y<=int(fly.y)+8;y++)for(int x=int(fly.x)-11;x<=int(fly.x)+9;x++){
  if(x<0||y<0||x>=WorldW||y>=H)continue;
  const Color with=GetImageColor(birds,x,y),after=GetImageColor(passed,x,y);
  silhouettes+=int(after.b)-with.b>12&&int(after.g)-with.g>10;
 }
 log<<"DistantWingPixels "<<silhouettes<<'\n';
 check(silhouettes>=4,"distant wing silhouettes cross the painted cloud bank and leave its pixels clear");
 UnloadImage(birds);UnloadImage(passed);
 game.time=clock;UnloadImage(dawn);UnloadImage(drifted);
 ridge_art::field=field;UnloadTexture(voidField);
 int eligible[2]{},sharp[2]{};
 if(cliffs.data&&sky.data){
  auto difference=[&](int x,int y){
   auto a=GetImageColor(cliffs,x,y),b=GetImageColor(sky,x,y);
   return std::max({std::abs(a.r-b.r),std::abs(a.g-b.g),std::abs(a.b-b.b)});
  };
  for(int x=24;x<WorldW-24;x+=5)for(int side=0;side<2;side++){
   const int step=side?-1:1,begin=side?H-1:0;
   if(difference(x,begin)>2)continue;
   int y=begin;while(y>=0&&y<H&&difference(x,y)<=2)y+=step;
   if(y<4||y>=H-4)continue;
   int inner=y;while(inner>=0&&inner<H&&difference(x,inner)<23)inner+=step;
   if(inner<0||inner>=H||std::abs(inner-y)>80)continue;
   ++eligible[side];sharp[side]+=std::abs(inner-y)<=3;
  }
 }
 log<<"CliffTop "<<sharp[0]<<"/"<<eligible[0]<<" CliffBottom "<<sharp[1]<<"/"<<eligible[1]<<'\n';
 for(int i=0;i<2;i++)check(eligible[i]>=20&&sharp[i]>=eligible[i]*.80f,
  i?"the cliff foot meets the sky within three pixels":"the rear ridge silhouette meets the sky within three pixels");
 UnloadImage(cliffs);UnloadImage(sky);
 const auto lamp=ridge::Mirrors[2],end=game.ridgeLight.beamEnd();
 game.player=(lamp+end)*.5f;
 Image light=sample([]{ridge_art::ray(2);});
 auto a=screen(lamp),b=screen(end);a.y-=(ridge_art::MirrorFoot-ridge_art::MirrorGlass)*ridge_art::MirrorScale;
 const float dx=b.x-a.x,dy=b.y-a.y,len=std::hypot(dx,dy);
 auto red=[&](float offset){
  return light.data?int(GetImageColor(light,int((a.x+b.x)*.5f-dy/len*offset),int((a.y+b.y)*.5f+dx/len*offset)).r):0;
 };
 const int center=red(0),glow=red(4),outside=red(18);
 log<<"BeamCenter "<<center<<" Penumbra "<<glow<<" Outside "<<outside<<'\n';
 check(center>glow+24&&glow>outside+12&&outside<6,"the reflected beam has a bright core and a resolved fading penumbra");
 UnloadImage(light);UnloadRenderTexture(target);game.player=player;
}
template<class Check>inline void checkRidgeMasonry(const Game& baseline,Check check){
 Game trial=baseline;trial.enemies.clear();
 const V left=ridge::refugePoint(386,773),right=ridge::refugePoint(616,741);
 for(V wall:{left,right}){
  V normal;ridge::refugeDistance(wall,0,&normal);
  V start=wall+normal*1.65f;
  trial.player=start;bool solid=trial.walkable(start)&&!trial.walkable(wall);
  for(int n=0;n<36;n++){trial.move(normal*-.07f);solid&=ridge::refugeDistance(trial.player,1.f)>=HeroBodyRadius-.002f;}
  trial.player=start;solid&=trial.startRoll(normal*-1.f);
  for(int n=0;n<27;n++){trial.update(1.f/60,{},false);solid&=ridge::refugeDistance(trial.player,1.f)>=HeroBodyRadius-.002f;}
  trial.rollCd=0;
  check(solid,"walking and rolling both respect the painted parapet");
  Enemy cat{710,FrostLynx,wall,wall,100,100},ibex{711,SlateIbex,wall,wall,100,100};
  trial.enemies={cat,ibex};trial.moveEnemies(.025f,std::vector<V>(2));
  check(!trial.enemyPositionClear(wall,cat.radius())&&std::all_of(trial.enemies.begin(),trial.enemies.end(),[](const Enemy& e){
   return ridge::refugeDistance(e.pos,1.f)>=e.radius()-.003f;
  }),"a crowd displaced against the parapet resolves onto the walkable side");
  trial.enemies.clear();
 }
 bool entrance=true;
 for(int y=781;y<=846;y+=4)entrance&=trial.walkable(ridge::refugePoint(509,float(y)));
 check(entrance&&ridge_art::porchWalls.width==432,"the staircase stays open between the separately depth-sorted front walls");
 check(std::string(propInfo(RidgeSchist).name)=="Skała łupkowa","hover uses the Polish schist name");
 check(propArt[RidgeDome].texture.width==720&&propArt[RidgeDome].texture.height==920&&ridge_art::observatory.width==720&&ridge_art::domeEllipse>=0,
       "the observatory painting reaches the scene cache at its full 720 by 920 resolution");
 for(int i=0;i<3;i++){
  const auto& b=ridge::Barriers[i];const auto& s=ridge::iceSpan(i);const V side{-b.forward.y,b.forward.x};
  const auto anchors=ridge_art::iceAnchors(i);
  check(ridge::landMargin(anchors.back)>0&&ridge::landMargin(anchors.front)>0&&anchors.intervals>0,
        "both terminal ice clusters sit on solid ground inside the lip");
  bool closed=true;
  for(float t=s.lo+.06f;t<s.hi;t+=.16f)closed&=ridge::across(b.center+side*t,i,0);
  check(closed&&std::abs(ridge::landMargin(s.front))<.003f&&ridge_art::iceToesLoc>=0,
        "the ice collision and visible rock-face ice meet the surveyed cliff lip");
 }
 const auto& gate=ridge::Barriers[1];
 check(std::abs(ridge::projection(ridge::SolarArch).x-ridge::projection(gate.center).x)>162.f&&
       trial.walkable(gate.center)&&!ridge::Light{}.blocked(ridge::SolarArch+gate.forward*1.f)&&
       std::none_of(trial.props.begin(),trial.props.end(),[](const Prop& p){return ridge::sceneryOverSolarIce(p.pos,p.type,p.size);}),
       "the gate masonry leaves a visible gap to the seal and the open center is traversable");
}
template<class Check>inline void checkRidgeOwlHunt(const Game& baseline,Check check,std::ostream& log,const fs::path* review){
 const auto target=review?LoadRenderTexture(WorldW,H):RenderTexture2D{};
 int frames=0;double renderSeconds=0;bool exported=true;
 if(review)fs::create_directories(*review/"poscig");
 for(bool replica:{false,true}){
  game=baseline;auto& trial=game;trial.ridgeLight.arena=2;
  Enemy owl=trial.enemies.back();if(replica){trial.developerSession=true;owl.id=FirstSummonedEnemyId;}
  trial.enemies={owl};auto& bird=trial.enemies.front();bird.owlCooldown=0;
  trial.player={98,40};const float initial=distance(bird.pos,trial.player),hp=trial.hp;
  V start{},commit{};float closing=0,lead=0;bool impact=false,landed=false;
  V marked{};bool locked=false;float drift=0;
  for(int n=0;n<235;n++){
   const auto previous=bird.owlFlight;trial.update(1.f/60,n>=70?V{.707107f,-.707107f}:V{},false);
   if(review&&!replica&&n>=60&&n<220&&n%2==0){
    const auto begin=std::chrono::steady_clock::now();prepareLiveWorld();Image frame=marshReviewImage(target);
    if(frame.data){
     const auto hero=screen(trial.player),owl=screen(bird.pos);constexpr int w=620,h=444;
     const float x=std::clamp(std::round((hero.x+owl.x-w)*.5f),0.f,float(frame.width-w));
     const auto drawing=ridge_art::owlDrawing(ridge_art::owlState(bird));
     float crown=owl.y;
     for(int k=0;k<drawing.count;k++)for(auto uv:drawing.parts[k].cut->hull)
      crown=std::min(crown,owl.y-drawing.anchorY+ridge_art::owlPoint(drawing.parts[k],uv).y);
     const float y=std::clamp(std::round(std::min(std::max(hero.y,owl.y)+25-h,crown-12)),0.f,float(frame.height-h));
     ImageCrop(&frame,{x,y,w,h});exported&=ExportImage(frame,(*review/"poscig"/TextFormat("%03d.png",frames)).string().c_str());UnloadImage(frame);
    }else exported=false;
    ++frames;renderSeconds+=std::chrono::duration<double>(std::chrono::steady_clock::now()-begin).count();
   }
   if(n==60)closing=initial-distance(bird.pos,trial.player);
   if(previous==ridge::Flight::Watch&&bird.owlFlight==ridge::Flight::Rise)start=trial.player;
   if(!landed&&bird.owlWhistled&&bird.owlFlight==ridge::Flight::Above&&!locked){locked=true;marked=bird.owlTarget;}
   if(locked&&!landed)drift=std::max(drift,distance(marked,bird.owlTarget));
   if(previous==ridge::Flight::Above&&bird.owlFlight==ridge::Flight::Dive){commit=bird.owlTarget;lead=distance(commit,trial.player);}
   if(!landed&&previous==ridge::Flight::Dive&&bird.owlFlight==ridge::Flight::Watch){
    check(trial.talonImpacts.size()==1&&distance(trial.talonImpacts.front().pos,bird.pos)<.001f,
          "a moving target and a landed strike share one anchor for the debris");
    impact=trial.heroHitReactionRemaining>0&&distance(bird.pos,trial.player)<.7f;landed=true;
   }
  }
  check(locked&&drift<.001f&&ridge::Dive<.4f,"the whistle locks the talon strike until impact during a fast dive");
  log<<"OwlHunt "<<(replica?"replica":"guardian")<<" Closed "<<closing<<" Retargeted "<<distance(commit,start)<<" Lead "<<lead<<'\n';
  check(closing>4&&lead>1&&distance(commit,start)>4&&impact&&(replica||trial.hp<hp),
        replica?"a summoned owl pursues and strikes a moving hero":"the campaign owl closes from beyond its old range and strikes a moving hero");
 }
 if(review){
  UnloadRenderTexture(target);check(exported&&frames==80,"captured eighty gameplay frames of the guardian pursuing and striking the moving hero");
  log<<"HuntRenderSeconds "<<renderSeconds<<" Frames "<<frames<<'\n';
 }
 Game trial=baseline;trial.ridgeLight.arena=2;trial.enemies={trial.enemies.back()};
 auto& bird=trial.enemies.front();bird.owlCooldown=0;trial.player=ridge::Arena+V{2,-2};
 bool dodged=false,miss=false,hit=false;int landings=0;const float hp=trial.hp;
 for(int n=0;n<510&&!hit;n++){
  if(!dodged&&bird.owlFlight==ridge::Flight::Dive&&bird.owlClock>=.32f)dodged=trial.startRoll({0,-1});
  const auto previous=bird.owlFlight;trial.update(1.f/60,{},false);
  if(previous==ridge::Flight::Dive&&bird.owlFlight==ridge::Flight::Watch){
   if(++landings==1)miss=trial.hp==hp;else hit=trial.hp<hp;
  }
 }
 check(dodged&&miss&&hit,"an actual roll evades the committed dive and the next attack reacquires the hero");
 game=baseline;
}
// Traverse the same collision field, quest transitions and renderer as a normal session.
inline bool runRidgeQA(const char* review){
 const fs::path out=review?fs::path(review):fs::path("qa-local/ridge");
 fs::create_directories(out);
 std::ofstream log(out/"ridge-checks.txt");
 int checks=0,failures=0;
 auto check=[&](bool ok,const char* label){++checks;failures+=!ok;log<<(ok?"PASS ":"FAIL ")<<label<<'\n';log.flush();};
 {
  int variants=0;
  bool clear=true;
  for(const auto& drift:ridge_art::drifts){
   variants|=1<<drift.variant;
   const float r=drift.width*.009f;
   clear&=ridge::landMargin(drift.at)>r&&ridge::road(drift.at)>r+1&&
          !ridge::nearBridgeLanding(drift.at,r)&&!ridge::nearLanding(drift.at,r);
  }
  check(ridge_art::driftAtlas.id&&variants==15,"all four snowdrift silhouettes loaded");
  check(clear,"snowdrift footprints stay on solid ground outside paths and crossings");
 }
 auto reachable=[&](V target){
  constexpr int n=MapSize;
  std::vector<unsigned char> seen(n*n);std::vector<int> queue;
  const int origin=int(ridge::Arrival.y)*n+int(ridge::Arrival.x);
  seen[origin]=1;queue.push_back(origin);
  for(size_t head=0;head<queue.size();++head){
   const int x=queue[head]%n,y=queue[head]/n;
   if(distance(V{float(x),float(y)},target)<1.9f)return true;
   for(const auto& step:std::array<V,4>{{{1,0},{-1,0},{0,1},{0,-1}}}){
    const int u=x+int(step.x),v=y+int(step.y);
    if(u<0||v<0||u>=n||v>=n||seen[v*n+u])continue;
    seen[v*n+u]=1;
    if(game.walkable({float(u),float(v)}))queue.push_back(v*n+u);
   }
  }
  return false;
 };
 game=Game(12593);game.enterMageTower();game.dawnQuest=DawnQuest::AtTower;
 game.player=MagePosition+V{1,0};game.collectedFragments=3;
 check(!game.travelToRidge(),"three fragments do not open the fifth realm");
 game.collectedFragments=4;game.bossDead=game.desertBossDead=game.volcanoBossDead=game.marshBossDead=true;
 TowerSequence dialogue;dialogue.beginTalk(true,4,true,false,false,true,false,game.canTravelRidge());
 for(int i=0;i<32&&dialogue.phase==TowerPhase::Dialogue;i++){dialogue.update(.1f);dialogue.update(.1f);dialogue.advance();}
 check(dialogue.chooseRidge()&&game.travelToRidge()&&game.walkable(game.player),"Eldrin offers the fifth expedition and its arrival is walkable");
 if(!game.inRidge())return false;
 check(game.enemies.size()==17&&std::count_if(game.enemies.begin(),game.enemies.end(),[](const Enemy& e){return e.type==CopperOwl;})==1,"one guardian and sixteen native opponents");
 check(ridge_art::iceFoot.id&&ridge_art::iceFoot.id!=rlGetShaderIdDefault(),"the frost transition material is active");
 check(reachable(ridge::Mirrors[0])&&!reachable(ridge::Pass),"the first ice barrier cannot be bypassed");
 game.player=ridge::Mirrors[0]+V{0,1};
 auto melt=[&](int index,bool alternate=false){
  if(!game.useRidgeMirror(index,alternate))return false;
  const int i=alternate?2:index;
  game.advanceSolarIce(.80f);
  check(game.ridgeMelt[i]>0&&game.ridgeLight.blocked(ridge::Barriers[i].center,.1f),"half-melted seal still obstructs travel");
  game.advanceSolarIce(.96f);
  return game.ridgeMelt[i]==0;
 };
 check(melt(0)&&reachable(ridge::Mirrors[1])&&!reachable(ridge::Vault)&&!reachable(ridge::Arena),"the stair mirror opens the bridge route only");
 game.player=ridge::Mirrors[1]+V{0,1};
 check(melt(1,true)&&reachable(ridge::Vault)&&!reachable(ridge::Arena),"the vault is accessible independently of the gate");
 check(melt(1)&&reachable(ridge::Arena)&&reachable(ridge::Vault),"the gate opens and the side path stays accessible");
 game.player=ridge::Vault+V{1,0};
 check(game.openChest(RidgeVaultChest)&&game.takeAllLoot(),"the summit cache can be opened and collected");
 game.player=ridge::Mirrors[2]+V{0,1};const int orientation=game.ridgeLight.arena;
 check(game.useRidgeMirror(2)&&game.useRidgeMirror(2,true)&&orientation==game.ridgeLight.arena,"the summit mirror rotates in both directions");
 const Game unlocked=game;
 checkRidgeMasonry(unlocked,check);
 checkRidgeResidents(unlocked,check);
 checkHighlandBeasts(unlocked,check);
 checkRidgeRenderedEdges(check);
 if(const char* review=std::getenv("EMBERFALL_HIGHLAND_REVIEW"))check(captureHighlandBeasts(unlocked,review),"ridge combat and five final poses exported from gameplay");
 game.player=ridge::Portal+V{1,0};
 check(game.useRidgePortal()&&game.inTower(),"the return portal reaches the tower between fights");
 game.player=MagePosition+V{1,0};
 check(game.travelToRidge()&&game.ridgeLight.gate&&game.ridgeLight.vault&&game.chests[RidgeVaultChest].opened,
       "a mid-expedition visit to Eldrin preserves both routes and the cache");
 auto owl=[]()->Enemy&{return *std::find_if(game.enemies.begin(),game.enemies.end(),[](const Enemy& e){return e.type==CopperOwl;});};
 // This trial measures the locked aim and the sidestep; the next one turns the beam across the dive.
 game.ridgeLight.arena=2;game.player=ridge::Arena+V{2,-2};owl().owlCooldown=0;
 game.updateRidgeOwl(owl(),.025f,false);const V locked=owl().owlTarget;
 for(int i=0;i<60&&owl().owlFlight!=ridge::Flight::Dive;i++)game.updateRidgeOwl(owl(),.025f,false);
 const bool whistle=owl().owlWhistled;const float hp=game.hp;
 try{
  saves::Snapshot active;active.game=game;
  auto resumed=saves::decode(saves::encode(active)).game;
  check(resumed.enemies.back().owlFlight==ridge::Flight::Dive&&resumed.enemies.back().owlWhistled&&
        distance(resumed.enemies.back().owlTarget,locked)<.001f,"saving a dive preserves the committed target and the once-only whistle");
 }catch(const std::exception& e){check(false,e.what());}
 game.player=locked+V{2.8f,0};for(int i=0;i<24;i++)game.updateRidgeOwl(owl(),.025f,false);
 check(whistle&&game.hp==hp&&distance(owl().pos,locked)<.02f,"the whistle precedes the dive and moving off its locked target evades it");
 check(game.talonImpacts.size()==1&&distance(game.talonImpacts.front().pos,locked)<.001f&&
       std::abs(length(game.talonImpacts.front().direction)-1)<.001f,"a dodged dive claws the locked point once");
 game.advanceFrameEffects(TalonImpact::Duration+.01f);
 check(game.talonImpacts.empty(),"talon fragments and marks expire on the game clock");
 game=unlocked;game.player={107,35};owl().owlCooldown=0;
 for(int i=0;i<125&&owl().owlFlight!=ridge::Flight::Exposed;i++)game.updateRidgeOwl(owl(),.025f,false);
 check(owl().owlFlight==ridge::Flight::Exposed,"intersecting the arena beam exposes the guardian");
 check(game.talonImpacts.empty(),"the beam does not tear the ground while the owl is airborne");
 {
  const float before=game.hp;
  const V at=owl().pos;
  game.updateRidgeOwl(owl(),ridge::StaggerLanding-.002f,false);
  const bool inAir=game.talonImpacts.empty();
  game.updateRidgeOwl(owl(),.004f,false);
  game.updateRidgeOwl(owl(),.016f,false);
  check(inAir&&game.hp==before&&game.talonImpacts.size()==1&&game.talonImpacts[0].stagger&&
        distance(game.talonImpacts[0].pos,at)<.001f,"a staggered owl lands in the snow exactly once without dealing damage");
 }
 for(int hz:{30,60,144}){
  Game first=unlocked;
  first.enemies={first.enemies.back()};first.ridgeLight.arena=2;
  first.player=ridge::Arena+V{2,-2};
  auto& boss=first.enemies.front();
  bool arrived=false,premature=false;
  for(int n=0;n<6*hz&&!arrived;n++){
   const auto previous=boss.owlFlight;
   first.update(1.f/hz,{},false);
   arrived=previous==ridge::Flight::Dive&&boss.owlFlight==ridge::Flight::Watch;
   premature|=!arrived&&!first.talonImpacts.empty();
  }
  check(arrived&&!premature&&first.talonImpacts.size()==1&&!first.talonImpacts.front().stagger&&
        distance(first.talonImpacts.front().pos,boss.pos)<.01f,"the very first live attack scatters ground at the contact tick");
 }
 try{
  saves::Snapshot s;s.game=game;
  auto copy=saves::decode(saves::encode(s)).game;
  check(copy.inRidge()&&copy.ridgeLight.vault&&copy.ridgeLight.gate&&copy.ridgeLight.steps&&copy.chests[RidgeVaultChest].opened&&
        copy.enemies.back().owlFlight==ridge::Flight::Exposed,"the current save restores the guardian, mirror locks and emptied cache");
  // Produce a real pre-ridge payload, including exactly the original ten chests.
  saves::Snapshot prior;int version=45;saves::Archive payload(false,{},version);payload(prior);
  saves::Archive header(false);std::string magic="EMBERFALL-SAVE";size_t size=payload.bytes.size();
  auto sum=saves::checksum(payload.bytes);header(magic,version,size,sum);
  auto legacy=saves::decode(header.bytes+payload.bytes);
  check(!legacy.game.ridgeCreated&&!legacy.game.ridgeLight.steps&&legacy.game.chests[RidgeVaultChest].id==RidgeVaultChest,
        "version 45 loads with its ten chests and an unexplored ridge");
 }catch(const std::exception& e){check(false,e.what());}
 game.updateRidgeOwl(owl(),.30f,false);game.level=30;game.hit(owl(),20000);
 for(int i=0;i<120&&owl().dying();i++)game.advanceEnemyDeaths(.025f);
 check(game.owlFreed&&game.dawnFragments()==4&&distance(owl().pos,ridge::Roost)<.01f&&owl().loot[QuestLootSlot].kind==Kind::DawnShard,
       "the freed owl lands on the ledge before the fifth fragment is taken");
 game.player=ridge::Roost+V{1,0};
 check(!game.towerReturnPending&&game.pickRidgeShard()&&game.recoveredDawnFragments()==5,
       "only collecting the last shard starts the final return");
 intro={};towerStory={};startTowerReturn();
 check(towerStory.finale()&&towerStory.summitLookTime()>2&&towerStory.fade()==0&&
       towerStory.lineCount()==RidgeReturnDialogue.size(),"the final view precedes Eldrin's five-piece reunion");
 {
  const auto shards=game.recoveredDawnFragments();
  bool fits=true,resumed=false;
  for(auto cue:RidgeReturnDialogue){
   std::istringstream text(cue.text);std::string row;int rows=0;
   while(std::getline(text,row)){
    fits&=textWidth(row,dawn_finale::TextSize)<=dawn_finale::CaptionWidth;
    ++rows;
   }
   fits&=rows>0&&rows<=2;
  }
  check(fits,"each final subtitle fits two lines beside the speaking portrait");
  const auto originalSaveRoot=menuSaveRoot;
  menuSaveRoot=fs::absolute(out/"ending-saves");
  int contacts=0,closures=0,extraChimes=0,lines=0,credits=0;
  bool shownReturn=false;
  prepareCanvas(1.f);
  for(int tick=0;tick<2400&&towerStory.active();tick++){
   if(towerStory.credits()){
    ++credits;
    if(credits==180){renderScene();saveTexture(canvas,(out/"credits.png").string());}
    if(credits==360){
     const auto elapsed=towerStory.age;
     towerAction(false,true,.05f,false);
     auto saved=saves::decode(saves::encode({game,intro,towerStory,{}}));
     check(saved.tower.credits()&&saved.tower.age==elapsed,"the saved credit clock survives loss of focus");
     towerStory=saved.tower;
    }
   }
   if(towerStory.phase==TowerPhase::Dialogue){
    if(towerStory.line==size_t(lines))++lines;
    if(!shownReturn&&towerStory.line==dawn_finale::Return&&towerStory.textComplete()){
     shownReturn=true;renderScene();saveTexture(canvas,(out/"eldrin.png").string());
    }
    if(!resumed&&towerStory.line==dawn_finale::Join&&towerStory.age>1.f){
     const float before=towerStory.age;
     towerAction(true,true,.05f,false);
     check(towerStory.age==before&&towerStory.phase==TowerPhase::Dialogue,"unfocused finale stays paused");
     try{
      auto saved=saves::decode(saves::encode({game,intro,towerStory,{}}));
      resumed=saved.tower.finale()&&saved.tower.line==dawn_finale::Join&&saved.tower.age==before&&
              saved.tower.time==towerStory.time&&saved.game.inTower();
      towerStory=saved.tower;
      auto skipped=towerStory;skipped.skip();
      for(int i=0;i<20&&skipped.active();i++)skipped.update(.05f);
      check(skipped.credits()&&!skipped.takeCompletion(),"skipping the ritual still shows the credits");
      skipped.skip();
      check(!skipped.active()&&skipped.takeCompletion()&&!skipped.takeCompletion(),
            "skipping the credits finishes the return exactly once");
     }catch(const std::exception& e){check(false,e.what());break;}
    }
   }
   game.sounds.clear();
   const float age=towerStory.age;
   towerAction(false,false,.05f);
   if(towerStory.phase==TowerPhase::Dialogue){
    contacts+=towerStory.line==dawn_finale::Join&&age<dawn_finale::Contact&&towerStory.age>=dawn_finale::Contact;
    closures+=towerStory.line==dawn_finale::Window&&age<dawn_finale::SealClosed&&towerStory.age>=dawn_finale::SealClosed;
   }
   for(const auto& s:game.sounds)extraChimes+=s.cue==Cue::SpellLearn;
  }
  check(shownReturn&&resumed&&contacts==1&&closures==1&&extraChimes==0&&lines==int(RidgeReturnDialogue.size()),
        "loading during assembly preserves both audio accents without the old spell chime");
  check(std::abs(credits*.05f-dawn_finale::CreditsTime)<.1f&&welcome&&!paused&&menuPage==MenuPage::Home,
        "seven credit cards return to the title without starting another game");
  menuHomeAction(1);
  check(menuSaves[EpilogueSlot].valid&&menuSlotAt(menuSaveSlotCount()-1)==EpilogueSlot,
        "the completed journey is available separately in the load menu");
  activateMenuRow(menuSaveSlotCount()-1);
  check(!welcome&&paused&&menuSlot==EpilogueSlot,"the epilogue opens paused like a manual save");
  resumeFromMenu();
  menuSaveRoot=originalSaveRoot;
  startTowerReturn();
  check(!towerStory.active()&&game.inTower()&&game.dawnQuest==DawnQuest::AtTower&&
        game.recoveredDawnFragments()==shards,"the completed finale leaves all five parts and never restarts");
  TowerSequence followup;
  game.player=MagePosition+V{1,0};
  beginEldrinTalk(followup,game);
  check(!followup.finale()&&followup.dialogue().lines==RidgeCompletedTalk.data()&&followup.offerRidge,
        "talking to Eldrin after the ending retains the epilogue and travel options");
 }
 check(game.travelToRidge()&&game.owlFreed&&!owl().alive&&owl().loot[QuestLootSlot].empty(),"returning to the summit preserves the living roost and prevents a duplicate fragment");
#ifndef EMBERFALL_PLAYER_BUILD
 for(int i=0;i<DeveloperDestinationCount;i++)if(DeveloperDestinations[i].location==WorldLocation::Ridge){
  check(developerStart(game,i,true)&&game.walkable(game.player),DeveloperDestinations[i].name);
 }
#endif
 prepareCanvas(1.f);intro={};towerStory={};welcome=help=paused=false;mouse={};hovered={};
 game=unlocked;
 {
  Image original=LoadImage("assets/media/gran-zacmienia/przelecz.png");
  Image processed=LoadImageFromTexture(ridge_art::passArt);
  bool ok=original.data&&processed.data&&original.width==processed.width&&original.height==processed.height;
  long long prior=0,now=0;
  if(ok){
   Color *a=LoadImageColors(original),*b=LoadImageColors(processed);
   for(int y=0;y<original.height;++y)for(int x=0;x<original.width;++x){
    const int i=y*original.width+x;
    ok&=a[i].a==b[i].a;
    if(y>=375)ok&=ColorToInt(a[i])==ColorToInt(b[i]);
    if(x&&y<375&&a[i].a>245&&a[i-1].a>245){
     prior+=std::abs(int(a[i].g)-a[i-1].g);now+=std::abs(int(b[i].g)-b[i-1].g);
    }
   }
   UnloadImageColors(a);UnloadImageColors(b);
  }
  if(original.data)UnloadImage(original);
  if(processed.data)UnloadImage(processed);
  log<<"Bridge gradient "<<prior<<" -> "<<now<<'\n';
  check(ok&&now>prior*1.1,"the bridge gains detail while the complete silhouette and remaining atlas stay identical");
 }
 {
  const auto start=std::chrono::steady_clock::now();
  game.player=(ridge::BridgeA+ridge::BridgeB)*.5f;game.messageTime=0;
  game.update(1.f/60,{},false);
  check(game.openedChest<0&&game.openedCorpse<0,"leaving the vault restores the nearby panel");
  renderScene();saveTexture(canvas,(out/"bridge.png").string());
  game=unlocked;game.ridgeLight.arena=2;game.player=ridge::Arena+V{2,-2};
  game.enemies={game.enemies.back()};game.enemies.front().owlCooldown=0;game.messageTime=0;
  const bool reviewStrike=std::getenv("EMBERFALL_TALON_REVIEW")!=nullptr;
  const auto strikeDir=out/"skok";
  if(reviewStrike)fs::create_directories(strikeDir);
  int frameNo=0;
  auto frame=[&]{
   if(!reviewStrike)return;
   renderScene();
   Image im=LoadImageFromTexture(canvas.texture);ImageFlipVertical(&im);
   const auto at=screen(game.player);
   ImageCrop(&im,{std::floor(at.x)-163,std::floor(at.y)-335,326,400});
   check(ExportImage(im,(strikeDir/TextFormat("%03d.png",frameNo++)).string().c_str()),"export gameplay dive");
   UnloadImage(im);
  };
  for(int n=0;n<240&&game.talonImpacts.empty();++n){
   game.update(1.f/60,{},false);
   if(n%2&&game.enemies.front().owlFlight!=ridge::Flight::Watch)frame();
  }
  renderScene();saveTexture(canvas,(out/"kontakt.png").string());
  for(int n=0;n<12;++n){if(n%2==0)frame();game.update(1.f/60,{},false);}
  const auto oldMouse=mouse;
  const auto card=lootRect(0);mouse={card.x+20,card.y+20};
  check(game.talonImpacts.size()==1&&inspectionTarget().kind==HoverKind::Enemy&&
        inspectionTarget().index==game.enemies.front().id,"a landed strike leaves debris and the nearby owl is inspectable");
  renderScene();saveTexture(canvas,(out/"talons.png").string());
  mouse=oldMouse;
  if(reviewStrike)for(int n=0;n<48;n++){if(n%2==0)frame();game.update(1.f/60,{},false);}
  game=unlocked;
  log<<"BridgeAndStrikeSimulationRenderExportSeconds "<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<'\n';
 }
 checkRidgeAirCombat(unlocked,check,log);
 checkRidgeOwlHunt(unlocked,check,log,review?&out:nullptr);
 checkRidgeWaypoints(unlocked,check);
 {
  game=unlocked;game.player=ridge::BridgeA;
  const V span=ridge::BridgeB-ridge::BridgeA,forward=normalized(span),side{-forward.y,forward.x};
  const auto left=screen(ridge::BridgeA),right=screen(ridge::BridgeB);
  bool alignment=true,picking=true;
  for(int n=0;n<=80;++n){
   const float u=n/80.f;
   const V center=ridge::BridgeA+span*u;
   // Independently measured deck center from the art at both ends and midspan.
   const float deck=left.y+(right.y-left.y)*u+4*u*(1-u)*24.f;
   alignment&=game.walkable(center)&&std::abs(screen(center).y-deck)<5.f;
   for(float lateral:{-1.f,0.f,1.f}){
    const V p=center+side*lateral;
    picking&=distance(toWorld(screen(p)),p)<.06f;
   }
  }
  check(alignment,"the central route follows the sag of the painted deck between both pairs of posts");
  check(picking,"aiming and foot placement agree across the entire sloping bridge");
  for(const auto& post:ridge::bridgePosts()){
   check(!game.walkable(post.center)&&!game.walkable(post.base)&&!game.walkable(post.brace),"wooden posts and braces block movement");
  }
  game=unlocked;
 }
 checkRidgeLightAndCliffs(check,log);
 {
  const auto clear=[](const auto& props){
   return std::none_of(props.begin(),props.end(),[](const Prop& p){return ridge::sceneryOverBridge(p.pos,p.type,p.size)||ridge::sceneryOverSolarIce(p.pos,p.type,p.size);});
  };
  check(clear(game.props),"the rocky silhouettes clear the painted posts, ropes and deck at both abutments");
  for(bool dormant:{false,true}){
   saves::Snapshot old;old.game=unlocked;
   for(const auto p:{Prop{{59.52f,78.30f},RidgeCairn,.946f},Prop{{68.052f,62.028f},RidgeSchist,.722f},
                     Prop{{72.f,65.232f},RidgeSchist,.764f},Prop{{53.616f,74.748f},RidgeJuniper,1.06f},
                     Prop{{88.716f,45.276f},RidgeCairn,.862f}})old.game.props.push_back(p);
   for(auto& p:old.game.props)if(p.type==RidgeGate&&distance(p.pos,ridge::SolarArch)<.01f)p.pos=ridge::Gate+V{-1.6f,-1.6f};
   old.game.enemies.front().pos=ridge::refugePoint(616,741);
   old.game.player=ridge::Refuge+V{1.4f,-1.7f};
   if(dormant)old.game.activateField(WorldLocation::Forest);
   const auto fixed=saves::decode(saves::encode(old)).game;
   const auto& props=dormant?fixed.ridgeState.props:fixed.props;
   saves::Snapshot saved;saved.game=fixed;
   const auto twice=saves::decode(saves::encode(saved)).game;
   const auto& again=dormant?twice.ridgeState.props:twice.props;
   const auto& resident=(dormant?fixed.ridgeState.enemies:fixed.enemies).front();
   bool stable=clear(props)&&props.size()==unlocked.props.size()+5&&props.size()==again.size()&&
               ridge::refugeDistance(resident.pos,resident.radius())>=resident.radius()&&
               std::any_of(props.begin(),props.end(),[](const Prop& p){return p.type==RidgeGate&&distance(p.pos,ridge::SolarArch)<.01f;})&&
               (dormant||fixed.walkable(fixed.player));
   for(size_t i=0;stable&&i<props.size();i++)stable=distance(props[i].pos,again[i].pos)<.001f&&props[i].type==again[i].type;
   check(stable,dormant?"stored ridge scenery migrates once on load":"active ridge scenery migrates once on load");
  }
  const auto shelter=std::find_if(game.props.begin(),game.props.end(),[](const auto& p){return p.type==RidgeRefuge;});
  check(shelter!=game.props.end()&&propArtSize(*shelter)>3.3f&&ridge_art::refuge.width==720&&propArt[RidgeRefuge].texture.width==720&&
        !game.walkable(ridge::Refuge+V{1.4f,-1.7f})&&game.walkable(ridge::Refuge+V{2.1f,1.3f}),
        "the full-size shelter has a solid foundation and the front steps remain approachable");
  bool supported=ridge_art::footprints.width==1440&&ridge_art::settledProps.width==720;
  for(const auto& prop:game.props)if(prop.type==RidgeMeridian||prop.type==RidgeJuniper){
   auto base=screen(prop.pos);supported&=propContains(prop,base);
  }
  const auto& chest=game.chests[RidgeVaultChest];const auto at=screen(chest.pos);
  supported&=treasure_art::contains(chest,at,at);
  check(supported,"the stone pedestal, juniper roots and vault chest share opaque ground and picking anchors");
  check(ridge_art::sunlight.id&&ridge_art::sunlight.id!=rlGetShaderIdDefault()&&ridge_art::lightLength>=0&&ridge_art::lightTime>=0,
        "the installed game uses the solar scattering shader");
 }
 {
  const V path=ridge::StairHead-ridge::StairStart,dir=normalized(path),side{-dir.y,dir.x};
  float error=0;
  for(int i=0;i<=45;i++)for(float s:{-3.1f,-1.7f,0.f,1.7f,3.1f}){
   const V p=ridge::StairStart+path*(i/30.f-.07f)+side*s;
   error=std::max(error,distance(p,toWorld(screen(p))));
  }
  check(error<.065f&&ridge::stairLift(ridge::StairHead)>72.f&&ridge::stairLift(ridge::StairStart)==0,
        "the raised flights, side slopes and picking share a continuous walk surface");
  check(ridge_art::stairStone.id&&ridge_art::stairStone.mipmaps>1&&ridge_art::mirrorFootprint.id,
        "the shaded masonry and the registered rubble contact are present in the installed game");
  for(const V p:ridge::Mirrors){
   const auto it=std::find_if(game.props.begin(),game.props.end(),[&](const Prop& o){return o.type==RidgeMirror&&distance(o.pos,p)<.01f;});
   const auto base=screen(p);
   check(it!=game.props.end()&&propContains(*it,{base.x,base.y-2})&&propContains(*it,{base.x,base.y+3}),
         "the visible mirror plinth straddles the floor pivot and its picking mask");
  }
 }
 check(ridge_art::owl.id&&ridge_art::scenery.id&&ridge_art::passArt.id&&ridge_art::panorama.id&&ridge_art::rock.id&&
       ridge_art::terrain.id!=rlGetShaderIdDefault()&&ridge_art::mineralLoc>=0&&ridge_art::skyLoc>=0,"native textures and terrain shader are loaded");
 for(V p:{ridge::Refuge,ridge::StairHead,ridge::Vault,ridge::Arena}){
  game.player=p;check(distance(toWorld(screen(p)),p)<.06f,"the screen projection and aiming plane agree");
 }
 checkCopperOwl(unlocked,out,review&&std::getenv("EMBERFALL_OWL_REVIEW"),check,log);
 checkOwlStorm(unlocked,check,log,review&&std::getenv("EMBERFALL_OWL_TORNADO_REVIEW")?&out:nullptr);
 checkRidgeSnow(unlocked,check,log,review&&std::getenv("EMBERFALL_SNOW_REVIEW")?&out:nullptr);
 game=unlocked;
 if(review){
  const auto start=std::chrono::steady_clock::now();
  const auto target=LoadRenderTexture(WorldW,H);
  auto shot=[&](const std::string& name){
   prepareLiveWorld();Image frame=marshReviewImage(target);
   const bool ok=frame.data&&ExportImage(frame,(out/(name+".png")).string().c_str());if(frame.data)UnloadImage(frame);return ok;
  };
  game.player=ridge::Arrival;game.time=2;game.messageTime=0;
  check(shot("schronisko"),"captured the shelter from the game renderer");
  {
   game.player=ridge::Portal+V{2.1f,1.3f};
   auto gate=std::find_if(game.props.begin(),game.props.end(),[](const Prop& p){return p.type==13;});
   const Vector2 at=screen(ridge::Portal);
   check(gate!=game.props.end()&&volcano_art::gateFrame().id==volcano_art::ridgeGateFrame.id&&
         volcano_art::portalClock>=0&&volcano_art::portalOpening>=0&&
         volcano_art::portalContains(*gate,{at.x,at.y-53})&&!volcano_art::portalContains(*gate,{at.x+83,at.y-160}),
         "Eldrin's alpine portal loads its depth shader and picks the opening but not its empty corners");
   fs::create_directories(out/"portal");fs::create_directories(out/"chmury");
   bool frames=true;for(int j=0;j<2;j++){
    game.player=j?ridge::BridgeA+V{4,-4}:ridge::Portal+V{2.1f,1.3f};
    for(int i=0;i<42;i++){
     game.time=(j?4.7f:.05f)+i/12.f;prepareLiveWorld();Image frame=marshReviewImage(target);
     if(!frame.data){frames=false;continue;}
     if(!j){const auto gateAt=screen(ridge::Portal);ImageCrop(&frame,{gateAt.x-106,gateAt.y-174,212,198});}
     else{ImageResize(&frame,WorldW/2,H/2);}
     frames&=ExportImage(frame,(out/(j?"chmury":"portal")/TextFormat("%03d.png",i)).string().c_str());UnloadImage(frame);
    }
   }
   check(frames,"captured animated aperture and distant weather with the gameplay renderer");
   game.time=2;
  }
  for(const auto& part:{std::pair{RidgePine,"sosna"},std::pair{RidgeSchist,"skala"},std::pair{RidgeCairn,"kopiec"}}){
   auto prop=std::find_if(game.props.begin(),game.props.end(),[&](const Prop& p){return p.type==part.first;});
   if(prop==game.props.end()){check(false,"missing natural landmark");continue;}
   game.player=prop->pos+V{2.3f,1.1f};const auto at=screen(prop->pos);
   prepareLiveWorld();Image frame=marshReviewImage(target);bool ok=false;
   if(frame.data){ImageCrop(&frame,{at.x-166,at.y-198,332,249});ok=ExportImage(frame,(out/(std::string(part.second)+".png")).string().c_str());UnloadImage(frame);}
   const auto& support=ridge_art::supports[ridge_art::supportIndex(part.first)];
   const float rooted=marsh_footprints::groundRow(support,90)-propFootRow(part.first);
   check(ok&&rooted>=-3.f&&rooted<=13.f,"natural landmark shares its painted footprint with the shadow caster");
  }
  game.player=ridge::Refuge+V{2.1f,1.3f};check(shot("wejscie"),"captured the hero beneath the full-sized entrance");
  game.player=ridge::BridgeA;check(shot("zachodni-przyczolek"),"captured the complete western landing");
  game.player=ridge::BridgeA-normalized(ridge::BridgeB-ridge::BridgeA)*1.95f;
  check(game.walkable(game.player)&&shot("dojscie-do-mostu"),"captured the unobstructed post and ropes from the walkable approach");
  game.player=ridge::BridgeB;check(shot("wschodni-przyczolek"),"captured the complete eastern landing");
  game.player=(ridge::BridgeA+ridge::BridgeB)*.5f;check(shot("most"),"captured the bridge from the game renderer");
  game.player=ridge::Fork;check(shot("taras"),"captured the mirror terrace from the game renderer");
  game.player=ridge::Mirrors[1]+V{2.8f,1.8f};check(shot("zwierciadlo"),"captured the mounted solar mirror and contact shadow");
  game.player=ridge::Vault+V{2,1};check(shot("skarbiec"),"captured the vault from the game renderer");
  game.player=ridge::Gate-ridge::Barriers[1].forward*2.7f;game.ridgeLight.fork=0;game.ridgeLight.gate=false;
  check(game.walkable(game.player)&&shot("brama-lod"),"captured the separate columns and the ice to the foot of the cliff from the approach");
  game.ridgeLight.fork=1;game.ridgeMelt[1]=ridge::MeltDuration;
  bool gradual=ridge_art::meltLoc>=0;
  for(int n=1;n<=4;n++){
   game.advanceSolarIce(ridge::MeltDuration*.25f);
   if(n<4)gradual&=!game.ridgeLight.gate&&shot(TextFormat("brama-topnienie-%d",n));
  }
  check(gradual&&game.ridgeLight.gate&&shot("brama-otwarta"),"the sun clears the same arch in four stages");
  game.player=ridge::Mirrors[2]+V{4,1};game.time=4;check(shot("promien-areny"),"captured the shaft, aperture and pool of reflected sunlight");
  game.player=ridge::Barriers[0].center+V{1,1};
  check(shot("schody-otwarte"),"captured the masonry after melting the ice");
  game.ridgeLight.steps=false;check(shot("schody-lod"),"captured the painted ice on the same masonry");
  game.ridgeLight.steps=true;
  game.player=ridge::Pass;check(shot("przelecz"),"captured the full pass surface");
  game.player=ridge::Arena;check(shot("obserwatorium"),"captured the arena surface");
  game.player={103.8f,20.2f};check(game.walkable(game.player)&&shot("kopula"),"captured the complete observatory from walkable rock");
  for(V point:{V{99.8f,23.8f},V{100.3f,24.3f},V{100.8f,24.8f}})if(game.walkable(point)){game.player=point;break;}
  check(screen(ridge::Dome).x-screen(game.player).x>255&&shot("kopula-z-boku"),"the opaque cupola and telescope remain in frame beside the hero");
  check(captureRidgeResidents(unlocked,target,out),"captured resident movement, attacks and a separate grounded body in the game scene");
  // Repeat the campaign mirror trial at its original mirror setting. A fixed
  // frame number can try to damage the guardian while the wingbeat is still high.
  game=unlocked;
  const Enemy guardian=owl();game.enemies={guardian};
  auto& bird=game.enemies.front();
  game.player={107,35};game.level=30;game.hp=float(game.maxHp());bird.owlCooldown=0;
  game.messageTime=0;
  const auto campaignStart=std::chrono::steady_clock::now();
  std::ofstream campaign(out/"sowa-kampania.tsv");
  bool exported=true,framed=true,skyVisible=true;
  constexpr float dt=.025f;
  int frames=0,beamAt=-1,releaseAt=-1,perchAt=-1;
  for(int i=0;i<240;++i){
   if(bird.alive){
    const V before=bird.pos;
    game.updateRidgeOwl(bird,dt,false);
    const V step=bird.pos-before;
    const bool banks=bird.owlFlight==ridge::Flight::Rise||bird.owlFlight==ridge::Flight::Above;
    const V aim=banks&&length(step)>.001f?step:bird.owlFlight==ridge::Flight::Dive?bird.owlTarget-bird.owlFrom:game.player-bird.pos;
    Game::faceEnemyTowards(bird,aim);
    bird.animation.advance(step.x,step.y,dt,false,false,false,3.8f,TurnPlane::Ground);
    game.time+=dt;
   }else game.update(dt,{},false);
   if(beamAt<0&&bird.owlFlight==ridge::Flight::Exposed)beamAt=frames;
   if(bird.alive&&beamAt>=0&&bird.owlClock>=.70f&&!bird.highOwl()){
    game.hit(bird,20000);
    if(bird.dying())releaseAt=frames;
   }
   const bool approaching=bird.owlFlight==ridge::Flight::Dive||
      (bird.owlFlight==ridge::Flight::Above&&bird.owlClock>=ridge::High-.20f);
   if(bird.alive&&!approaching&&beamAt<0)continue;
   if(perchAt<0&&game.owlFreed&&!bird.dying()&&distance(bird.pos,ridge::Roost)<.01f)perchAt=frames;
   const auto at=screen(bird.pos);
   const auto drawing=ridge_art::owlDrawing(ridge_art::owlState(bird));
   float left=10000,top=10000,right=-10000,bottom=-10000;
   for(int j=0;j<drawing.count;++j)for(auto uv:drawing.parts[j].cut->hull){
    auto p=ridge_art::owlPoint(drawing.parts[j],uv);
    p.x+=at.x;p.y+=at.y-drawing.anchorY;
    left=std::min(left,p.x);top=std::min(top,p.y);right=std::max(right,p.x);bottom=std::max(bottom,p.y);
   }
   framed&=left>=4&&top>=4&&right<=WorldW-4&&bottom<=H-4;
   campaign<<frames<<'\t'<<left<<'\t'<<top<<'\t'<<right<<'\t'<<bottom<<'\n';
   prepareLiveWorld();
   // Use the gameplay viewport. Offsetting the canvas also translated the
   // mountain backdrop, exposing 100 rows of clear colour above the owl.
   auto frame=marshReviewImage(target);
   if(frame.data){
    const auto sky=GetImageColor(frame,8,16);
    bool varied=false;
    for(int x=40;x<frame.width*2/3;x+=32){
     const auto c=GetImageColor(frame,x,16);
     if(c.r!=sky.r||c.g!=sky.g||c.b!=sky.b){varied=true;break;}
    }
    skyVisible&=varied;
    exported=ExportImage(frame,(out/("sowa-"+std::to_string(100+frames)+".png")).string().c_str())&&exported;
    UnloadImage(frame);
   }else exported=false;
   ++frames;
   if(perchAt>=0&&frames>=perchAt+13)break;
  }
  log<<"OwlCampaignFrames "<<frames<<" BeamAt "<<beamAt<<" ReleaseAt "<<releaseAt<<" PerchAt "<<perchAt
     <<" CampaignSeconds "<<std::chrono::duration<double>(std::chrono::steady_clock::now()-campaignStart).count()<<'\n';
  check(skyVisible&&frames>0,"the owl campaign backdrop fills the top of every gameplay frame");
  check(exported&&framed&&campaign.good()&&beamAt>0&&releaseAt-beamAt>=24&&perchAt>releaseAt&&
        bird.loot[QuestLootSlot].kind==Kind::DawnShard,
        "captured a real beam interception, stunned guardian, release and perch from the gameplay renderer");
  UnloadRenderTexture(target);
  log<<"RenderSeconds "<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<'\n';
 }
 log<<"Checks "<<checks<<" Failures "<<failures<<'\n';return failures==0;
}
