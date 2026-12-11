#pragma once
#include "copper_owl_qa.hpp"
#include "ridge_residents_qa.hpp"
#include "ridge_highland_qa.hpp"
// Traverse the same collision field, quest transitions and renderer as a normal session.
inline bool runRidgeQA(const char* review){
 const fs::path out=review?fs::path(review):fs::path("qa-local/ridge");
 fs::create_directories(out);
 std::ofstream log(out/"ridge-checks.txt");
 int checks=0,failures=0;
 auto check=[&](bool ok,const char* label){++checks;failures+=!ok;log<<(ok?"PASS ":"FAIL ")<<label<<'\n';log.flush();};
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
 check(reachable(ridge::Mirrors[0])&&!reachable(ridge::Pass),"the first ice barrier cannot be bypassed");
 game.player=ridge::Mirrors[0]+V{0,1};
 check(game.useRidgeMirror(0)&&reachable(ridge::Mirrors[1])&&!reachable(ridge::Vault)&&!reachable(ridge::Arena),"the stair mirror opens the bridge route only");
 game.player=ridge::Mirrors[1]+V{0,1};
 check(game.useRidgeMirror(1,true)&&reachable(ridge::Vault)&&!reachable(ridge::Arena),"the vault is accessible independently of the gate");
 check(game.useRidgeMirror(1)&&reachable(ridge::Arena)&&reachable(ridge::Vault),"the gate opens and the side path stays accessible");
 game.player=ridge::Vault+V{1,0};
 check(game.openChest(RidgeVaultChest)&&game.takeAllLoot(),"the summit cache can be opened and collected");
 game.player=ridge::Mirrors[2]+V{0,1};const int orientation=game.ridgeLight.arena;
 check(game.useRidgeMirror(2)&&game.useRidgeMirror(2,true)&&orientation==game.ridgeLight.arena,"the summit mirror rotates in both directions");
 const Game unlocked=game;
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
 game.player=ridge::Arena+V{2,-2};owl().owlCooldown=0;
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
 game=unlocked;game.player={107,35};owl().owlCooldown=0;
 for(int i=0;i<125&&owl().owlFlight!=ridge::Flight::Exposed;i++)game.updateRidgeOwl(owl(),.025f,false);
 check(owl().owlFlight==ridge::Flight::Exposed,"intersecting the arena beam exposes the guardian");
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
 game.level=30;game.hit(owl(),20000);
 for(int i=0;i<120&&owl().dying();i++)game.advanceEnemyDeaths(.025f);
 check(game.owlFreed&&game.dawnFragments()==4&&distance(owl().pos,ridge::Roost)<.01f&&owl().loot[QuestLootSlot].kind==Kind::DawnShard,
       "the freed owl lands on the ledge before the fifth fragment is taken");
 game.player=ridge::Roost+V{1,0};
 check(game.pickRidgeShard()&&game.takeTowerReturn()&&game.dawnFragments()==5,"collecting the shard triggers the final return");
 TowerSequence ending;ending.beginReturn(5);ending.update(.1f);
 check(ending.summitLookTime()>2&&ending.fade()==0&&ending.lineCount()==RidgeReturnDialogue.size(),"the final view precedes Eldrin's five-piece reunion");
 game.enterMageTower();game.finishTowerReturn();game.player=MagePosition+V{1,0};
 check(game.travelToRidge()&&game.owlFreed&&!owl().alive&&owl().loot[QuestLootSlot].empty(),"returning to the summit preserves the living roost and prevents a duplicate fragment");
 for(int i=0;i<DeveloperDestinationCount;i++)if(DeveloperDestinations[i].location==WorldLocation::Ridge){
  check(developerStart(game,i,true)&&game.walkable(game.player),DeveloperDestinations[i].name);
 }
 prepareCanvas(1.f);intro={};towerStory={};welcome=help=paused=false;mouse={};hovered={};
 game=unlocked;
 checkRidgeWaypoints(unlocked,check);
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
  game.player=(ridge::BridgeA+ridge::BridgeB)*.5f;check(shot("most"),"captured the bridge from the game renderer");
  game.player=ridge::Fork;check(shot("taras"),"captured the mirror terrace from the game renderer");
  game.player=ridge::Mirrors[1]+V{2.8f,1.8f};check(shot("zwierciadlo"),"captured the mounted solar mirror and contact shadow");
  game.player=ridge::Vault+V{2,1};check(shot("skarbiec"),"captured the vault from the game renderer");
  game.player=ridge::Barriers[0].center+V{1,1};
  check(shot("schody-otwarte"),"captured the masonry after melting the ice");
  game.ridgeLight.steps=false;check(shot("schody-lod"),"captured the painted ice on the same masonry");
  game.ridgeLight.steps=true;
  game.player=ridge::Pass;check(shot("przelecz"),"captured the full pass surface");
  game.player=ridge::Arena;check(shot("obserwatorium"),"captured the arena surface");
  check(captureRidgeResidents(unlocked,target,out),"captured resident movement, attacks and a separate grounded body in the game scene");
  game.player={107,35};game.hp=float(game.maxHp());game.level=30;owl().owlCooldown=0;
  bool exported=true;
  for(int i=0;i<74;i++){
   for(int sub=0;sub<3;sub++)game.update(1.f/60,{},false);
   if(i==42)game.hit(owl(),20000);
   exported=shot("sowa-"+std::to_string(100+i))&&exported;
  }
  check(exported,"captured the telegraph, dive, release and landing from the game renderer");
  UnloadRenderTexture(target);
  log<<"RenderSeconds "<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<'\n';
 }
 log<<"Checks "<<checks<<" Failures "<<failures<<'\n';return failures==0;
}
